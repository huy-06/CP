#include "dynamic_array.hpp"

#ifndef CP_DS_EXT_INDEXED_MULTISET
#define CP_DS_EXT_INDEXED_MULTISET

#if defined(__GNUC__) || defined(__clang__)
    #define CP_NOINLINE [[gnu::noinline]]
#else
    #define CP_NOINLINE
#endif

namespace cp {
namespace ds {

template <typename T, typename Compare = std::less<T>>
class indexed_multiset;

template <typename T, typename Compare>
struct is_trivially_relocatable<indexed_multiset<T, Compare>> : is_trivially_relocatable<Compare> {};

template <typename T, typename Compare>
class indexed_multiset {
    static_assert(!std::is_reference_v<T>, "indexed_multiset cannot hold references");

public:
    using value_type             = T;
    using key_compare            = Compare;
    using value_compare          = Compare;
    using size_type              = std::size_t;
    using difference_type        = std::ptrdiff_t;
    using reference              = const value_type&;
    using const_reference        = const value_type&;
    using pointer                = const value_type*;
    using const_pointer          = const value_type*;

private:
    static constexpr bool use_pool_v =
        is_trivially_relocatable_v<T> && (alignof(T) <= 16) && (alignof(T) <= alignof(std::max_align_t));

    static constexpr std::size_t leaf_order     = std::clamp<std::size_t>(224 / sizeof(T), 8, 32);
    static constexpr std::size_t max_leaf_keys  = 2 * leaf_order;

    static constexpr std::size_t internal_order = std::clamp<std::size_t>(224 / (sizeof(T) + sizeof(void*) + 4), 8, 32);
    static constexpr std::size_t max_children   = 2 * internal_order;

    static constexpr bool is_nothrow_erase_v =
        is_trivially_relocatable_v<T> ||
        (std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>);

    struct internal_node;

    struct base_node {
        internal_node* parent = nullptr;
        std::uint16_t count   = 0;
        bool is_leaf          = false;
    };

    struct leaf_node : base_node {
        leaf_node* prev = nullptr;
        leaf_node* next = nullptr;
        alignas(T) std::byte raw_keys[sizeof(T) * (max_leaf_keys + 1)];

        [[nodiscard]] T* keys() noexcept {
            return reinterpret_cast<T*>(raw_keys);
        }

        [[nodiscard]] const T* keys() const noexcept {
            return reinterpret_cast<const T*>(raw_keys);
        }
    };

    struct internal_node : base_node {
        alignas(T) std::byte raw_keys[sizeof(T) * max_children];
        base_node* children[max_children + 1];
        std::uint32_t child_sizes[max_children + 1];

        [[nodiscard]] T* keys() noexcept {
            return reinterpret_cast<T*>(raw_keys);
        }

        [[nodiscard]] const T* keys() const noexcept {
            return reinterpret_cast<const T*>(raw_keys);
        }
    };

    base_node* _root      = nullptr;
    leaf_node* _head_leaf = nullptr;
    leaf_node* _tail_leaf = nullptr;
    size_type _size       = 0;
    [[no_unique_address]] Compare _comp{};

    template <typename Node>
    [[nodiscard]] static Node* alloc_node() {
        constexpr bool node_uses_pool =
            use_pool_v && (alignof(Node) <= 16) && (sizeof(Node) <= internal::slab_pool::max_bytes);
        void* raw = nullptr;
        if constexpr (node_uses_pool) {
            raw = internal::slab_pool::allocate(sizeof(Node)).ptr;
        } else {
            raw = ::operator new(sizeof(Node), std::align_val_t{alignof(Node)});
        }
        auto* node   = static_cast<Node*>(raw);
        node->parent = nullptr;
        node->count  = 0;
        if constexpr (std::is_same_v<Node, leaf_node>) {
            node->is_leaf = true;
            node->prev    = nullptr;
            node->next    = nullptr;
        } else {
            node->is_leaf = false;
        }
        return node;
    }

    template <typename Node>
    static void free_node(Node* node) noexcept {
        if (!node) return;
        if constexpr (!std::is_trivially_destructible_v<T>) {
            if constexpr (std::is_same_v<Node, leaf_node>) {
                std::destroy_n(node->keys(), node->count);
            } else if (node->count >= 2) {
                std::destroy_n(node->keys(), node->count - 1);
            }
        }
        constexpr bool node_uses_pool =
            use_pool_v && (alignof(Node) <= 16) && (sizeof(Node) <= internal::slab_pool::max_bytes);
        if constexpr (node_uses_pool) {
            internal::slab_pool::deallocate(node, sizeof(Node));
        } else {
            ::operator delete(node, std::align_val_t{alignof(Node)});
        }
    }

    template <typename... Args>
    static void raw_emplace_at(T* arr, std::size_t count, std::size_t pos, Args&&... args) {
        T tmp(std::forward<Args>(args)...);
        if constexpr (is_trivially_relocatable_v<T>) {
            if (pos < count) {
                std::memmove(static_cast<void*>(arr + pos + 1),
                             static_cast<const void*>(arr + pos),
                             (count - pos) * sizeof(T));
            }
            std::construct_at(arr + pos, std::move(tmp));
        } else {
            if (pos == count) {
                std::construct_at(arr + count, std::move(tmp));
            } else {
                std::construct_at(arr + count, std::move(arr[count - 1]));
                std::move_backward(arr + pos, arr + count - 1, arr + count);
                arr[pos] = std::move(tmp);
            }
        }
    }

    static void raw_erase_range(T* arr, std::size_t count, std::size_t pos, std::size_t del) noexcept(is_nothrow_erase_v) {
        if (del == 0) return;
        if constexpr (is_trivially_relocatable_v<T>) {
            if constexpr (!std::is_trivially_destructible_v<T>) {
                std::destroy_n(arr + pos, del);
            }
            if (pos + del < count) {
                std::memmove(static_cast<void*>(arr + pos),
                             static_cast<const void*>(arr + pos + del),
                             (count - pos - del) * sizeof(T));
            }
        } else {
            std::move(arr + pos + del, arr + count, arr + pos);
            if constexpr (!std::is_trivially_destructible_v<T>) {
                std::destroy_n(arr + count - del, del);
            }
        }
    }

    static void raw_relocate_append(T* dst, std::size_t dst_count, T* src, std::size_t src_start, std::size_t n) {
        if (n == 0) return;
        if constexpr (is_trivially_relocatable_v<T>) {
            std::memcpy(static_cast<void*>(dst + dst_count),
                        static_cast<const void*>(src + src_start),
                        n * sizeof(T));
        } else {
            std::uninitialized_move_n(src + src_start, n, dst + dst_count);
            std::destroy_n(src + src_start, n);
        }
    }

    static void raw_relocate_prepend_one(T* dst, std::size_t dst_count, T* src_elem) {
        if constexpr (is_trivially_relocatable_v<T>) {
            if (dst_count > 0) {
                std::memmove(static_cast<void*>(dst + 1),
                             static_cast<const void*>(dst),
                             dst_count * sizeof(T));
            }
            std::memcpy(static_cast<void*>(dst), static_cast<const void*>(src_elem), sizeof(T));
        } else {
            if (dst_count == 0) {
                std::construct_at(dst, std::move(*src_elem));
            } else {
                std::construct_at(dst + dst_count, std::move(dst[dst_count - 1]));
                std::move_backward(dst, dst + dst_count - 1, dst + dst_count);
                dst[0] = std::move(*src_elem);
            }
            std::destroy_at(src_elem);
        }
    }

    [[nodiscard]] std::uint16_t leaf_lower_pos(const leaf_node* leaf, const T& val) const noexcept {
        const T* k = leaf->keys();
        const std::uint16_t n = leaf->count;
        if constexpr (max_leaf_keys <= 32 && std::is_arithmetic_v<T>) {
            std::uint16_t i = 0;
            while (i < n && _comp(k[i], val)) ++i;
            return i;
        } else {
            return static_cast<std::uint16_t>(std::lower_bound(k, k + n, val, _comp) - k);
        }
    }

    [[nodiscard]] std::uint16_t leaf_upper_pos(const leaf_node* leaf, const T& val) const noexcept {
        const T* k = leaf->keys();
        const std::uint16_t n = leaf->count;
        if constexpr (max_leaf_keys <= 32 && std::is_arithmetic_v<T>) {
            std::uint16_t i = 0;
            while (i < n && !_comp(val, k[i])) ++i;
            return i;
        } else {
            return static_cast<std::uint16_t>(std::upper_bound(k, k + n, val, _comp) - k);
        }
    }

    [[nodiscard]] std::uint16_t internal_lower_child(const internal_node* node, const T& val) const noexcept {
        const T* k = node->keys();
        const std::uint16_t m = node->count - 1;
        if constexpr (max_children <= 32 && std::is_arithmetic_v<T>) {
            std::uint16_t i = 0;
            while (i < m && _comp(k[i], val)) ++i;
            return i;
        } else {
            return static_cast<std::uint16_t>(std::lower_bound(k, k + m, val, _comp) - k);
        }
    }

    [[nodiscard]] std::uint16_t internal_upper_child(const internal_node* node, const T& val) const noexcept {
        const T* k = node->keys();
        const std::uint16_t m = node->count - 1;
        if constexpr (max_children <= 32 && std::is_arithmetic_v<T>) {
            std::uint16_t i = 0;
            while (i < m && !_comp(val, k[i])) ++i;
            return i;
        } else {
            return static_cast<std::uint16_t>(std::upper_bound(k, k + m, val, _comp) - k);
        }
    }

    [[nodiscard]] std::pair<leaf_node*, std::uint16_t> locate_by_order(size_type idx) const noexcept {
        base_node* cur = _root;
        while (!cur->is_leaf) {
            auto* in = static_cast<internal_node*>(cur);
            std::uint16_t i = 0;
            while (i + 1 < in->count && idx >= in->child_sizes[i]) {
                idx -= in->child_sizes[i];
                ++i;
            }
            cur = in->children[i];
        }
        return {static_cast<leaf_node*>(cur), static_cast<std::uint16_t>(idx)};
    }

    [[nodiscard]] leaf_node* find_leaf_upper(const T& val) const noexcept {
        base_node* cur = _root;
        while (!cur->is_leaf) {
            auto* in = static_cast<internal_node*>(cur);
            cur = in->children[internal_upper_child(in, val)];
        }
        return static_cast<leaf_node*>(cur);
    }

    [[nodiscard]] leaf_node* find_leaf_lower(const T& val) const noexcept {
        base_node* cur = _root;
        while (!cur->is_leaf) {
            auto* in = static_cast<internal_node*>(cur);
            cur = in->children[internal_lower_child(in, val)];
        }
        return static_cast<leaf_node*>(cur);
    }

    static std::uint16_t index_in_parent(const internal_node* p, const base_node* child) noexcept {
        for (std::uint16_t i = 0; i < p->count; ++i) {
            if (p->children[i] == child) return i;
        }
        return 0;
    }

    static void update_sizes_up(base_node* node, difference_type delta) noexcept {
        while (node->parent != nullptr) {
            internal_node* p = node->parent;
            const std::uint16_t idx = index_in_parent(p, node);
            p->child_sizes[idx] = static_cast<std::uint32_t>(
                static_cast<difference_type>(p->child_sizes[idx]) + delta
            );
            node = p;
        }
    }

    CP_NOINLINE void split_leaf_and_propagate(leaf_node* left, T& out_sep, leaf_node*& out_right) {
        leaf_node* right = alloc_node<leaf_node>();
        const std::uint16_t left_cnt  = static_cast<std::uint16_t>(leaf_order);
        const std::uint16_t right_cnt = static_cast<std::uint16_t>(left->count - left_cnt);

        raw_relocate_append(right->keys(), 0, left->keys(), left_cnt, right_cnt);
        left->count  = left_cnt;
        right->count = right_cnt;

        right->next = left->next;
        right->prev = left;
        if (left->next != nullptr) {
            left->next->prev = right;
        } else {
            _tail_leaf = right;
        }
        left->next = right;

        out_sep   = right->keys()[0];
        out_right = right;
    }

    CP_NOINLINE void insert_into_parent(base_node* left, size_type left_sz, T sep, base_node* right, size_type right_sz) {
        while (true) {
            if (left->parent == nullptr) {
                internal_node* new_root = alloc_node<internal_node>();
                std::construct_at(new_root->keys(), std::move(sep));
                new_root->children[0]    = left;
                new_root->children[1]    = right;
                new_root->child_sizes[0] = static_cast<std::uint32_t>(left_sz);
                new_root->child_sizes[1] = static_cast<std::uint32_t>(right_sz);
                new_root->count          = 2;
                left->parent             = new_root;
                right->parent            = new_root;
                _root                    = new_root;
                return;
            }

            internal_node* p = left->parent;
            const std::uint16_t idx = index_in_parent(p, left);
            p->child_sizes[idx] = static_cast<std::uint32_t>(left_sz);

            const std::uint16_t num_keys = p->count - 1;
            raw_emplace_at(p->keys(), num_keys, idx, std::move(sep));
            for (std::uint16_t j = p->count; j > idx + 1; --j) {
                p->children[j]    = p->children[j - 1];
                p->child_sizes[j] = p->child_sizes[j - 1];
            }
            p->children[idx + 1]    = right;
            p->child_sizes[idx + 1] = static_cast<std::uint32_t>(right_sz);
            right->parent           = p;
            ++p->count;

            if (p->count <= max_children) [[likely]] {
                return;
            }

            internal_node* r_in = alloc_node<internal_node>();
            constexpr std::uint16_t l_children = static_cast<std::uint16_t>(internal_order);
            constexpr std::uint16_t r_children = static_cast<std::uint16_t>(max_children + 1 - l_children);

            T up_sep(std::move(p->keys()[l_children - 1]));
            if constexpr (!std::is_trivially_destructible_v<T>) {
                std::destroy_at(p->keys() + (l_children - 1));
            }
            raw_relocate_append(r_in->keys(), 0, p->keys(), l_children, r_children - 1);

            size_type l_total = 0;
            for (std::uint16_t j = 0; j < l_children; ++j) {
                l_total += p->child_sizes[j];
            }

            size_type r_total = 0;
            for (std::uint16_t j = 0; j < r_children; ++j) {
                base_node* ch        = p->children[l_children + j];
                r_in->children[j]    = ch;
                r_in->child_sizes[j] = p->child_sizes[l_children + j];
                ch->parent           = r_in;
                r_total             += r_in->child_sizes[j];
            }

            p->count    = l_children;
            r_in->count = r_children;

            left     = p;
            left_sz  = l_total;
            sep      = std::move(up_sep);
            right    = r_in;
            right_sz = r_total;
        }
    }

    CP_NOINLINE void rebalance_internal(internal_node* node) noexcept(is_nothrow_erase_v) {
        while (true) {
            if (node == _root) {
                if (node->count == 1) {
                    base_node* only_child = node->children[0];
                    only_child->parent    = nullptr;
                    _root                 = only_child;
                    free_node(node);
                }
                return;
            }

            if (node->count >= internal_order) return;

            internal_node* p = node->parent;
            const std::uint16_t idx = index_in_parent(p, node);

            if (idx > 0) {
                auto* left = static_cast<internal_node*>(p->children[idx - 1]);
                if (left->count > internal_order) {
                    const std::uint16_t node_keys = node->count - 1;
                    raw_emplace_at(node->keys(), node_keys, 0, std::move(p->keys()[idx - 1]));
                    p->keys()[idx - 1] = std::move(left->keys()[left->count - 2]);
                    if constexpr (!std::is_trivially_destructible_v<T>) {
                        std::destroy_at(left->keys() + (left->count - 2));
                    }

                    for (std::uint16_t j = node->count; j > 0; --j) {
                        node->children[j]    = node->children[j - 1];
                        node->child_sizes[j] = node->child_sizes[j - 1];
                    }
                    base_node* moved        = left->children[left->count - 1];
                    const std::uint32_t msz = left->child_sizes[left->count - 1];
                    node->children[0]       = moved;
                    node->child_sizes[0]    = msz;
                    moved->parent           = node;

                    ++node->count;
                    --left->count;
                    p->child_sizes[idx]     += msz;
                    p->child_sizes[idx - 1] -= msz;
                    return;
                }
            }

            if (idx + 1 < p->count) {
                auto* right = static_cast<internal_node*>(p->children[idx + 1]);
                if (right->count > internal_order) {
                    std::construct_at(node->keys() + (node->count - 1), std::move(p->keys()[idx]));
                    p->keys()[idx] = std::move(right->keys()[0]);
                    raw_erase_range(right->keys(), right->count - 1, 0, 1);

                    base_node* moved              = right->children[0];
                    const std::uint32_t msz       = right->child_sizes[0];
                    node->children[node->count]    = moved;
                    node->child_sizes[node->count] = msz;
                    moved->parent                  = node;

                    for (std::uint16_t j = 0; j + 1 < right->count; ++j) {
                        right->children[j]    = right->children[j + 1];
                        right->child_sizes[j] = right->child_sizes[j + 1];
                    }

                    ++node->count;
                    --right->count;
                    p->child_sizes[idx]     += msz;
                    p->child_sizes[idx + 1] -= msz;
                    return;
                }
            }

            internal_node* left  = nullptr;
            internal_node* right = nullptr;
            std::uint16_t sep_idx = 0;
            if (idx > 0) {
                left    = static_cast<internal_node*>(p->children[idx - 1]);
                right   = node;
                sep_idx = idx - 1;
            } else {
                left    = node;
                right   = static_cast<internal_node*>(p->children[idx + 1]);
                sep_idx = idx;
            }

            std::construct_at(left->keys() + (left->count - 1), std::move(p->keys()[sep_idx]));
            raw_relocate_append(left->keys(), left->count, right->keys(), 0, right->count - 1);

            for (std::uint16_t j = 0; j < right->count; ++j) {
                base_node* ch                      = right->children[j];
                left->children[left->count + j]    = ch;
                left->child_sizes[left->count + j] = right->child_sizes[j];
                ch->parent                         = left;
            }
            left->count  = static_cast<std::uint16_t>(left->count + right->count);
            right->count = 1;
            free_node(right);

            p->child_sizes[sep_idx] += p->child_sizes[sep_idx + 1];
            raw_erase_range(p->keys(), p->count - 1, sep_idx, 1);
            for (std::uint16_t j = sep_idx + 1; j + 1 < p->count; ++j) {
                p->children[j]    = p->children[j + 1];
                p->child_sizes[j] = p->child_sizes[j + 1];
            }
            --p->count;
            node = p;
        }
    }

    CP_NOINLINE void rebalance_leaf(leaf_node* leaf) noexcept(is_nothrow_erase_v) {
        internal_node* p = leaf->parent;
        const std::uint16_t idx = index_in_parent(p, leaf);

        if (idx > 0) {
            auto* left = static_cast<leaf_node*>(p->children[idx - 1]);
            if (left->count > leaf_order) {
                raw_relocate_prepend_one(leaf->keys(), leaf->count, left->keys() + (left->count - 1));
                --left->count;
                ++leaf->count;
                --p->child_sizes[idx - 1];
                ++p->child_sizes[idx];
                p->keys()[idx - 1] = leaf->keys()[0];
                return;
            }
        }

        if (idx + 1 < p->count) {
            auto* right = static_cast<leaf_node*>(p->children[idx + 1]);
            if (right->count > leaf_order) {
                raw_relocate_append(leaf->keys(), leaf->count, right->keys(), 0, 1);
                if constexpr (is_trivially_relocatable_v<T>) {
                    std::memmove(static_cast<void*>(right->keys()),
                                 static_cast<const void*>(right->keys() + 1),
                                 (right->count - 1) * sizeof(T));
                } else {
                    std::move(right->keys() + 1, right->keys() + right->count, right->keys());
                    if constexpr (!std::is_trivially_destructible_v<T>) {
                        std::destroy_at(right->keys() + (right->count - 1));
                    }
                }
                ++leaf->count;
                --right->count;
                ++p->child_sizes[idx];
                --p->child_sizes[idx + 1];
                p->keys()[idx] = right->keys()[0];
                return;
            }
        }

        leaf_node* left  = nullptr;
        leaf_node* right = nullptr;
        std::uint16_t sep_idx = 0;
        if (idx > 0) {
            left    = static_cast<leaf_node*>(p->children[idx - 1]);
            right   = leaf;
            sep_idx = idx - 1;
        } else {
            left    = leaf;
            right   = static_cast<leaf_node*>(p->children[idx + 1]);
            sep_idx = idx;
        }

        raw_relocate_append(left->keys(), left->count, right->keys(), 0, right->count);
        left->count  = static_cast<std::uint16_t>(left->count + right->count);
        right->count = 0;

        left->next = right->next;
        if (right->next != nullptr) {
            right->next->prev = left;
        } else {
            _tail_leaf = left;
        }
        free_node(right);

        p->child_sizes[sep_idx] += p->child_sizes[sep_idx + 1];
        raw_erase_range(p->keys(), p->count - 1, sep_idx, 1);
        for (std::uint16_t j = sep_idx + 1; j + 1 < p->count; ++j) {
            p->children[j]    = p->children[j + 1];
            p->child_sizes[j] = p->child_sizes[j + 1];
        }
        --p->count;
        rebalance_internal(p);
    }

    void erase_from_leaf(leaf_node* leaf, std::uint16_t pos) noexcept(is_nothrow_erase_v) {
        raw_erase_range(leaf->keys(), leaf->count, pos, 1);
        --leaf->count;
        --_size;
        update_sizes_up(leaf, -1);

        if (leaf == _root) {
            if (leaf->count == 0) {
                free_node(leaf);
                _root = _head_leaf = _tail_leaf = nullptr;
            }
            return;
        }
        if (leaf->count < leaf_order) [[unlikely]] {
            rebalance_leaf(leaf);
        }
    }

    template <typename... Args>
    std::pair<leaf_node*, std::uint16_t> insert_into_leaf(leaf_node* leaf, std::uint16_t pos, Args&&... args) {
        raw_emplace_at(leaf->keys(), leaf->count, pos, std::forward<Args>(args)...);
        ++leaf->count;
        ++_size;
        update_sizes_up(leaf, 1);

        if (leaf->count <= max_leaf_keys) [[likely]] {
            return {leaf, pos};
        }

        T sep = leaf->keys()[leaf_order];
        leaf_node* right = nullptr;
        split_leaf_and_propagate(leaf, sep, right);
        constexpr std::uint16_t split_at = static_cast<std::uint16_t>(leaf_order);

        insert_into_parent(leaf, leaf->count, std::move(sep), right, right->count);

        if (pos < split_at) {
            return {leaf, pos};
        }
        return {right, static_cast<std::uint16_t>(pos - split_at)};
    }

    static void destroy_subtree(base_node* node) noexcept {
        if (!node) return;
        if (node->is_leaf) {
            free_node(static_cast<leaf_node*>(node));
        } else {
            auto* in = static_cast<internal_node*>(node);
            for (std::uint16_t i = 0; i < in->count; ++i) {
                destroy_subtree(in->children[i]);
            }
            free_node(in);
        }
    }

    template <typename ValueSource>
    void build_from_sorted(ValueSource&& get_val, size_type n) {
        clear();
        if (n == 0) return;

        if (n <= max_leaf_keys) {
            leaf_node* leaf = alloc_node<leaf_node>();
            T* dst = leaf->keys();
            for (size_type i = 0; i < n; ++i) {
                std::construct_at(dst + i, get_val(i));
            }
            leaf->count = static_cast<std::uint16_t>(n);
            _root = _head_leaf = _tail_leaf = leaf;
            _size = n;
            return;
        }

        struct level_entry {
            base_node* node;
            const T* min_key;
            size_type sz;
        };

        const size_type num_leaves = (n + max_leaf_keys - 1) / max_leaf_keys;
        const size_type base_cnt   = n / num_leaves;
        const size_type rem_cnt    = n % num_leaves;

        dynamic_array<level_entry> level;
        level.reserve(num_leaves);

        size_type offset = 0;
        leaf_node* prev_leaf = nullptr;
        for (size_type l = 0; l < num_leaves; ++l) {
            const size_type cnt = base_cnt + (l < rem_cnt ? 1 : 0);
            leaf_node* leaf = alloc_node<leaf_node>();
            T* dst = leaf->keys();
            for (size_type i = 0; i < cnt; ++i) {
                std::construct_at(dst + i, get_val(offset + i));
            }
            leaf->count = static_cast<std::uint16_t>(cnt);
            leaf->prev  = prev_leaf;
            if (prev_leaf) prev_leaf->next = leaf;
            else _head_leaf = leaf;
            prev_leaf = leaf;
            level.push_back({leaf, leaf->keys(), cnt});
            offset += cnt;
        }
        _tail_leaf = prev_leaf;

        while (level.size() > 1) {
            const size_type k           = level.size();
            const size_type num_parents = (k + max_children - 1) / max_children;
            const size_type p_base      = k / num_parents;
            const size_type p_rem       = k % num_parents;

            dynamic_array<level_entry> next_level;
            next_level.reserve(num_parents);

            size_type cur = 0;
            for (size_type p = 0; p < num_parents; ++p) {
                const size_type ch_cnt = p_base + (p < p_rem ? 1 : 0);
                internal_node* in = alloc_node<internal_node>();
                in->count = static_cast<std::uint16_t>(ch_cnt);
                size_type total_sz = 0;
                for (size_type j = 0; j < ch_cnt; ++j) {
                    const auto& e      = level[cur + j];
                    in->children[j]    = e.node;
                    in->child_sizes[j] = static_cast<std::uint32_t>(e.sz);
                    e.node->parent     = in;
                    total_sz          += e.sz;
                    if (j > 0) {
                        std::construct_at(in->keys() + (j - 1), *e.min_key);
                    }
                }
                next_level.push_back({in, level[cur].min_key, total_sz});
                cur += ch_cnt;
            }
            level = std::move(next_level);
        }

        _root = level[0].node;
        _size = n;
    }

public:
    class const_iterator {
        friend class indexed_multiset;

        const indexed_multiset* _tree = nullptr;
        const leaf_node* _leaf        = nullptr;
        std::uint32_t _pos            = 0;

        constexpr const_iterator(const indexed_multiset* tree, const leaf_node* leaf, std::uint32_t pos) noexcept
            : _tree(tree), _leaf(leaf), _pos(pos) {}

    public:
        using iterator_category = std::random_access_iterator_tag;
        using iterator_concept  = std::random_access_iterator_tag;
        using value_type        = T;
        using difference_type   = std::ptrdiff_t;
        using pointer           = const T*;
        using reference         = const T&;

        constexpr const_iterator() noexcept = default;

        [[nodiscard]] size_type rank() const noexcept {
            if (_leaf == nullptr) return _tree ? _tree->_size : 0;
            size_type r = _pos;
            const base_node* cur = _leaf;
            while (cur->parent != nullptr) {
                const internal_node* p = cur->parent;
                for (std::uint16_t i = 0; i < p->count; ++i) {
                    if (p->children[i] == cur) break;
                    r += p->child_sizes[i];
                }
                cur = p;
            }
            return r;
        }

        [[nodiscard]] reference operator*() const noexcept {
            return _leaf->keys()[_pos];
        }

        [[nodiscard]] pointer operator->() const noexcept {
            return _leaf->keys() + _pos;
        }

        const_iterator& operator++() noexcept {
            ++_pos;
            if (_pos >= _leaf->count) [[unlikely]] {
                _leaf = _leaf->next;
                _pos  = 0;
            }
            return *this;
        }

        const_iterator operator++(int) noexcept {
            const_iterator tmp = *this;
            ++*this;
            return tmp;
        }

        const_iterator& operator--() noexcept {
            if (_leaf == nullptr) [[unlikely]] {
                _leaf = _tree->_tail_leaf;
                _pos  = _leaf->count - 1;
            } else if (_pos == 0) [[unlikely]] {
                _leaf = _leaf->prev;
                _pos  = _leaf->count - 1;
            } else {
                --_pos;
            }
            return *this;
        }

        const_iterator operator--(int) noexcept {
            const_iterator tmp = *this;
            --*this;
            return tmp;
        }

        const_iterator& operator+=(difference_type n) noexcept {
            if (n == 0) return *this;
            if (_leaf != nullptr) {
                const difference_type np = static_cast<difference_type>(_pos) + n;
                if (np >= 0 && np < static_cast<difference_type>(_leaf->count)) [[likely]] {
                    _pos = static_cast<std::uint32_t>(np);
                    return *this;
                }
            }
            const size_type target = static_cast<size_type>(static_cast<difference_type>(rank()) + n);
            *this = _tree->iter_at(target);
            return *this;
        }

        const_iterator& operator-=(difference_type n) noexcept {
            return *this += -n;
        }

        [[nodiscard]] friend const_iterator operator+(const_iterator it, difference_type n) noexcept {
            return it += n;
        }

        [[nodiscard]] friend const_iterator operator+(difference_type n, const_iterator it) noexcept {
            return it += n;
        }

        [[nodiscard]] friend const_iterator operator-(const_iterator it, difference_type n) noexcept {
            return it -= n;
        }

        [[nodiscard]] friend difference_type operator-(const const_iterator& lhs, const const_iterator& rhs) noexcept {
            if (lhs._leaf == rhs._leaf) [[likely]] {
                return static_cast<difference_type>(lhs._pos) - static_cast<difference_type>(rhs._pos);
            }
            return static_cast<difference_type>(lhs.rank()) - static_cast<difference_type>(rhs.rank());
        }

        [[nodiscard]] reference operator[](difference_type n) const noexcept {
            return *(*this + n);
        }

        [[nodiscard]] friend bool operator==(const const_iterator& lhs, const const_iterator& rhs) noexcept {
            return lhs._leaf == rhs._leaf && lhs._pos == rhs._pos && lhs._tree == rhs._tree;
        }

        [[nodiscard]] friend std::strong_ordering operator<=>(const const_iterator& lhs, const const_iterator& rhs) noexcept {
            if (lhs._leaf == rhs._leaf) {
                return lhs._pos <=> rhs._pos;
            }
            return lhs.rank() <=> rhs.rank();
        }
    };

    using iterator               = const_iterator;
    using reverse_iterator       = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    // --- Constructors & Destructor ---
    indexed_multiset() noexcept(std::is_nothrow_default_constructible_v<Compare>) = default;

    explicit indexed_multiset(const Compare& comp) noexcept(std::is_nothrow_copy_constructible_v<Compare>)
        : _comp(comp) {}

    template <std::input_iterator InputIt>
    indexed_multiset(InputIt first, InputIt last, const Compare& comp = Compare{})
        : _comp(comp) {
        assign(first, last);
    }

    indexed_multiset(std::initializer_list<T> init, const Compare& comp = Compare{})
        : _comp(comp) {
        assign(init.begin(), init.end());
    }

    indexed_multiset(const indexed_multiset& rhs) : _comp(rhs._comp) {
        if (rhs._size == 0) return;
        dynamic_array<const T*> ptrs;
        ptrs.reserve(rhs._size);
        for (const leaf_node* cur = rhs._head_leaf; cur != nullptr; cur = cur->next) {
            for (std::uint16_t i = 0; i < cur->count; ++i) {
                ptrs.push_back(cur->keys() + i);
            }
        }
        build_from_sorted([&ptrs](size_type i) -> const T& { return *ptrs[i]; }, ptrs.size());
    }

    indexed_multiset(indexed_multiset&& rhs) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : _root(std::exchange(rhs._root, nullptr)),
          _head_leaf(std::exchange(rhs._head_leaf, nullptr)),
          _tail_leaf(std::exchange(rhs._tail_leaf, nullptr)),
          _size(std::exchange(rhs._size, 0)),
          _comp(std::move(rhs._comp)) {}

    ~indexed_multiset() noexcept {
        clear();
    }

    indexed_multiset& operator=(const indexed_multiset& rhs) {
        if (this == &rhs) return *this;
        indexed_multiset tmp(rhs);
        swap(tmp);
        return *this;
    }

    indexed_multiset& operator=(indexed_multiset&& rhs) noexcept(std::is_nothrow_move_assignable_v<Compare>) {
        if (this == &rhs) return *this;
        clear();
        _root      = std::exchange(rhs._root, nullptr);
        _head_leaf = std::exchange(rhs._head_leaf, nullptr);
        _tail_leaf = std::exchange(rhs._tail_leaf, nullptr);
        _size      = std::exchange(rhs._size, 0);
        _comp      = std::move(rhs._comp);
        return *this;
    }

    indexed_multiset& operator=(std::initializer_list<T> init) {
        assign(init.begin(), init.end());
        return *this;
    }

    // --- Capacity ---
    [[nodiscard]] bool empty() const noexcept {
        return _size == 0;
    }

    [[nodiscard]] size_type size() const noexcept {
        return _size;
    }

    [[nodiscard]] constexpr size_type max_size() const noexcept {
        return std::numeric_limits<std::uint32_t>::max();
    }

    void clear() noexcept {
        destroy_subtree(_root);
        _root      = nullptr;
        _head_leaf = nullptr;
        _tail_leaf = nullptr;
        _size      = 0;
    }

    template <std::input_iterator InputIt>
    void assign(InputIt first, InputIt last) {
        dynamic_array<T> arr(first, last);
        std::sort(arr.begin(), arr.end(), _comp);
        build_from_sorted([&arr](size_type i) -> T&& { return std::move(arr[i]); }, arr.size());
    }

    void assign(std::initializer_list<T> init) {
        assign(init.begin(), init.end());
    }

    // --- Iterators ---
    [[nodiscard]] const_iterator begin() const noexcept {
        return const_iterator(this, _head_leaf, 0);
    }

    [[nodiscard]] const_iterator cbegin() const noexcept {
        return begin();
    }

    [[nodiscard]] const_iterator end() const noexcept {
        return const_iterator(this, nullptr, 0);
    }

    [[nodiscard]] const_iterator cend() const noexcept {
        return end();
    }

    [[nodiscard]] const_reverse_iterator rbegin() const noexcept {
        return const_reverse_iterator(end());
    }

    [[nodiscard]] const_reverse_iterator crbegin() const noexcept {
        return const_reverse_iterator(cend());
    }

    [[nodiscard]] const_reverse_iterator rend() const noexcept {
        return const_reverse_iterator(begin());
    }

    [[nodiscard]] const_reverse_iterator crend() const noexcept {
        return const_reverse_iterator(cbegin());
    }

    // --- Element Access & Order Statistics ---
    [[nodiscard]] const_reference operator[](size_type idx) const noexcept {
        auto [leaf, pos] = locate_by_order(idx);
        return leaf->keys()[pos];
    }

    [[nodiscard]] const_reference at(size_type idx) const {
        if (idx >= _size) [[unlikely]] {
            throw std::out_of_range("indexed_multiset::at");
        }
        return (*this)[idx];
    }

    [[nodiscard]] const_reference kth(difference_type k) const {
        if (k < 0) k += static_cast<difference_type>(_size);
        if (k < 0 || static_cast<size_type>(k) >= _size) [[unlikely]] {
            throw std::out_of_range("indexed_multiset::kth");
        }
        return (*this)[static_cast<size_type>(k)];
    }

    [[nodiscard]] const_iterator iter_at(size_type idx) const noexcept {
        if (idx >= _size) return end();
        auto [leaf, pos] = locate_by_order(idx);
        return const_iterator(this, leaf, pos);
    }

    [[nodiscard]] const_reference front() const noexcept {
        return _head_leaf->keys()[0];
    }

    [[nodiscard]] const_reference back() const noexcept {
        return _tail_leaf->keys()[_tail_leaf->count - 1];
    }

    [[nodiscard]] const_reference min() const noexcept {
        return front();
    }

    [[nodiscard]] const_reference max() const noexcept {
        return back();
    }

    [[nodiscard]] const_reference lower_median() const {
        if (_size == 0) [[unlikely]] throw std::out_of_range("indexed_multiset::lower_median");
        return (*this)[(_size - 1) >> 1];
    }

    [[nodiscard]] const_reference upper_median() const {
        if (_size == 0) [[unlikely]] throw std::out_of_range("indexed_multiset::upper_median");
        return (*this)[_size >> 1];
    }

    [[nodiscard]] const_reference median() const {
        return lower_median();
    }

    // --- Modifiers ---
    iterator insert(const T& val) {
        return emplace(val);
    }

    iterator insert(T&& val) {
        return emplace(std::move(val));
    }

    template <typename... Args>
    iterator emplace(Args&&... args) {
        if (_root == nullptr) [[unlikely]] {
            leaf_node* root = alloc_node<leaf_node>();
            std::construct_at(root->keys(), std::forward<Args>(args)...);
            root->count = 1;
            _root = _head_leaf = _tail_leaf = root;
            _size = 1;
            return const_iterator(this, root, 0);
        }

        T val(std::forward<Args>(args)...);
        leaf_node* leaf = find_leaf_upper(val);
        const std::uint16_t pos = leaf_upper_pos(leaf, val);
        auto [res_leaf, res_pos] = insert_into_leaf(leaf, pos, std::move(val));
        return const_iterator(this, res_leaf, res_pos);
    }

    std::pair<iterator, bool> insert_unique(const T& val) {
        return emplace_unique(val);
    }

    std::pair<iterator, bool> insert_unique(T&& val) {
        return emplace_unique(std::move(val));
    }

    template <typename... Args>
    std::pair<iterator, bool> emplace_unique(Args&&... args) {
        if (_root == nullptr) [[unlikely]] {
            leaf_node* root = alloc_node<leaf_node>();
            std::construct_at(root->keys(), std::forward<Args>(args)...);
            root->count = 1;
            _root = _head_leaf = _tail_leaf = root;
            _size = 1;
            return {const_iterator(this, root, 0), true};
        }

        T val(std::forward<Args>(args)...);
        leaf_node* leaf = find_leaf_lower(val);
        const std::uint16_t pos = leaf_lower_pos(leaf, val);

        if (pos < leaf->count) {
            if (!_comp(val, leaf->keys()[pos])) {
                return {const_iterator(this, leaf, pos), false};
            }
        } else if (leaf->next != nullptr) {
            if (!_comp(val, leaf->next->keys()[0])) {
                return {const_iterator(this, leaf->next, 0), false};
            }
        }

        auto [res_leaf, res_pos] = insert_into_leaf(leaf, pos, std::move(val));
        return {const_iterator(this, res_leaf, res_pos), true};
    }

    iterator erase(const_iterator pos) noexcept(is_nothrow_erase_v) {
        const size_type r = pos.rank();
        erase_at(r);
        return iter_at(r);
    }

    iterator erase(const_iterator first, const_iterator last) noexcept(is_nothrow_erase_v) {
        const size_type r = first.rank();
        size_type cnt = static_cast<size_type>(last - first);
        if (cnt == 0) return iter_at(r);
        if (cnt == _size) {
            clear();
            return end();
        }

        while (cnt > 0) {
            auto [leaf, pos] = locate_by_order(r);
            if (leaf == _root) {
                const size_type del = std::min<size_type>(cnt, leaf->count - pos);
                raw_erase_range(leaf->keys(), leaf->count, pos, del);
                leaf->count -= static_cast<std::uint16_t>(del);
                _size -= del;
                cnt   -= del;
                if (leaf->count == 0) {
                    free_node(leaf);
                    _root = _head_leaf = _tail_leaf = nullptr;
                }
            } else if (leaf->count > leaf_order && cnt > 1) {
                const size_type del = std::min<size_type>({cnt, static_cast<size_type>(leaf->count - pos), leaf->count - leaf_order});
                raw_erase_range(leaf->keys(), leaf->count, pos, del);
                leaf->count -= static_cast<std::uint16_t>(del);
                _size -= del;
                cnt   -= del;
                update_sizes_up(leaf, -static_cast<difference_type>(del));
            } else {
                erase_from_leaf(leaf, pos);
                --cnt;
            }
        }
        return iter_at(r);
    }

    void erase_at(size_type idx) noexcept(is_nothrow_erase_v) {
        auto [leaf, pos] = locate_by_order(idx);
        erase_from_leaf(leaf, pos);
    }

    bool erase_one(const T& val) noexcept(is_nothrow_erase_v) {
        const_iterator it = find(val);
        if (it == end()) return false;
        erase_from_leaf(const_cast<leaf_node*>(it._leaf), static_cast<std::uint16_t>(it._pos));
        return true;
    }

    size_type erase_all(const T& val) noexcept(is_nothrow_erase_v) {
        const_iterator lb = lower_bound(val);
        const_iterator ub = upper_bound(val);
        const size_type cnt = static_cast<size_type>(ub - lb);
        if (cnt > 0) erase(lb, ub);
        return cnt;
    }

    size_type erase_range(const T& l, const T& r) noexcept(is_nothrow_erase_v) {
        if (_comp(r, l)) return 0;
        const_iterator lb = lower_bound(l);
        const_iterator ub = upper_bound(r);
        const size_type cnt = static_cast<size_type>(ub - lb);
        if (cnt > 0) erase(lb, ub);
        return cnt;
    }

    size_type unique() {
        return unique([this](const T& a, const T& b) { return !_comp(a, b); });
    }

    template <typename BinaryPred>
    size_type unique(BinaryPred pred) {
        if (_size <= 1) return 0;

        const leaf_node* dup_leaf = nullptr;
        std::uint16_t dup_pos     = 0;
        const T* prev             = &_head_leaf->keys()[0];

        for (const leaf_node* cur = _head_leaf; cur != nullptr; cur = cur->next) {
            const std::uint16_t start = (cur == _head_leaf) ? 1 : 0;
            for (std::uint16_t i = start; i < cur->count; ++i) {
                const T& val = cur->keys()[i];
                if (pred(*prev, val)) {
                    dup_leaf = cur;
                    dup_pos  = i;
                    goto found_dup;
                }
                prev = &val;
            }
        }
        return 0;

    found_dup:
        dynamic_array<T> kept;
        kept.reserve(_size);

        for (const leaf_node* cur = _head_leaf; cur != nullptr; cur = cur->next) {
            const std::uint16_t limit = (cur == dup_leaf) ? dup_pos : cur->count;
            for (std::uint16_t i = 0; i < limit; ++i) {
                kept.push_back(cur->keys()[i]);
            }
            if (cur == dup_leaf) break;
        }

        for (const leaf_node* cur = dup_leaf; cur != nullptr; cur = cur->next) {
            const std::uint16_t start = (cur == dup_leaf) ? static_cast<std::uint16_t>(dup_pos + 1) : 0;
            for (std::uint16_t i = start; i < cur->count; ++i) {
                const T& val = cur->keys()[i];
                if (!pred(kept.back(), val)) {
                    kept.push_back(val);
                }
            }
        }

        const size_type removed = _size - kept.size();
        build_from_sorted([&kept](size_type i) -> T&& { return std::move(kept[i]); }, kept.size());
        return removed;
    }

    void pop_front() noexcept(is_nothrow_erase_v) {
        erase_from_leaf(_head_leaf, 0);
    }

    void pop_back() noexcept(is_nothrow_erase_v) {
        erase_from_leaf(_tail_leaf, static_cast<std::uint16_t>(_tail_leaf->count - 1));
    }

    [[nodiscard]] T extract_min() noexcept(is_nothrow_erase_v) {
        T val(std::move(_head_leaf->keys()[0]));
        erase_from_leaf(_head_leaf, 0);
        return val;
    }

    [[nodiscard]] T extract_max() noexcept(is_nothrow_erase_v) {
        const std::uint16_t last = _tail_leaf->count - 1;
        T val(std::move(_tail_leaf->keys()[last]));
        erase_from_leaf(_tail_leaf, last);
        return val;
    }

    iterator modify(const_iterator pos, T new_val) {
        auto* leaf = const_cast<leaf_node*>(pos._leaf);
        const std::uint16_t idx = static_cast<std::uint16_t>(pos._pos);

        bool ok_left  = true;
        bool ok_right = true;
        if (idx > 0) {
            ok_left = !_comp(new_val, leaf->keys()[idx - 1]);
        } else if (leaf->prev != nullptr) {
            ok_left = !_comp(new_val, leaf->prev->keys()[leaf->prev->count - 1]);
        }
        if (idx + 1 < leaf->count) {
            ok_right = !_comp(leaf->keys()[idx + 1], new_val);
        } else if (leaf->next != nullptr) {
            ok_right = !_comp(leaf->next->keys()[0], new_val);
        }

        if (ok_left && ok_right) [[likely]] {
            leaf->keys()[idx] = std::move(new_val);
            return pos;
        }
        erase_from_leaf(leaf, idx);
        return insert(std::move(new_val));
    }

    iterator modify_at(size_type idx, T new_val) {
        return modify(iter_at(idx), std::move(new_val));
    }

    // --- Lookup, Bounds & Neighbor Queries ---
    [[nodiscard]] const_iterator lower_bound(const T& val) const noexcept {
        if (_root == nullptr) return end();
        const leaf_node* leaf = find_leaf_lower(val);
        const std::uint16_t pos = leaf_lower_pos(leaf, val);
        if (pos < leaf->count) return const_iterator(this, leaf, pos);
        return const_iterator(this, leaf->next, 0);
    }

    [[nodiscard]] const_iterator upper_bound(const T& val) const noexcept {
        if (_root == nullptr) return end();
        const leaf_node* leaf = find_leaf_upper(val);
        const std::uint16_t pos = leaf_upper_pos(leaf, val);
        if (pos < leaf->count) return const_iterator(this, leaf, pos);
        return const_iterator(this, leaf->next, 0);
    }

    [[nodiscard]] std::pair<const_iterator, const_iterator> equal_range(const T& val) const noexcept {
        return {lower_bound(val), upper_bound(val)};
    }

    [[nodiscard]] const_iterator find(const T& val) const noexcept {
        const_iterator it = lower_bound(val);
        if (it != end() && !_comp(val, *it)) return it;
        return end();
    }

    [[nodiscard]] bool contains(const T& val) const noexcept {
        return find(val) != end();
    }

    [[nodiscard]] const_iterator ge(const T& val) const noexcept {
        return lower_bound(val);
    }

    [[nodiscard]] const_iterator gt(const T& val) const noexcept {
        return upper_bound(val);
    }

    [[nodiscard]] const_iterator lt(const T& val) const noexcept {
        const_iterator it = lower_bound(val);
        if (it == begin()) return end();
        return --it;
    }

    [[nodiscard]] const_iterator le(const T& val) const noexcept {
        const_iterator it = upper_bound(val);
        if (it == begin()) return end();
        return --it;
    }

    [[nodiscard]] const_iterator nearest(const T& val) const noexcept
        requires requires(const T& a, const T& b) { a - b; }
    {
        if (_size == 0) return end();
        const_iterator it = lower_bound(val);
        if (it == begin()) return it;
        if (it == end()) return --it;
        const_iterator prev_it = it - 1;
        auto diff_right = _comp(val, *it) ? (*it - val) : (val - *it);
        auto diff_left  = _comp(val, *prev_it) ? (*prev_it - val) : (val - *prev_it);
        return diff_left <= diff_right ? prev_it : it;
    }

    // --- Counting Helpers ---
    [[nodiscard]] size_type order_of_key(const T& val) const noexcept {
        return static_cast<size_type>(lower_bound(val) - begin());
    }

    [[nodiscard]] size_type count_lt(const T& val) const noexcept {
        return order_of_key(val);
    }

    [[nodiscard]] size_type count_le(const T& val) const noexcept {
        return static_cast<size_type>(upper_bound(val) - begin());
    }

    [[nodiscard]] size_type count_gt(const T& val) const noexcept {
        return static_cast<size_type>(end() - upper_bound(val));
    }

    [[nodiscard]] size_type count_ge(const T& val) const noexcept {
        return static_cast<size_type>(end() - lower_bound(val));
    }

    [[nodiscard]] size_type count(const T& val) const noexcept {
        return static_cast<size_type>(upper_bound(val) - lower_bound(val));
    }

    [[nodiscard]] size_type count_range(const T& l, const T& r) const noexcept {
        if (_comp(r, l)) return 0;
        return static_cast<size_type>(upper_bound(r) - lower_bound(l));
    }

    // --- Export & Swap ---
    [[nodiscard]] dynamic_array<T> to_array() const {
        dynamic_array<T> res;
        res.reserve(_size);
        for (const leaf_node* cur = _head_leaf; cur != nullptr; cur = cur->next) {
            for (std::uint16_t i = 0; i < cur->count; ++i) {
                res.push_back(cur->keys()[i]);
            }
        }
        return res;
    }

    void swap(indexed_multiset& rhs) noexcept(std::is_nothrow_swappable_v<Compare>) {
        if (this == &rhs) return;
        std::swap(_root, rhs._root);
        std::swap(_head_leaf, rhs._head_leaf);
        std::swap(_tail_leaf, rhs._tail_leaf);
        std::swap(_size, rhs._size);
        std::swap(_comp, rhs._comp);
    }

    friend void swap(indexed_multiset& lhs, indexed_multiset& rhs) noexcept(noexcept(lhs.swap(rhs))) {
        lhs.swap(rhs);
    }

    [[nodiscard]] friend bool operator==(const indexed_multiset& lhs, const indexed_multiset& rhs) {
        return lhs._size == rhs._size && std::equal(lhs.begin(), lhs.end(), rhs.begin());
    }

    [[nodiscard]] friend auto operator<=>(const indexed_multiset& lhs, const indexed_multiset& rhs) {
        return std::lexicographical_compare_three_way(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }
};

} // namespace ds

namespace alg {

template <typename T, typename Compare>
void swap(ds::indexed_multiset<T, Compare>& lhs, ds::indexed_multiset<T, Compare>& rhs) noexcept(noexcept(lhs.swap(rhs))) {
    lhs.swap(rhs);
}

} // namespace alg
//<
namespace internal {

template <typename... Args>
struct formatter<ds::indexed_multiset<Args...>> {
    static void print(std::ostream& os, const ds::indexed_multiset<Args...>& s) {
        open_bracket(os, "{");
        bool first = true;
        for (const auto& x : s) {
            if (!first) os << ", ";
            first = false;
            print_item(os, x);
        }
        close_bracket(os, "}");
    }
};

} // namespace internal
//>

} // namespace cp

#undef CP_NOINLINE
#endif
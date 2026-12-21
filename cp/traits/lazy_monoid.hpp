#include "monoid.hpp"

#ifndef CP_TRAITS_LAZY_MONOID
#define CP_TRAITS_LAZY_MONOID
namespace cp {
namespace traits {

/**
 * @brief Concept kiểm tra kiểu `A` có thỏa mãn **Lazy Monoid** (Monoid kèm tác động lười) hay không.
 *
 * Dùng cho `lazy_segment_tree` và `lazy_implicit_treap`.
 * Cần thỏa `monoid<A>` và bổ sung:
 * - `A::lazy_type`: kiểu dữ liệu thẻ lười (`tag`).
 * - `A::mapping(f, x)`: áp tag `f` lên nút `x`.
 * - `A::composition(f, g)`: gộp tag mới `f` vào tag cũ `g` (tương đương `f(g(x))`).
 * - `A::id()`: tag đơn vị thỏa `mapping(id(), x) == x`.
 *
 * **Ví dụ:**
 * ```cpp
 * struct info { long long sum; int len; };
 * struct tag  { long long add; };
 * struct range_add_sum {
 *     using value_type = info;
 *     using lazy_type = tag;
 *     static info op(const info& a, const info& b) { return {a.sum + b.sum, a.len + b.len}; }
 *     static info e() { return {0, 0}; }
 *     static info mapping(const tag& f, const info& x) { return {x.sum + f.add * x.len, x.len}; }
 *     static tag  composition(const tag& f, const tag& g) { return {f.add + g.add}; }
 *     static tag  id() { return {0}; }
 * };
 * ```
 */
template <typename A>
concept lazy_monoid = monoid<A> && requires(const typename A::lazy_type& f,
                                            const typename A::lazy_type& g,
                                            const typename A::value_type& x) {
    typename A::lazy_type;
    { A::mapping(f, x) } -> std::convertible_to<typename A::value_type>;
    { A::composition(f, g) } -> std::convertible_to<typename A::lazy_type>;
    { A::id() } -> std::convertible_to<typename A::lazy_type>;
};

/**
 * @brief Wrapper biến bộ `(Info, fop, fe, Tag, fmap, fcomp, fid)` thành struct Lazy Monoid.
 */
template <typename Info, auto fop, auto fe, typename Tag, auto fmap, auto fcomp, auto fid>
struct direct_lazy_monoid {
    using value_type = Info;
    using lazy_type = Tag;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return fop(a, b);
    }

    static constexpr value_type e() {
        return fe();
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return fmap(f, x);
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return fcomp(f, g);
    }

    static constexpr lazy_type id() {
        return fid();
    }
};

} // namespace traits

namespace internal {

template <
    typename Spec,
    auto fop, auto fe,
    typename Tag,
    auto fmap, auto fcomp, auto fid
>
struct resolve_lazy_monoid_impl {
    static constexpr bool none_given =
        cp::traits::is_null_fn_v<decltype(fop)> &&
        cp::traits::is_null_fn_v<decltype(fe)> &&
        std::is_void_v<Tag> &&
        cp::traits::is_null_fn_v<decltype(fmap)> &&
        cp::traits::is_null_fn_v<decltype(fcomp)> &&
        cp::traits::is_null_fn_v<decltype(fid)>;

    static constexpr bool all_given =
        !cp::traits::is_null_fn_v<decltype(fop)> &&
        !cp::traits::is_null_fn_v<decltype(fe)> &&
        !std::is_void_v<Tag> &&
        !cp::traits::is_null_fn_v<decltype(fmap)> &&
        !cp::traits::is_null_fn_v<decltype(fcomp)> &&
        !cp::traits::is_null_fn_v<decltype(fid)>;

    static_assert(none_given || all_given,
                  "Must pass either a single lazy_monoid struct or all 7 args (info, op, e, tag, mapping, composition, id).");

    using type = std::conditional_t<
        all_given,
        cp::traits::direct_lazy_monoid<Spec, fop, fe, Tag, fmap, fcomp, fid>,
        Spec
    >;

    static_assert(cp::traits::lazy_monoid<type>,
                  "Template argument must be a valid lazy_monoid struct or (info, op, e, tag, mapping, composition, id).");
};

} // namespace internal

namespace traits {

/// @brief Chọn kiểu Lazy Monoid cuối cùng từ cả 2 cách truyền (struct hoặc 7 tham số rời).
template <
    typename Spec,
    auto fop = nullptr, auto fe = nullptr,
    typename Tag = void,
    auto fmap = nullptr, auto fcomp = nullptr, auto fid = nullptr
>
using resolve_lazy_monoid_t =
    typename cp::internal::resolve_lazy_monoid_impl<Spec, fop, fe, Tag, fmap, fcomp, fid>::type;

} // namespace traits
} // namespace cp
#endif

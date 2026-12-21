#include <vector>
#include <cassert>
#include "../../../traits/algebra.hpp"

#ifndef CP_DS_QUERY_LAZY_SEGMENT_TREE
#define CP_DS_QUERY_LAZY_SEGMENT_TREE
namespace cp {
namespace ds {

/**
 * @brief Cấu trúc dữ liệu Lazy Segment Tree (hỗ trợ cả Lazy Monoid struct lẫn truyền hàm rời).
 *
 * Cho phép cập nhật đoạn (Range Apply) và truy vấn đoạn (Range Query) với độ phức tạp O(log N).
 *
 * @tparam Spec Kiểu Lazy Monoid (vd: `cp::ds::lazy_monoid::range_add_sum<long long>`)
 *               HOẶC kiểu dữ liệu nút `Info`.
 * @tparam fop   (Tùy chọn) Hàm gộp 2 nút con `op(a, b)` (nhận `Info` hoặc `const Info&`).
 * @tparam fe    (Tùy chọn) Hàm trả về nút đơn vị `e()`.
 * @tparam Tag   (Tùy chọn) Kiểu dữ liệu thẻ lười (Lazy Tag).
 * @tparam fmap  (Tùy chọn) Hàm áp tag `f` lên nút `x`: `mapping(f, x)`.
 * @tparam fcomp (Tùy chọn) Hàm gộp tag mới `f` vào tag cũ `g`: `composition(f, g)` = `f(g(x))`.
 * @tparam fid   (Tùy chọn) Hàm trả về tag đơn vị `id()`.
 *
 * @note **Thứ tự gộp tag:** `composition(f, g)` tương đương toán học với `f(g(x))`,
 *       trong đó `f` là tag mới đến sau, `g` là tag cũ đang tồn tại trên nút.
 *
 * @par Cách 1: Dùng preset Lazy Monoid
 * @code
 * using LM = cp::ds::lazy_monoid::range_add_sum<long long>;
 * std::vector<LM::value_type> a(n, {0, 1});
 * cp::ds::lazy_segment_tree<LM> seg(a);
 * seg.range_apply(1, 4, 5);
 * long long total = seg.range_query(1, 4).sum;
 * @endcode
 *
 * @par Cách 2: Tự định nghĩa struct + hàm (truyền `const&` để tránh copy)
 * @code
 * struct Info { long long sum; int len; };
 * struct Tag  { long long add; };
 * Info op(const Info& a, const Info& b) { return {a.sum + b.sum, a.len + b.len}; }
 * Info e() { return {0, 0}; }
 * Info mapping(const Tag& f, const Info& x) { return {x.sum + f.add * x.len, x.len}; }
 * Tag  composition(const Tag& f, const Tag& g) { return {f.add + g.add}; }
 * Tag  id() { return {0}; }
 * cp::ds::lazy_segment_tree<Info, op, e, Tag, mapping, composition, id> seg(a);
 * @endcode
 */
template <
    class Spec,
    auto fop = nullptr,
    auto fe = nullptr,
    class Tag = void,
    auto fmap = nullptr,
    auto fcomp = nullptr,
    auto fid = nullptr
>
class lazy_segment_tree {
public:
    using lazy_monoid_type = cp::traits::resolve_lazy_monoid_t<Spec, fop, fe, Tag, fmap, fcomp, fid>;
    using value_type = typename lazy_monoid_type::value_type;
    using lazy_type = typename lazy_monoid_type::lazy_type;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return lazy_monoid_type::op(a, b);
    }

    static constexpr value_type e() {
        return lazy_monoid_type::e();
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return lazy_monoid_type::mapping(f, x);
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return lazy_monoid_type::composition(f, g);
    }

    static constexpr lazy_type id() {
        return lazy_monoid_type::id();
    }

    /// @brief Khởi tạo cây rỗng
    lazy_segment_tree() : n(0), size(0), height(0) {}

    /// @brief Khởi tạo cây với n phần tử, giá trị mặc định là val (nếu không truyền sẽ dùng e())
    explicit lazy_segment_tree(int n, const value_type& val = e()) {
        init(n, val);
    }

    /// @brief Khởi tạo cây từ một mảng có sẵn (vector)
    explicit lazy_segment_tree(const std::vector<value_type>& data) {
        init(data);
    }

    /// @brief Cấp phát lại cây với n phần tử, giá trị mặc định là val
    void init(int n, const value_type& val = e()) {
        this->n = n;
        for (size = 1, height = 0; size < this->n; size <<= 1, ++height);
        lazy.assign(2 * size, id());
        tree.assign(2 * size, e());
        for (int i = 0; i < this->n; ++i) tree[size + i] = val;
        for (int i = size - 1; i > 0; --i) pull(i);
    }

    /// @brief Xây dựng lại cây từ một mảng có sẵn
    void init(const std::vector<value_type>& data) {
        n = static_cast<int>(data.size());
        for (size = 1, height = 0; size < n; size <<= 1, ++height);
        lazy.assign(2 * size, id());
        tree.assign(2 * size, e());
        for (int i = 0; i < n; ++i) tree[size + i] = data[i];
        for (int i = size - 1; i > 0; --i) pull(i);
    }

    /// @brief Gán giá trị val cho phần tử tại vị trí p
    void modify(int p, const value_type& val) {
        assert(0 <= p && p < n);
        p += size;
        for (int i = height; i >= 1; --i) push(p >> i);
        tree[p] = val;
        for (int i = 1; i <= height; ++i) pull(p >> i);
    }

    /// @brief Áp dụng tag t lên đoạn[l, r)
    void range_apply(int l, int r, const lazy_type& t) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return;
        l += size;
        r += size;
        for (int i = height; i >= 1; --i) {
            if (((l >> i) << i) != l) push(l >> i);
            if (((r >> i) << i) != r) push((r - 1) >> i);
        }
        for (int a = l, b = r; a < b; a >>= 1, b >>= 1) {
            if (a & 1) apply(a++, t);
            if (b & 1) apply(--b, t);
        }
        for (int i = 1; i <= height; ++i) {
            if (((l >> i) << i) != l) pull(l >> i);
            if (((r >> i) << i) != r) pull((r - 1) >> i);
        }
    }

    /// @brief Lấy giá trị tại vị trí p
    value_type point_query(int p) {
        assert(0 <= p && p < n);
        p += size;
        for (int i = height; i >= 1; --i) push(p >> i);
        return tree[p];
    }

    /// @brief Tính toán (gộp) kết quả trên đoạn[l, r)
    value_type range_query(int l, int r) {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return e();
        value_type sml = e();
        value_type smr = e();
        l += size;
        r += size;
        for (int i = height; i >= 1; --i) {
            if (((l >> i) << i) != l) push(l >> i);
            if (((r >> i) << i) != r) push((r - 1) >> i);
        }
        while (l < r) {
            if (l & 1) sml = op(sml, tree[l++]);
            if (r & 1) smr = op(tree[--r], smr);
            l >>= 1; r >>= 1;
        }
        return op(sml, smr);
    }

    /// @brief Lấy tổng toàn mảng
    value_type all_query() const {
        return tree[1];
    }

    /// @brief Tìm kiếm nhị phân trên Segment Tree (Trái sang Phải).
    /// Tìm r lớn nhất thỏa mãn hàm pred(op(a[l..r-1])) trả về true.
    template <typename Pred>
    int max_right(int l, Pred&& pred) {
        assert(0 <= l && l <= n);
        assert(pred(e()));
        if (l == n) return n;
        l += size;
        for (int i = height; i >= 1; --i) push(l >> i);
        value_type sm = e();
        do {
            while (l % 2 == 0) l >>= 1;
            if (!pred(op(sm, tree[l]))) {
                while (l < size) {
                    push(l);
                    l = (2 * l);
                    if (pred(op(sm, tree[l]))) {
                        sm = op(sm, tree[l]);
                        ++l;
                    }
                }
                return l - size;
            }
            sm = op(sm, tree[l]);
            ++l;
        } while ((l & -l) != l);
        return n;
    }

    /// @brief Tìm kiếm nhị phân trên Segment Tree (Phải sang Trái).
    /// Tìm l nhỏ nhất thỏa mãn hàm pred(op(a[l..r-1])) trả về true.
    template <typename Pred>
    int min_left(int r, Pred&& pred) {
        assert(0 <= r && r <= n);
        assert(pred(e()));
        if (r == 0) return 0;
        r += size;
        for (int i = height; i >= 1; --i) push((r - 1) >> i);
        value_type sm = e();
        do {
            --r;
            while (r > 1 && (r % 2)) r >>= 1;
            if (!pred(op(tree[r], sm))) {
                while (r < size) {
                    push(r);
                    r = (2 * r) + 1;
                    if (pred(op(tree[r], sm))) {
                        sm = op(tree[r], sm);
                        --r;
                    }
                }
                return r + 1 - size;
            }
            sm = op(tree[r], sm);
        } while ((r & -r) != r);
        return 0;
    }

private:
    int n, size, height;
    std::vector<lazy_type>  lazy;
    std::vector<value_type> tree;

    void pull(int i) {
        tree[i] = op(tree[i << 1], tree[(i << 1) | 1]);
    }

    void apply(int i, const lazy_type& t) {
        tree[i] = mapping(t, tree[i]);
        if (i < size) lazy[i] = composition(t, lazy[i]);
    }

    void push(int i) {
       apply(i << 1, lazy[i]);
       apply((i << 1) | 1, lazy[i]);
       lazy[i] = id();
    }
};

} // namespace ds
} // namespace cp
#endif
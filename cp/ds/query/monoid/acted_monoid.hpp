#include <limits>

#ifndef CP_DS_QUERY_MONOID_ACTED_MONOID
#define CP_DS_QUERY_MONOID_ACTED_MONOID
namespace cp {
namespace ds {
/**
 * @brief Tập các Acted Monoid (Monoid kèm tác động lười) dựng sẵn.
 *
 * Dùng cho các cấu trúc dữ liệu CÓ lazy như `lazy_segment_tree` và `lazy_implicit_treap`.
 *
 * **Lưu ý:** Thứ tự gộp tag là `composition(f, g)` tương đương `f(g(x))`,
 * trong đó `f` là tag MỚI áp sau, `g` là tag CŨ đang nằm sẵn trên nút.
 */
namespace monoid {

/**
 * @brief Node lưu tổng đoạn kèm độ dài đoạn (dùng cho range_add/set/affine - range_sum).
 *
 * - Default constructor `sum_len_node()` -> `{0, 0}` (dùng cho phần tử đơn vị `e()`).
 * - Chuyển đổi từ 1 giá trị `sum_len_node(s)` -> `{s, 1}` (mặc định là 1 lá độ dài 1,
 *   tránh bẫy quên truyền `len` khiến `range_apply` nhân với `0`).
 */
template <typename Tp>
struct sum_len_node {
    Tp sum;
    int len;

    constexpr sum_len_node() : sum(Tp(0)), len(0) {}
    constexpr sum_len_node(Tp s, int l = 1) : sum(s), len(l) {}
};

/**
 * @brief Tag gán giá trị (phân biệt rõ "chưa có tag" và "gán bằng 0").
 */
template <typename Tp>
struct assign_tag {
    Tp val;
    bool has;

    constexpr assign_tag() : val(Tp(0)), has(false) {}
    constexpr assign_tag(Tp v, bool h = true) : val(v), has(h) {}
};

/**
 * @brief Tag biến đổi tuyến tính `x -> mul * x + add`.
 */
template <typename Tp>
struct affine_tag {
    Tp mul;
    Tp add;

    constexpr affine_tag(Tp m = Tp(1), Tp a = Tp(0)) : mul(m), add(a) {}
};

/**
 * @brief Acted Monoid: Cộng đoạn - Truy vấn tổng đoạn (Range Add - Range Sum).
 *
 * **Ví dụ:**
 * ```cpp
 * using lm = cp::ds::monoid::range_add_sum<long long>;
 * std::vector<lm::value_type> a(n, {0, 1}); // mỗi lá ban đầu có sum = 0, len = 1
 * cp::ds::lazy_segment_tree<lm> seg(a);
 * seg.range_apply(l, r, 5);
 * long long ans = seg.range_query(l, r).sum;
 * ```
 */
template <typename Tp>
struct range_add_sum {
    using value_type = sum_len_node<Tp>;
    using lazy_type = Tp;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return {a.sum + b.sum, a.len + b.len};
    }

    static constexpr value_type e() {
        return {Tp(0), 0};
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return {x.sum + f * static_cast<Tp>(x.len), x.len};
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return f + g;
    }

    static constexpr lazy_type id() {
        return Tp(0);
    }
};

/**
 * @brief Acted Monoid: Cộng đoạn - Truy vấn nhỏ nhất đoạn (Range Add - Range Min).
 *
 * **Lưu ý:** Giữ nguyên `e()` (`+inf`) khi áp tag để tránh tràn số ở nút rỗng.
 */
template <typename Tp>
struct range_add_min {
    using value_type = Tp;
    using lazy_type = Tp;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a < b ? a : b;
    }

    static constexpr value_type e() {
        return std::numeric_limits<Tp>::max();
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return x == e() ? x : x + f;
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return f + g;
    }

    static constexpr lazy_type id() {
        return Tp(0);
    }
};

/**
 * @brief Acted Monoid: Cộng đoạn - Truy vấn lớn nhất đoạn (Range Add - Range Max).
 *
 * **Lưu ý:** Giữ nguyên `e()` (`-inf`) khi áp tag để tránh tràn số ở nút rỗng.
 */
template <typename Tp>
struct range_add_max {
    using value_type = Tp;
    using lazy_type = Tp;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a < b ? b : a;
    }

    static constexpr value_type e() {
        return std::numeric_limits<Tp>::lowest();
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return x == e() ? x : x + f;
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return f + g;
    }

    static constexpr lazy_type id() {
        return Tp(0);
    }
};

/**
 * @brief Acted Monoid: Gán đoạn - Truy vấn tổng đoạn (Range Set - Range Sum).
 *
 * **Ví dụ:**
 * ```cpp
 * using lm = cp::ds::monoid::range_set_sum<long long>;
 * std::vector<lm::value_type> a(n, {0, 1});
 * cp::ds::lazy_segment_tree<lm> seg(a);
 * seg.range_apply(l, r, {7}); // gán đoạn [l, r) thành 7
 * long long ans = seg.range_query(l, r).sum;
 * ```
 */
template <typename Tp>
struct range_set_sum {
    using value_type = sum_len_node<Tp>;
    using lazy_type = assign_tag<Tp>;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return {a.sum + b.sum, a.len + b.len};
    }

    static constexpr value_type e() {
        return {Tp(0), 0};
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return f.has ? value_type{f.val * static_cast<Tp>(x.len), x.len} : x;
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return f.has ? f : g;
    }

    static constexpr lazy_type id() {
        return {Tp(0), false};
    }
};

/**
 * @brief Acted Monoid: Gán đoạn - Truy vấn nhỏ nhất đoạn (Range Set - Range Min).
 */
template <typename Tp>
struct range_set_min {
    using value_type = Tp;
    using lazy_type = assign_tag<Tp>;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a < b ? a : b;
    }

    static constexpr value_type e() {
        return std::numeric_limits<Tp>::max();
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return f.has ? f.val : x;
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return f.has ? f : g;
    }

    static constexpr lazy_type id() {
        return {Tp(0), false};
    }
};

/**
 * @brief Acted Monoid: Gán đoạn - Truy vấn lớn nhất đoạn (Range Set - Range Max).
 */
template <typename Tp>
struct range_set_max {
    using value_type = Tp;
    using lazy_type = assign_tag<Tp>;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a < b ? b : a;
    }

    static constexpr value_type e() {
        return std::numeric_limits<Tp>::lowest();
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return f.has ? f.val : x;
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return f.has ? f : g;
    }

    static constexpr lazy_type id() {
        return {Tp(0), false};
    }
};

/**
 * @brief Acted Monoid: Biến đổi tuyến tính `a[i] = mul * a[i] + add` - Truy vấn tổng đoạn.
 *
 * Thứ tự gộp tag: `f(g(x)) = (f.mul * g.mul) * x + (f.mul * g.add + f.add)`.
 */
template <typename Tp>
struct range_affine_sum {
    using value_type = sum_len_node<Tp>;
    using lazy_type = affine_tag<Tp>;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return {a.sum + b.sum, a.len + b.len};
    }

    static constexpr value_type e() {
        return {Tp(0), 0};
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return {f.mul * x.sum + f.add * static_cast<Tp>(x.len), x.len};
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return {f.mul * g.mul, f.mul * g.add + f.add};
    }

    static constexpr lazy_type id() {
        return {Tp(1), Tp(0)};
    }
};

/**
 * @brief Acted Monoid: Lật bit (0 <-> 1) trên đoạn - Đếm số bit 1 (tổng đoạn).
 */
template <typename Tp = int>
struct range_flip_sum {
    using value_type = sum_len_node<Tp>;
    using lazy_type = bool;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return {a.sum + b.sum, a.len + b.len};
    }

    static constexpr value_type e() {
        return {Tp(0), 0};
    }

    static constexpr value_type mapping(const lazy_type& f, const value_type& x) {
        return f ? value_type{static_cast<Tp>(x.len) - x.sum, x.len} : x;
    }

    static constexpr lazy_type composition(const lazy_type& f, const lazy_type& g) {
        return f ^ g;
    }

    static constexpr lazy_type id() {
        return false;
    }
};

} // namespace monoid
} // namespace ds
} // namespace cp
#endif

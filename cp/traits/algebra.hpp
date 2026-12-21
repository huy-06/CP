#include <concepts>
#include <cstddef>
#include <type_traits>

#ifndef CP_TRAITS_ALGEBRA
#define CP_TRAITS_ALGEBRA
namespace cp {
namespace traits {

/**
 * @brief Kiểm tra kiểu T có phải là sentinel mặc định `std::nullptr_t` hay không.
 *
 * Dùng để phân biệt giữa:
 * - Chế độ truyền struct Monoid / LazyMonoid (các tham số hàm để mặc định `nullptr`).
 * - Chế độ truyền trực tiếp `(Info, op, e, ...)` (các tham số hàm khác `nullptr`).
 */
template <typename T>
inline constexpr bool is_null_fn_v =
    std::is_same_v<std::remove_cvref_t<T>, std::nullptr_t>;

/**
 * @brief Concept kiểm tra một kiểu M có thỏa mãn cấu trúc Monoid hay không.
 *
 * Một Monoid hợp lệ cần có:
 * - `M::value_type`: kiểu dữ liệu phần tử.
 * - `M::op(a, b)`: phép toán kết hợp, nhận được `(const value_type&, const value_type&)`
 *                  (do đó hàm nhận theo value hoặc `const value_type&` đều hợp lệ).
 * - `M::e()`: trả về phần tử đơn vị thỏa `op(a, e()) == op(e(), a) == a`.
 *
 * @note C++ không thể tự chứng minh tính kết hợp `op(a, op(b, c)) == op(op(a, b), c)`.
 *       Người dùng cần đảm bảo tính chất này khi tự định nghĩa `op`.
 */
template <typename M>
concept monoid = requires(const typename M::value_type& a,
                          const typename M::value_type& b) {
    typename M::value_type;
    { M::op(a, b) } -> std::convertible_to<typename M::value_type>;
    { M::e() } -> std::convertible_to<typename M::value_type>;
};

/**
 * @brief Concept kiểm tra một kiểu G có thỏa mãn cấu trúc Group (Nhóm) hay không.
 *
 * Ngoài yêu cầu của `monoid`, cần thêm phần tử nghịch đảo:
 * - `G::inv(a)`: trả về phần tử nghịch đảo thỏa `op(a, inv(a)) == e()`.
 *
 * Dùng cho các thao tác cần trừ ngược như `range_query(l, r)` và `modify(p, val)`
 * trong Fenwick Tree (`op(prefix(r), inv(prefix(l)))`).
 */
template <typename G>
concept group = monoid<G> && requires(const typename G::value_type& a) {
    { G::inv(a) } -> std::convertible_to<typename G::value_type>;
};

/**
 * @brief Concept kiểm tra một kiểu A có thỏa mãn Lazy Monoid (Monoid kèm tác động lười) hay không.
 *
 * Dùng cho `lazy_segment_tree` và `lazy_implicit_treap`.
 * Cần thỏa `monoid<A>` và bổ sung:
 * - `A::lazy_type`: kiểu dữ liệu thẻ lười (Tag).
 * - `A::mapping(f, x)`: áp tag `f` lên nút `x`.
 * - `A::composition(f, g)`: gộp tag mới `f` vào tag cũ `g` (tương đương `f(g(x))`).
 * - `A::id()`: trả về tag đơn vị thỏa `mapping(id(), x) == x`.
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
 * @brief Biến trait xác định phép toán có tính giao hoán hay không.
 *
 * - Nếu M có khai báo `M::is_commutative`, lấy giá trị đó.
 * - Nếu M không khai báo (vd: hàm tự viết truyền trực tiếp), mặc định là `true`
 *   để không bắt người dùng viết thêm boilerplate.
 */
template <typename M>
inline constexpr bool is_commutative_v = [] {
    if constexpr (requires { { M::is_commutative } -> std::convertible_to<bool>; }) {
        return static_cast<bool>(M::is_commutative);
    } else {
        return true;
    }
}();

/**
 * @brief Biến trait xác định phép toán có tính lũy đẳng (`op(a, a) == a`) hay không.
 *
 * - Nếu M có khai báo `M::is_idempotent`, lấy giá trị đó.
 * - Nếu M không khai báo, mặc định là `true` để không bắt người dùng viết thêm boilerplate.
 *
 * @note Ví dụ lũy đẳng: `min`, `max`, `gcd`, `and`, `or`.
 *       Không lũy đẳng: `add`, `bit_xor`, `mul`.
 */
template <typename M>
inline constexpr bool is_idempotent_v = [] {
    if constexpr (requires { { M::is_idempotent } -> std::convertible_to<bool>; }) {
        return static_cast<bool>(M::is_idempotent);
    } else {
        return true;
    }
}();

/// @brief Concept Monoid giao hoán (yêu cầu cho Fenwick Tree).
template <typename M>
concept commutative_monoid = monoid<M> && is_commutative_v<M>;

/// @brief Concept Group giao hoán (yêu cầu cho Fenwick Tree đầy đủ range_query / modify).
template <typename G>
concept commutative_group = group<G> && is_commutative_v<G>;

/// @brief Concept Monoid lũy đẳng (yêu cầu cho RMQ / Sparse Table).
template <typename M>
concept idempotent_monoid = monoid<M> && is_idempotent_v<M>;

/// @brief Concept kiểm tra kiểu T hỗ trợ so sánh thứ tự `<` và `<=`.
template <typename T>
concept ordered = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
    { a <= b } -> std::convertible_to<bool>;
};

/**
 * @brief Wrapper biến bộ `(Info, fop, fe[, finv])` truyền trực tiếp thành một struct Monoid/Group.
 *
 * Cho phép giữ nguyên cách viết truyền rời hàm tự định nghĩa (`op` có thể nhận `Info`
 * hoặc `const Info&`, hoặc là lambda không capture trong C++20).
 * Nếu `finv` là `nullptr`, hàm `inv()` sẽ bị vô hiệu hóa nên `group<...>` trả về `false`.
 */
template <typename Info, auto fop, auto fe, auto finv = nullptr>
struct direct_monoid {
    using value_type = Info;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return fop(a, b);
    }

    static constexpr value_type e() {
        return fe();
    }

    static constexpr value_type inv(const value_type& a)
        requires (!is_null_fn_v<decltype(finv)>)
    {
        return finv(a);
    }
};

/**
 * @brief Wrapper biến bộ `(Info, fop, fe, Tag, fmap, fcomp, fid)` thành một struct Lazy Monoid.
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

template <typename Spec, auto fop, auto fe, auto finv = nullptr>
struct resolve_monoid_impl {
    static constexpr bool has_op = !cp::traits::is_null_fn_v<decltype(fop)>;
    static constexpr bool has_e = !cp::traits::is_null_fn_v<decltype(fe)>;
    static constexpr bool has_inv = !cp::traits::is_null_fn_v<decltype(finv)>;

    static_assert(has_op == has_e, "Must provide both op and e, or neither (when passing a Monoid struct).");
    static_assert(!has_inv || has_op, "Cannot provide inv without op and e.");

    using type = std::conditional_t<
        has_op,
        cp::traits::direct_monoid<Spec, fop, fe, finv>,
        Spec
    >;

    static_assert(cp::traits::monoid<type>, "Template argument must be a valid Monoid struct or (Info, op, e[, inv]).");
};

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
                  "Must pass either a single LazyMonoid struct or all 7 args (Info, op, e, Tag, mapping, composition, id).");

    using type = std::conditional_t<
        all_given,
        cp::traits::direct_lazy_monoid<Spec, fop, fe, Tag, fmap, fcomp, fid>,
        Spec
    >;

    static_assert(cp::traits::lazy_monoid<type>,
                  "Template argument must be a valid LazyMonoid struct or (Info, op, e, Tag, mapping, composition, id).");
};

} // namespace internal

namespace traits {

/// @brief Chọn kiểu Monoid/Group cuối cùng từ cả 2 cách truyền (struct hoặc hàm rời).
template <typename Spec, auto fop = nullptr, auto fe = nullptr, auto finv = nullptr>
using resolve_monoid_t = typename cp::internal::resolve_monoid_impl<Spec, fop, fe, finv>::type;

/// @brief Chọn kiểu Lazy Monoid cuối cùng từ cả 2 cách truyền (struct hoặc hàm rời).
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

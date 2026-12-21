#include "monoid.hpp"

#ifndef CP_TRAITS_GROUP
#define CP_TRAITS_GROUP
namespace cp {
namespace traits {

/**
 * @brief Concept kiểm tra một kiểu `G` có thỏa mãn cấu trúc **Group (Nhóm)** hay không.
 *
 * Ngoài yêu cầu của `monoid`, cần thêm phần tử nghịch đảo:
 * - `G::inv(a)`: trả về phần tử nghịch đảo thỏa `op(a, inv(a)) == e()`.
 *
 * Dùng cho các thao tác cần trừ ngược trên Fenwick Tree như `range_query`, `point_query`, `modify`.
 */
template <typename G>
concept group = monoid<G> && requires(const typename G::value_type& a) {
    { G::inv(a) } -> std::convertible_to<typename G::value_type>;
};

/**
 * @brief Xác định phép toán có tính giao hoán (`op(a, b) == op(b, a)`) hay không.
 *
 * - Nếu `M` khai báo `M::is_commutative`, lấy giá trị đó.
 * - Nếu không khai báo (vd: hàm tự viết truyền rời), mặc định là `true`.
 */
template <typename M>
inline constexpr bool is_commutative_v = [] {
    if constexpr (requires { { M::is_commutative } -> std::convertible_to<bool>; }) {
        return static_cast<bool>(M::is_commutative);
    } else {
        return true;
    }
}();

/// @brief Concept Monoid giao hoán (yêu cầu tối thiểu cho Fenwick Tree).
template <typename M>
concept commutative_monoid = monoid<M> && is_commutative_v<M>;

/// @brief Concept Group giao hoán (đầy đủ thao tác trên Fenwick Tree).
template <typename G>
concept commutative_group = group<G> && is_commutative_v<G>;

/// @brief Concept kiểm tra kiểu `T` hỗ trợ so sánh thứ tự `<` và `<=`.
template <typename T>
concept ordered = requires(const T& a, const T& b) {
    { a < b } -> std::convertible_to<bool>;
    { a <= b } -> std::convertible_to<bool>;
};

/**
 * @brief Group phép cộng mặc định: `op(a, b) = a + b`, `inv(a) = -a`, `e() = 0`.
 *
 * Được dùng làm mặc định khi viết tắt `fenwick_tree<long long>` (không cần include
 * `cp/ds/query/monoid/monoid.hpp`), và được tái sử dụng trực tiếp bởi `cp::ds::monoid::add`.
 */
template <typename Tp>
struct add_group {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = false;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a + b;
    }

    static constexpr value_type inv(const value_type& a) {
        return -a;
    }

    static constexpr value_type e() {
        return value_type(0);
    }
};

/**
 * @brief Wrapper biến bộ `(Info, fop, fe[, finv])` truyền rời thành struct Monoid/Group.
 *
 * Nếu `finv` là `nullptr`, hàm `inv()` sẽ bị vô hiệu hóa nên `group<...>` trả về `false`.
 */
template <typename Info, auto fop, auto fe, auto finv = nullptr>
struct direct_group {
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

} // namespace traits

namespace internal {

template <typename Spec, auto fop, auto fe, auto finv,
          bool only_spec =
              cp::traits::is_null_fn_v<decltype(fop)> &&
              cp::traits::is_null_fn_v<decltype(fe)> &&
              cp::traits::is_null_fn_v<decltype(finv)>>
struct resolve_group_impl;

// Chỉ truyền 1 tham số: nếu là monoid thì dùng luôn, không thì mặc định là add_group<Spec>.
template <typename Spec, auto fop, auto fe, auto finv>
struct resolve_group_impl<Spec, fop, fe, finv, true> {
    using type = std::conditional_t<
        cp::traits::monoid<Spec>,
        Spec,
        cp::traits::add_group<Spec>
    >;
};

// Truyền hàm rời (info, op, e[, inv]).
template <typename Spec, auto fop, auto fe, auto finv>
struct resolve_group_impl<Spec, fop, fe, finv, false> {
    static constexpr bool has_op = !cp::traits::is_null_fn_v<decltype(fop)>;
    static constexpr bool has_e = !cp::traits::is_null_fn_v<decltype(fe)>;
    static constexpr bool has_inv = !cp::traits::is_null_fn_v<decltype(finv)>;

    static_assert(has_op == has_e,
                  "Must provide both op and e, or neither (when passing a monoid/group struct).");
    static_assert(!has_inv || has_op,
                  "Cannot provide inv without op and e.");

    using type = cp::traits::direct_group<Spec, fop, fe, finv>;

    static_assert(cp::traits::monoid<type>,
                  "Template argument must be a valid monoid/group struct or (info, op, e[, inv]).");
};

} // namespace internal

namespace traits {

/**
 * @brief Chọn kiểu Monoid/Group cuối cùng cho Fenwick Tree (1D/2D/3D).
 *
 * Hỗ trợ 3 kiểu truyền:
 * - Kiểu phần tử `Tp` -> tự dùng `add_group<Tp>` (vd: `fenwick_tree<long long>`).
 * - Struct monoid/group (vd: `fenwick_tree<cp::ds::monoid::bit_xor<int>>`).
 * - Hàm rời `(info, op, e[, inv])` (vd: `fenwick_tree<info, op, e, inv>`).
 */
template <typename Spec, auto fop = nullptr, auto fe = nullptr, auto finv = nullptr>
using resolve_group_t =
    typename cp::internal::resolve_group_impl<Spec, fop, fe, finv>::type;

} // namespace traits
} // namespace cp
#endif

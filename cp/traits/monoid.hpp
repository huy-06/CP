#include <concepts>
#include <cstddef>
#include <type_traits>

#ifndef CP_TRAITS_MONOID
#define CP_TRAITS_MONOID
namespace cp {
namespace traits {

/**
 * @brief Kiểm tra kiểu `T` có phải sentinel mặc định `std::nullptr_t` hay không.
 *
 * Dùng để phân biệt giữa:
 * - Truyền trực tiếp struct `monoid` / `group` / `lazy_monoid` (các hàm để mặc định `nullptr`).
 * - Truyền rời `(info, op, e, ...)` (các hàm khác `nullptr`).
 */
template <typename T>
inline constexpr bool is_null_fn_v =
    std::is_same_v<std::remove_cvref_t<T>, std::nullptr_t>;

/**
 * @brief Concept kiểm tra một kiểu `M` có thỏa mãn cấu trúc **Monoid** hay không.
 *
 * Yêu cầu:
 * - `M::value_type`: kiểu dữ liệu phần tử.
 * - `M::op(a, b)`: phép toán kết hợp, gọi được với `(const value_type&, const value_type&)`
 *   (nhận theo value hay `const&` đều hợp lệ).
 * - `M::e()`: phần tử đơn vị thỏa `op(a, e()) == op(e(), a) == a`.
 *
 * **Lưu ý:** C++ không thể tự chứng minh tính kết hợp `op(a, op(b, c)) == op(op(a, b), c)`.
 *
 * **Ví dụ:**
 * ```cpp
 * struct info { long long sum; };
 * struct sum_monoid {
 *     using value_type = info;
 *     static info op(const info& a, const info& b) { return {a.sum + b.sum}; }
 *     static info e() { return {0}; }
 * };
 * ```
 */
template <typename M>
concept monoid = requires(const typename M::value_type& a,
                          const typename M::value_type& b) {
    typename M::value_type;
    { M::op(a, b) } -> std::convertible_to<typename M::value_type>;
    { M::e() } -> std::convertible_to<typename M::value_type>;
};

/**
 * @brief Xác định phép toán có tính lũy đẳng (`op(a, a) == a`) hay không.
 *
 * - Nếu `M` khai báo `M::is_idempotent`, lấy giá trị đó.
 * - Nếu không khai báo (vd: hàm tự viết truyền rời), mặc định là `true`.
 *
 * Ví dụ lũy đẳng: `min`, `max`, `gcd`, `bit_and`, `bit_or`.
 * Không lũy đẳng: `add`, `bit_xor`, `mul`.
 */
template <typename M>
inline constexpr bool is_idempotent_v = [] {
    if constexpr (requires { { M::is_idempotent } -> std::convertible_to<bool>; }) {
        return static_cast<bool>(M::is_idempotent);
    } else {
        return true;
    }
}();

/// @brief Concept Monoid lũy đẳng (dùng cho RMQ / Sparse Table).
template <typename M>
concept idempotent_monoid = monoid<M> && is_idempotent_v<M>;

/**
 * @brief Wrapper biến bộ `(Info, fop, fe)` truyền rời thành struct Monoid.
 *
 * `fop` có thể là hàm nhận `(Info, Info)`, `(const Info&, const Info&)`,
 * hoặc lambda không capture (C++20).
 */
template <typename Info, auto fop, auto fe>
struct direct_monoid {
    using value_type = Info;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return fop(a, b);
    }

    static constexpr value_type e() {
        return fe();
    }
};

} // namespace traits

namespace internal {

template <typename Info, auto fop, auto fe>
struct resolve_monoid_impl {
    static constexpr bool has_op = !cp::traits::is_null_fn_v<decltype(fop)>;
    static constexpr bool has_e = !cp::traits::is_null_fn_v<decltype(fe)>;

    static_assert(has_op == has_e,
                  "Must provide both op and e, or neither (when passing a monoid struct).");

    using type = std::conditional_t<
        has_op,
        cp::traits::direct_monoid<Info, fop, fe>,
        Info
    >;

    static_assert(cp::traits::monoid<type>,
                  "Template argument must be a valid monoid struct or (info, op, e).");
};

} // namespace internal

namespace traits {

/// @brief Chọn kiểu Monoid cuối cùng từ cả 2 cách truyền (struct hoặc hàm rời).
template <typename Info, auto fop = nullptr, auto fe = nullptr>
using resolve_monoid_t = typename cp::internal::resolve_monoid_impl<Info, fop, fe>::type;

} // namespace traits
} // namespace cp
#endif

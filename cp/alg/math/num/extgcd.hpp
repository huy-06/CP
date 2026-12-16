#include <algorithm>
#include <array>
#include <type_traits>

#ifndef CP_ALG_MATH_NUM_EXTGCD
#define CP_ALG_MATH_NUM_EXTGCD
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Tìm ước chung lớn nhất và một cặp hệ số Bézout thỏa mãn a*x + b*y = gcd(|a|, |b|).
 *
 * @tparam Tp Kiểu số nguyên có dấu (ví dụ: int, long long, i64).
 *            Không nên dùng kiểu unsigned vì x hoặc y có thể âm.
 * @param a Số nguyên thứ nhất (có thể âm hoặc bằng 0).
 * @param b Số nguyên thứ hai (có thể âm hoặc bằng 0).
 * @return std::array<Tp, 3> Bộ ba {g, x, y} với g = gcd(|a|, |b|) >= 0 và a * x + b * y == g.
 *         Nếu a == 0 và b == 0, trả về {0, 0, 0}.
 *
 * @note Độ phức tạp thời gian: O(log(min(|a|, |b|))), bộ nhớ: O(1).
 * @note Phép tính trung gian tự động dùng kiểu mở rộng (long long / __int128_t) để tránh tràn số.
 *
 * @code{.cpp}
 * auto [g, x, y] = cp::alg::math::extgcd(12LL, 18LL);
 * // g = 6, x = -1, y = 1 (12 * (-1) + 18 * 1 = 6)
 * @endcode
 */
template <typename Tp>
constexpr std::array<Tp, 3> extgcd(Tp a, Tp b) {
    using int_t = std::conditional_t<sizeof(Tp) <= 4, long long, __int128_t>;

    if (a == 0 && b == 0) {
        return { Tp(0), Tp(0), Tp(0) };
    }

    int_t r0 = a, r1 = b;
    int_t x0 = 1, x1 = 0;
    int_t y0 = 0, y1 = 1;

    while (r1 != 0) {
        int_t q = r0 / r1;
        r0 -= q * r1; std::swap(r0, r1);
        x0 -= q * x1; std::swap(x0, x1);
        y0 -= q * y1; std::swap(y0, y1);
    }

    if (r0 < 0) {
        r0 = -r0;
        x0 = -x0;
        y0 = -y0;
    }

    return { static_cast<Tp>(r0), static_cast<Tp>(x0), static_cast<Tp>(y0) };
}

/**
 * @brief Overload của extgcd trả về gcd(|a|, |b|) và gán nghiệm vào hai biến tham chiếu x, y.
 *
 * @tparam Tp Kiểu số nguyên có dấu (ví dụ: int, long long, i64).
 * @param a Số nguyên thứ nhất (có thể âm hoặc bằng 0).
 * @param b Số nguyên thứ hai (có thể âm hoặc bằng 0).
 * @param[out] x Biến nhận giá trị nghiệm x sao cho a * x + b * y == g.
 * @param[out] y Biến nhận giá trị nghiệm y sao cho a * x + b * y == g.
 * @return Tp Giá trị g = gcd(|a|, |b|) >= 0 (bằng 0 nếu a == 0 và b == 0).
 *
 * @note Độ phức tạp thời gian: O(log(min(|a|, |b|))), bộ nhớ: O(1).
 *
 * @code{.cpp}
 * long long x, y;
 * long long g = cp::alg::math::extgcd(12LL, 18LL, x, y);
 * // g = 6, x = -1, y = 1
 * @endcode
 */
template <typename Tp>
constexpr Tp extgcd(Tp a, Tp b, Tp& x, Tp& y) {
    auto [g, tx, ty] = extgcd(a, b);
    x = tx;
    y = ty;
    return g;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif
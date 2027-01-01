#ifndef CP_ALG_MATH_TOOLS_CHMINMAX
#define CP_ALG_MATH_TOOLS_CHMINMAX
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Gán `a = b` nếu `b < a`; trả về `true` nếu có cập nhật.
 */
template <typename Tp, typename U>
constexpr bool chmin(Tp& a, const U& b) noexcept(noexcept(b < a) && noexcept(a = b)) {
    if (b < a) {
        a = b;
        return true;
    }
    return false;
}

/**
 * @brief Gán `a = b` nếu `a < b`; trả về `true` nếu có cập nhật.
 */
template <typename Tp, typename U>
constexpr bool chmax(Tp& a, const U& b) noexcept(noexcept(a < b) && noexcept(a = b)) {
    if (a < b) {
        a = b;
        return true;
    }
    return false;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif

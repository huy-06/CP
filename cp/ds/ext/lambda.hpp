#include <functional>
#include <type_traits>
#include <utility>

#ifndef CP_DS_EXT_LAMBDA
#define CP_DS_EXT_LAMBDA
namespace cp {

namespace internal {

template <class Fun>
class lambda {
    Fun fn;

public:
    template <class T, std::enable_if_t<!std::is_same<std::decay_t<T>, lambda>::value, int> = 0>
    explicit lambda(T&& f) noexcept(std::is_nothrow_constructible<Fun, T&&>::value)
        : fn(std::forward<T>(f)) {}

    template <class... Args>
    decltype(auto) operator()(Args&&... args) {
        return fn(std::ref(*this), std::forward<Args>(args)...);
    }

    template <class... Args>
    decltype(auto) operator()(Args&&... args) const {
        return fn(std::ref(*this), std::forward<Args>(args)...);
    }
};

} // namespace interal

namespace ds {

/**
 * @brief Tạo wrapper hỗ trợ lambda gọi đệ quy (Y-combinator, C++14+).
 *
 * @tparam Fun Kiểu của callable/lambda.
 * @param f Lambda nhận `self` làm tham số đầu (`auto self` hoặc `auto&& self`, không dùng `auto&`).
 * @return Đối tượng `internal::lambda` có thể lưu lại hoặc gọi trực tiếp.
 *
 * ```cpp
 * // Đặt tên
 * auto f = cp::ds::lambda([&](auto self, int n) -> int {
 *     return n <= 1 ? 1 : n * self(n - 1);
 * });
 *
 * // Hoặc gọi ẩn danh trực tiếp
 * int res = cp::ds::lambda([&](auto self, int i, int j) -> int {
 *     return (i == 0 || j == 0) ? 0 : self(i - 1, j - 1) + 1;
 * })(n, m);
 * ```
 */
template <class Fun>
internal::lambda<std::decay_t<Fun>> lambda(Fun&& f) {
    return internal::lambda<std::decay_t<Fun>>(std::forward<Fun>(f));
}

} // namespace ds

} // namespace cp
#endif
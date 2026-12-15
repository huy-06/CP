#include <string>
#include <type_traits>
#include <vector>
#include "write.hpp"

#ifndef CP_CPPX_OPS
#define CP_CPPX_OPS

template <typename Tp, std::enable_if_t<!std::is_convertible_v<std::decay_t<Tp>, std::string>, int> = 0>
std::string& operator+=(std::string& lhs, const Tp& rhs) {
    lhs += cp::tostr(rhs);
    return lhs;
}

template <typename Tp, std::enable_if_t<!std::is_convertible_v<std::decay_t<Tp>, std::string>, int> = 0>
std::string operator+(std::string lhs, const Tp& rhs) {
    lhs += rhs;
    return lhs;
}

template <typename Tp, std::enable_if_t<!std::is_convertible_v<std::decay_t<Tp>, std::string>, int> = 0>
std::string operator+(const Tp& lhs, const std::string& rhs) {
    return cp::tostr(lhs) + rhs;
}

template <typename Tp, std::enable_if_t<std::is_integral_v<Tp>, int> = 0>
std::string& operator*=(std::string& lhs, Tp rhs) {
    if (rhs <= 0 || lhs.empty()) {
        lhs.clear();
        return lhs;
    }
    const std::string t = lhs;
    lhs.reserve(t.size() * static_cast<std::size_t>(rhs));
    for (Tp i = 1; i < rhs; ++i) {
        lhs += t;
    }
    return lhs;
}

template <typename Tp, std::enable_if_t<std::is_integral_v<Tp>, int> = 0>
std::string operator*(std::string lhs, Tp rhs) {
    lhs *= rhs;
    return lhs;
}

template <typename Tp>
std::vector<Tp>& operator+=(std::vector<Tp>& lhs, const Tp& rhs) {
    lhs.push_back(rhs);
    return lhs;
}

template <typename Tp>
std::vector<Tp>& operator+=(std::vector<Tp>& lhs, const std::vector<Tp>& rhs) {
    lhs.insert(lhs.end(), rhs.begin(), rhs.end());
    return lhs;
}

template <typename Tp>
std::vector<Tp> operator+(std::vector<Tp> lhs, const Tp& rhs) {
    lhs += rhs;
    return lhs;
}

template <typename Tp>
std::vector<Tp> operator+(std::vector<Tp> lhs, const std::vector<Tp>& rhs) {
    lhs += rhs;
    return lhs;
}

template <typename Tp>
std::vector<Tp> operator+(const Tp& lhs, const std::vector<Tp>& rhs) {
    std::vector<Tp> res;
    res.reserve(1 + rhs.size());
    res.push_back(lhs);
    res.insert(res.end(), rhs.begin(), rhs.end());
    return res;
}

template <typename T1, typename T2, std::enable_if_t<std::is_integral_v<T2>, int> = 0>
std::vector<T1>& operator*=(std::vector<T1>& lhs, T2 rhs) {
    if (rhs <= 0 || lhs.empty()) {
        lhs.clear();
        return lhs;
    }
    const std::vector<T1> t = lhs;
    lhs.reserve(t.size() * static_cast<std::size_t>(rhs));
    for (T2 i = 1; i < rhs; ++i) {
        lhs.insert(lhs.end(), t.begin(), t.end());
    }
    return lhs;
}

template <typename T1, typename T2, std::enable_if_t<std::is_integral_v<T2>, int> = 0>
std::vector<T1> operator*(std::vector<T1> lhs, T2 rhs) {
    lhs *= rhs;
    return lhs;
}

#endif // CP_CPPX_OPS

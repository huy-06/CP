#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifndef CP_CPPX_READ
#define CP_CPPX_READ

namespace cp {

inline int64_t nint() {
    int64_t x;
    if (!(std::cin >> x)) std::exit(0);
    return x;
}

inline long double nfloat() {
    long double x;
    if (!(std::cin >> x)) std::exit(0);
    return x;
}

inline std::string nstr() {
    std::string x;
    if (!(std::cin >> x)) std::exit(0);
    return x;
}

inline std::string nline() {
    std::string x;
    while (std::getline(std::cin, x) && x.empty());
    if (x.empty()) std::exit(0);
    return x;
}

inline std::pair<int64_t, int64_t> npii() {
    int64_t first = nint();
    int64_t second = nint();
    return {first, second};
}

inline std::vector<int64_t> nvi() {
    std::string x = nline();
    std::stringstream ss(x);
    std::vector<int64_t> v;
    int64_t n;
    while (ss >> n) {
        v.push_back(n);
    }
    return v;
}

inline std::vector<int64_t> nvi(int64_t n, int64_t off = 0) {
    std::vector<int64_t> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int64_t i = 0; i < n; ++i) {
        v.push_back(nint() - off);
    }
    return v;
}

inline std::vector<std::string> nvs() {
    std::string x = nline();
    std::stringstream ss(x);
    std::vector<std::string> v;
    std::string s;
    while (ss >> s) {
        v.push_back(s);
    }
    return v;
}

inline std::vector<std::string> nvs(int64_t n) {
    std::vector<std::string> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int64_t i = 0; i < n; ++i) {
        v.push_back(nstr());
    }
    return v;
}

inline std::vector<long double> nvf() {
    std::string x = nline();
    std::stringstream ss(x);
    std::vector<long double> v;
    long double n;
    while (ss >> n) {
        v.push_back(n);
    }
    return v;
}

inline std::vector<long double> nvf(int64_t n) {
    std::vector<long double> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int64_t i = 0; i < n; ++i) {
        v.push_back(nfloat());
    }
    return v;
}

inline std::vector<std::pair<int64_t, int64_t>> nvii(int64_t n, int64_t off = 0) {
    std::vector<std::pair<int64_t, int64_t>> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int64_t i = 0; i < n; ++i) {
        int64_t x = nint() - off;
        int64_t y = nint() - off;
        v.emplace_back(x, y);
    }
    return v;
}

inline std::vector<std::vector<int64_t>> nvvi(int64_t n) {
    std::vector<std::vector<int64_t>> v;
    v.reserve(static_cast<std::size_t>(n));
    for (int64_t i = 0; i < n; ++i) {
        v.push_back(nvi());
    }
    return v;
}

namespace internal {

template <typename Tp>
void read(Tp& x) {
    if (!(std::cin >> x)) std::exit(0);
}

template <typename... Args>
void read(Args&... args) {
    (read(args), ...);
}

} // namespace internal

} // namespace cp

#define ints(...) int64_t __VA_ARGS__; cp::internal::read(__VA_ARGS__)
#define strs(...) std::string __VA_ARGS__; cp::internal::read(__VA_ARGS__)
#define floats(...) long double __VA_ARGS__; cp::internal::read(__VA_ARGS__)

#endif // CP_CPPX_READ

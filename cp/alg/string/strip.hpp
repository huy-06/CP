#include <cctype>
#include <iterator>
#include <string>
#include <vector>

#ifndef CP_ALG_STRING_STRIP
#define CP_ALG_STRING_STRIP
namespace cp {
namespace alg {

template <typename Tp, typename Value>
Tp lstrip(const Tp& a, const Value& val) {
    auto l = std::begin(a), r = std::end(a);
    while (l != r && *l == val) ++l;
    return Tp(l, r);
}

template <typename Tp, typename Value>
Tp rstrip(const Tp& a, const Value& val) {
    auto l = std::begin(a), r = std::end(a);
    while (r != l && *std::prev(r) == val) --r;
    return Tp(l, r);
}

template <typename Tp, typename Value>
Tp strip(const Tp& a, const Value& val) {
    auto l = std::begin(a), r = std::end(a);
    while (l != r && *l == val) ++l;
    while (r != l && *std::prev(r) == val) --r;
    return Tp(l, r);
}

inline std::string lstrip(const std::string& s) {
    auto l = s.begin(), r = s.end();
    while (l != r && std::isspace(static_cast<unsigned char>(*l))) ++l;
    return std::string(l, r);
}

inline std::string rstrip(const std::string& s) {
    auto l = s.begin(), r = s.end();
    while (r != l && std::isspace(static_cast<unsigned char>(*std::prev(r)))) --r;
    return std::string(l, r);
}

inline std::string strip(const std::string& s) {
    auto l = s.begin(), r = s.end();
    while (l != r && std::isspace(static_cast<unsigned char>(*l))) ++l;
    while (r != l && std::isspace(static_cast<unsigned char>(*std::prev(r)))) --r;
    return std::string(l, r);
}

} // namespace alg
} // namespace cp
#endif

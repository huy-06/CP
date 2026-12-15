#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>
#include <ext/pb_ds/assoc_container.hpp>

#ifndef CP_CPPX_WRITE
#define CP_CPPX_WRITE

namespace cp {

namespace internal {

struct stringifier {
    template <typename Tp>
    static std::string apply(const Tp& v) {
        if constexpr (std::is_same_v<Tp, std::string>) {
            return v;
        } else if constexpr (std::is_same_v<Tp, std::string_view>) {
            return std::string(v);
        } else if constexpr (std::is_same_v<Tp, char>) {
            return std::string(1, v);
        } else if constexpr (std::is_same_v<Tp, bool>) {
            return v ? "1" : "0";
        } else if constexpr (std::is_integral_v<Tp> && sizeof(Tp) <= sizeof(long long)) {
            return std::to_string(v);
        } else {
            std::ostringstream oss;
            oss.copyfmt(std::cout);
            oss << v;
            return oss.str();
        }
    }

    static std::string apply(const char* v) {
        return v ? std::string(v) : std::string();
    }

    template <typename T1, typename T2>
    static std::string apply(const std::pair<T1, T2>& v) {
        return apply(v.first) + ' ' + apply(v.second);
    }

    template <typename Tp>
    static std::string apply(const std::vector<Tp>& v) {
        std::string s;
        bool ok = false;
        for (const auto& i : v) {
            if (ok) s += ' ';
            s += apply(i);
            ok = true;
        }
        return s;
    }

    template <typename Tp>
    static std::string apply(const __gnu_pbds::tree<Tp,
                                 __gnu_pbds::null_type,
                                 std::less<Tp>,
                                 __gnu_pbds::rb_tree_tag,
                                 __gnu_pbds::tree_order_statistics_node_update>& v) {
        std::string s;
        bool ok = false;
        for (const auto& i : v) {
            if (ok) s += ' ';
            s += apply(i);
            ok = true;
        }
        return s;
    }
};

template <typename Tp>
void write(bool& ok, const Tp& v) {
    if (ok) std::cout << ' ';
    std::cout << stringifier::apply(v);
    ok = true;
}

} // namespace internal

template <typename Tp>
std::string tostr(const Tp& v) {
    return internal::stringifier::apply(v);
}

template <typename... Args>
void out(const Args&... args) {
    bool ok = false;
    (internal::write(ok, args), ...);
    std::cout << '\n';
}

template <typename... Args>
void ouf(const std::string& fmt, const Args&... args) {
    std::vector<std::string> parts = { tostr(args)... };
    std::size_t ai = 0;
    for (std::size_t i = 0; i < fmt.size(); ++i) {
        if (fmt[i] == '$') {
            if (ai < parts.size()) {
                std::cout << parts[ai++];
            } else {
                std::cout << '$';
            }
        } else {
            std::cout << fmt[i];
        }
    }
    while (ai < parts.size()) {
        std::cout << ' ' << parts[ai++];
    }
    std::cout << '\n';
}

} // namespace cp

#endif // CP_CPPX_WRITE

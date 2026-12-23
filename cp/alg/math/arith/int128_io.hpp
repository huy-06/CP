#include <algorithm>
#include <cctype>
#include <string>

#ifndef CP_ALG_MATH_ARITH_INT128_IO
#define CP_ALG_MATH_ARITH_INT128_IO
namespace cp {
namespace alg {
namespace math {

inline __int128 stoi128(const std::string& str) {
    size_t pos = 0;
    while (pos < str.size() && std::isspace(static_cast<unsigned char>(str[pos]))) {
        ++pos;
    }

    bool negative = false;
    if (pos < str.size() && (str[pos] == '-' || str[pos] == '+')) {
        if (str[pos] == '-') {
            negative = true;
        }
        ++pos;
    }

    __int128 value = 0;
    while (pos < str.size() && std::isdigit(static_cast<unsigned char>(str[pos]))) {
        value = value * 10 + (str[pos] - '0');
        ++pos;
    }

    return negative ? -value : value;
}

inline std::string to_string(unsigned __int128 value) {
    if (value == 0) {
        return "0";
    }

    std::string str;
    while (value > 0) {
        str.push_back(static_cast<char>('0' + static_cast<int>(value % 10)));
        value /= 10;
    }

    std::reverse(str.begin(), str.end());
    return str;
}

inline std::string to_string(__int128 value) {
    if (value == 0) {
        return "0";
    }

    bool negative = (value < 0);
    unsigned __int128 u = negative
        ? static_cast<unsigned __int128>(0) - static_cast<unsigned __int128>(value)
        : static_cast<unsigned __int128>(value);

    std::string str = to_string(u);
    if (negative) {
        str.insert(str.begin(), '-');
    }
    return str;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif

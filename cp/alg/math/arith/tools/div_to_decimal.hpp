#include <cstddef>
#include <utility>

#include "../builtin/arith.hpp"
#include "../builtin/utils.hpp"
#include "../../../../traits/num_traits.hpp"

#ifndef CP_ALG_MATH_ARITH_TOOLS_DIV_TO_DECIMAL
#define CP_ALG_MATH_ARITH_TOOLS_DIV_TO_DECIMAL
namespace cp {
namespace alg {
namespace math {

/**
 * @brief Chia nguyên dài `num / den` ra chuỗi thập phân chính xác `precision` chữ số.
 * Hỗ trợ kiểu nguyên built-in, `__int128`, `ds::int128`, `ds::uint128`, và `ds::bigint`.
 */
template <typename Tp>
std::string div_to_decimal(const Tp& num, const Tp& den, int precision = 6, bool show_pos = false) {
    if (precision < 0) {
        precision = 6;
    }

    bool neg = is_negative(num) != is_negative(den);
    auto ax = uabs(num);
    auto ay = uabs(den);
    using uint_t = decltype(ax);

    uint_t int_part = ax / ay;
    uint_t rem = ax - int_part * ay;

    auto mul10_div = [&](uint_t& r) -> int {
        if constexpr (traits::has_wider_type_v<Tp>) {
            using wide_t = traits::make_wider_t<Tp>;
            wide_t t = static_cast<wide_t>(r) * 10;
            wide_t q = t / static_cast<wide_t>(ay);
            r = static_cast<uint_t>(t - q * static_cast<wide_t>(ay));
            return static_cast<int>(q);
        } else if constexpr (traits::bigint<Tp>) {
            auto qr = Tp::div_mod(r * 10, ay);
            r = std::move(qr.second);
            return static_cast<int>(qr.first);
        } else {
            auto add_mod = [&](uint_t a, uint_t b, int& carry) -> uint_t {
                uint_t diff = ay - b;
                if (a >= diff) {
                    ++carry;
                    return a - diff;
                }
                return a + b;
            };
            int c2 = 0;
            uint_t r2 = add_mod(r, r, c2);
            int c4 = c2 * 2;
            uint_t r4 = add_mod(r2, r2, c4);
            int c8 = c4 * 2;
            uint_t r8 = add_mod(r4, r4, c8);
            int c10 = c8 + c2;
            r = add_mod(r8, r2, c10);
            return c10;
        }
    };

    std::string frac;
    frac.reserve(static_cast<std::size_t>(precision));
    for (int i = 0; i < precision; ++i) {
        frac.push_back(static_cast<char>('0' + mul10_div(rem)));
    }

    uint_t diff = ay - rem;
    bool round_up = false;
    if (rem > diff) {
        round_up = true;
    } else if (rem == diff) {
        if (precision > 0) {
            round_up = ((frac.back() - '0') & 1) != 0;
        } else {
            round_up = (int_part % uint_t(2)) != uint_t(0);
        }
    }
    if (round_up) {
        bool carry = true;
        for (int i = precision - 1; i >= 0 && carry; --i) {
            if (frac[i] == '9') {
                frac[i] = '0';
            } else {
                frac[i] = static_cast<char>(frac[i] + 1);
                carry = false;
            }
        }
        if (carry) {
            int_part += uint_t(1);
        }
    }

    bool all_zero = (int_part == uint_t(0)) && (frac.find_first_not_of('0') == std::string::npos);
    std::string res;
    if (neg && !all_zero) {
        res.push_back('-');
    } else if (show_pos && !neg) {
        res.push_back('+');
    }
    res += to_string(int_part);
    if (precision > 0) {
        res.push_back('.');
        res += frac;
    }
    return res;
}

} // namespace math
} // namespace alg
} // namespace cp
#endif

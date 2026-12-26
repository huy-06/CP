#include <algorithm>
#include <concepts>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../../../alg/math/poly/ntt.hpp"
#include "../../../traits/is_bigint.hpp"
#include "../../../traits/make_unsigned.hpp"
#include "../../../traits/type_traits.hpp"

#ifndef CP_DS_MATH_ARITH_BIGINT
#define CP_DS_MATH_ARITH_BIGINT
namespace cp {
namespace ds {

class bigint {
public:
    using value_type = int;
    static constexpr int base = 1000000000;
    static constexpr int base_digits = 9;

    constexpr bigint() noexcept : sgn(1), d() {}

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    constexpr bigint(Tp x) {
        *this = x;
    }

    bigint(std::string_view s) : sgn(1), d() {
        size_t pos = 0;
        while (pos < s.size() && (s[pos] == '-' || s[pos] == '+')) {
            if (s[pos] == '-') sgn = -sgn;
            ++pos;
        }
        for (int i = static_cast<int>(s.size()) - 1; i >= static_cast<int>(pos); i -= base_digits) {
            int x = 0;
            int l = std::max(static_cast<int>(pos), i - base_digits + 1);
            for (int j = l; j <= i; ++j) {
                x = x * 10 + (s[j] - '0');
            }
            d.push_back(x);
        }
        trim();
    }

    bigint(const std::string& s) : bigint(std::string_view(s)) {}

    bigint(const char* s) : bigint(std::string_view(s)) {}

    bigint(const bigint&) = default;

    bigint(bigint&&) noexcept = default;

    bigint& operator=(const bigint&) = default;

    bigint& operator=(bigint&&) noexcept = default;

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    bigint& operator=(Tp x) {
        d.clear();
        sgn = 1;
        if (x == 0) return *this;

        using uint_t = traits::make_unsigned_t<Tp>;
        uint_t u = static_cast<uint_t>(x);
        if constexpr (traits::is_signed_int<Tp>::value) {
            if (x < 0) {
                sgn = -1;
                u = static_cast<uint_t>(0) - u;
            }
        }
        while (u > 0) {
            d.push_back(static_cast<int>(u % base));
            u /= base;
        }
        return *this;
    }

    static bigint wrap(int s, std::vector<int> v) noexcept {
        bigint r;
        r.sgn = s;
        r.d = std::move(v);
        return r;
    }

    static bigint raw(int s, std::vector<int> v) {
        bigint r = wrap(s, std::move(v));
        r.trim();
        return r;
    }

    constexpr int sign() const noexcept {
        return is_zero() ? 0 : sgn;
    }

    constexpr bool is_zero() const noexcept {
        return d.empty();
    }

    const std::vector<int>& val() const noexcept {
        return d;
    }

    explicit constexpr operator bool() const noexcept {
        return !is_zero();
    }

    template <typename Tp>
    requires (traits::is_integral<Tp>::value && !std::same_as<std::remove_cvref_t<Tp>, bool>)
    explicit constexpr operator Tp() const noexcept {
        using uint_t = traits::make_unsigned_t<Tp>;
        uint_t u = 0;
        for (int i = static_cast<int>(d.size()) - 1; i >= 0; --i) {
            u = u * base + static_cast<uint_t>(d[i]);
        }
        if constexpr (traits::is_signed_int<Tp>::value) {
            return sgn < 0 ? static_cast<Tp>(static_cast<uint_t>(0) - u) : static_cast<Tp>(u);
        }
        return static_cast<Tp>(u);
    }

    std::string to_string() const {
        if (is_zero()) 
            return "0";

        std::string s;
        if (sgn == -1) 
            s += '-';
        s += std::to_string(d.back());
        for (int i = static_cast<int>(d.size()) - 2; i >= 0; --i) {
            std::string sub = std::to_string(d[i]);
            s.append(base_digits - sub.size(), '0');
            s += sub;
        }
        return s;
    }

    bigint operator+() const noexcept {
        return *this;
    }

    bigint operator-() const noexcept {
        return is_zero() ? *this : wrap(-sgn, d);
    }

    bigint& operator+=(const bigint& rhs) {
        if (sgn == rhs.sgn) {
            add_abs(d, rhs.d);
        } else if (cmp(rhs) >= 0) {
            sub_abs(d, rhs.d);
            trim();
        } else {
            std::vector<int> t = rhs.d;
            sub_abs(t, d);
            d = std::move(t);
            sgn = rhs.sgn;
            trim();
        }
        return *this;
    }

    bigint& operator-=(const bigint& rhs) {
        if (this == &rhs) {
            d.clear();
            sgn = 1;
            return *this;
        }
        if (sgn != rhs.sgn) {
            add_abs(d, rhs.d);
        } else if (cmp(rhs) >= 0) {
            sub_abs(d, rhs.d);
            trim();
        } else {
            std::vector<int> t = rhs.d;
            sub_abs(t, d);
            d = std::move(t);
            sgn = -sgn;
            trim();
        }
        return *this;
    }

    bigint& operator*=(const bigint& rhs) {
        if (is_zero() || rhs.is_zero()) 
            return *this = 0;

        auto split = [](const std::vector<int>& v) {
            std::vector<long long> r;
            r.reserve(v.size() * 3);
            for (int x : v) {
                r.push_back(x % 1000);
                r.push_back((x / 1000) % 1000);
                r.push_back(x / 1000000);
            }
            while (!r.empty() && r.back() == 0) 
                r.pop_back();
            return r;
        };

        auto pc = alg::math::convolution(split(d), split(rhs.d));

        std::vector<long long> t;
        t.reserve(pc.size() + 5);
        long long c = 0;
        for (size_t i = 0; i < pc.size(); ++i) {
            long long cur = pc[i] + c;
            t.push_back(cur % 1000);
            c = cur / 1000;
        }
        while (c > 0) {
            t.push_back(c % 1000);
            c /= 1000;
        }

        d.clear();
        d.reserve((t.size() + 2) / 3);
        for (size_t i = 0; i < t.size(); i += 3) {
            long long x0 = t[i];
            long long x1 = (i + 1 < t.size()) ? t[i + 1] : 0;
            long long x2 = (i + 2 < t.size()) ? t[i + 2] : 0;
            d.push_back(static_cast<int>(x0 + x1 * 1000 + x2 * 1000000));
        }

        sgn *= rhs.sgn;
        trim();
        return *this;
    }

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    bigint& operator*=(Tp rhs) {
        if (rhs == 0 || is_zero()) 
            return *this = 0;

        using uint_t = traits::make_unsigned_t<Tp>;
        uint_t u = static_cast<uint_t>(rhs);
        int rs = 1;
        if constexpr (traits::is_signed_int<Tp>::value) {
            if (rhs < 0) {
                rs = -1;
                u = static_cast<uint_t>(0) - u;
            }
        }
        constexpr unsigned long long lim = std::numeric_limits<unsigned long long>::max() / base;
        if (u > lim) 
            return *this *= bigint(rhs);

        unsigned long long m = static_cast<unsigned long long>(u);
        unsigned long long c = 0;
        for (size_t i = 0; i < d.size() || c; ++i) {
            if (i == d.size()) 
                d.push_back(0);
            unsigned long long cur = static_cast<unsigned long long>(d[i]) * m + c;
            d[i] = static_cast<int>(cur % base);
            c = cur / base;
        }
        sgn *= rs;
        trim();
        return *this;
    }

    bigint& operator/=(const bigint& rhs) {
        return *this = div_mod(*this, rhs).first;
    }

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    bigint& operator/=(Tp rhs) {
        if (rhs == 0) 
            throw std::runtime_error("Division by zero");
        if (is_zero()) 
            return *this;

        using uint_t = traits::make_unsigned_t<Tp>;
        uint_t u = static_cast<uint_t>(rhs);
        int rs = 1;
        if constexpr (traits::is_signed_int<Tp>::value) {
            if (rhs < 0) {
                rs = -1;
                u = static_cast<uint_t>(0) - u;
            }
        }
        constexpr unsigned long long lim = std::numeric_limits<unsigned long long>::max() / base;
        if (u > lim) 
            return *this /= bigint(rhs);

        unsigned long long m = static_cast<unsigned long long>(u);
        unsigned long long c = 0;
        for (int i = static_cast<int>(d.size()) - 1; i >= 0; --i) {
            unsigned long long cur = c * base + static_cast<unsigned long long>(d[i]);
            d[i] = static_cast<int>(cur / m);
            c = cur % m;
        }
        sgn *= rs;
        trim();
        return *this;
    }

    bigint& operator%=(const bigint& rhs) {
        return *this = div_mod(*this, rhs).second;
    }

    bigint& operator++() { 
        return *this += 1;
    }

    bigint& operator--() {
        return *this -= 1;
    }

    bigint operator++(int) {
        bigint r = *this;
        ++*this;
        return r;
    }

    bigint operator--(int) {
        bigint r = *this;
        --*this;
        return r;
    }

    template <typename Int>
    requires (traits::is_integral<Int>::value)
    bigint pow(Int k) const {
        bigint r = 1, a = *this;
        for (; k > 0; k >>= 1, a *= a) {
            if (k & 1) 
                r *= a;
        }
        return r;
    }

    static std::pair<bigint, bigint> div_mod(const bigint& lhs, const bigint& rhs) {
        if (rhs.is_zero()) 
            throw std::runtime_error("Division by zero");
        if (lhs.is_zero()) 
            return {bigint(0), bigint(0)};

        bigint a = wrap(1, lhs.d);
        bigint b = wrap(1, rhs.d);
        if (a < b) 
            return {bigint(0), lhs};
        if (b.d.size() <= 64) 
            return div_small(lhs, rhs);

        long long norm = base / (b.d.back() + 1);
        a *= norm;
        b *= norm;

        int k = static_cast<int>(b.d.size());
        bigint iv = b.inv(k);
        bigint q(0);

        while (a >= b) {
            int n = static_cast<int>(a.d.size());
            if (n <= 2 * k) {
                bigint dq = a * iv;
                dq.shr(2 * k);

                bigint p = dq * b;
                while (a >= p + b) {
                    ++dq;
                    p += b;
                }
                a -= p;
                q += dq;
                break;
            }

            int sh = n - 2 * k;
            bigint t = wrap(1, std::vector<int>(a.d.begin() + sh, a.d.end()));
            bigint dq = t * iv;
            dq.shr(2 * k);
            if (dq.is_zero()) 
                dq = 1;

            bigint p = dq * b;
            bigint bs = b;
            bs.shl(sh);
            dq.shl(sh);
            p.shl(sh);

            while (a < p) {
                --dq;
                p -= bs;
            }
            a -= p;
            q += dq;
        }

        q.sgn = lhs.sgn * rhs.sgn;
        q.trim();

        bigint r = a / norm;
        r.sgn = lhs.sgn;
        if (r.is_zero()) 
            r.sgn = 1;
        return {q, r};
    }

    friend bigint operator+(bigint lhs, const bigint& rhs) {
        return lhs += rhs;
    }

    friend bigint operator-(bigint lhs, const bigint& rhs) {
        return lhs -= rhs;
    }

    friend bigint operator*(bigint lhs, const bigint& rhs) {
        return lhs *= rhs;
    }

    friend bigint operator/(bigint lhs, const bigint& rhs) {
        return lhs /= rhs;
    }

    friend bigint operator%(bigint lhs, const bigint& rhs) {
        return lhs %= rhs;
    }

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    friend bigint operator*(bigint lhs, Tp rhs) {
        return lhs *= rhs;
    }

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    friend bigint operator*(Tp lhs, const bigint& rhs) {
        return rhs * lhs;
    }

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    friend bigint operator/(bigint lhs, Tp rhs) {
        return lhs /= rhs;
    }

    template <typename Tp>
    requires (traits::is_integral<Tp>::value)
    friend Tp operator%(const bigint& lhs, Tp rhs) {
        if (rhs == 0) 
            throw std::runtime_error("Modulo by zero");

        using uint_t = traits::make_unsigned_t<Tp>;
        uint_t u = static_cast<uint_t>(rhs);
        if constexpr (traits::is_signed_int<Tp>::value) {
            if (rhs < 0) 
                u = static_cast<uint_t>(0) - u;
        }
        constexpr unsigned long long lim = std::numeric_limits<unsigned long long>::max() / base;
        if (u > lim) 
            return static_cast<Tp>(div_mod(lhs, bigint(rhs)).second);

        unsigned long long m = static_cast<unsigned long long>(u);
        unsigned long long r = 0;
        for (int i = static_cast<int>(lhs.d.size()) - 1; i >= 0; --i) {
            r = (r * base + static_cast<unsigned long long>(lhs.d[i])) % m;
        }
        if constexpr (traits::is_signed_int<Tp>::value) {
            return lhs.sgn < 0 ? -static_cast<Tp>(r) : static_cast<Tp>(r);
        }
        return static_cast<Tp>(lhs.sgn < 0 ? static_cast<uint_t>(0) - static_cast<uint_t>(r) : static_cast<uint_t>(r));
    }

    friend bool operator==(const bigint& lhs, const bigint& rhs) {
        if (lhs.is_zero() && rhs.is_zero()) 
            return true;
        return lhs.sgn == rhs.sgn && lhs.d == rhs.d;
    }

    friend bool operator!=(const bigint& lhs, const bigint& rhs) { 
        return !(lhs == rhs);
    }

    friend bool operator<(const bigint& lhs, const bigint& rhs) {
        if (lhs.sgn != rhs.sgn) 
            return lhs.sgn < rhs.sgn;
        if (lhs.is_zero() && rhs.is_zero()) 
            return false;
        int c = lhs.cmp(rhs);
        return lhs.sgn > 0 ? c < 0 : c > 0;
    }

    friend bool operator>(const bigint& lhs, const bigint& rhs) {
        return rhs < lhs;
    }

    friend bool operator<=(const bigint& lhs, const bigint& rhs) {
        return !(rhs < lhs);
    }

    friend bool operator>=(const bigint& lhs, const bigint& rhs) {
        return !(lhs < rhs);
    }

    friend std::istream& operator>>(std::istream& is, bigint& x) {
        std::string s;
        if (is >> s) 
            x = bigint(s);
        return is;
    }

    friend std::ostream& operator<<(std::ostream& os, const bigint& x) {
        return os << x.to_string();
    }

private:
    int sgn;
    std::vector<int> d;

    void trim() {
        while (!d.empty() && d.back() == 0) 
            d.pop_back();
        if (d.empty()) 
            sgn = 1;
    }

    int cmp(const bigint& rhs) const {
        if (d.size() != rhs.d.size()) 
            return d.size() < rhs.d.size() ? -1 : 1;
        for (int i = static_cast<int>(d.size()) - 1; i >= 0; --i) {
            if (d[i] != rhs.d[i]) 
                return d[i] < rhs.d[i] ? -1 : 1;
        }
        return 0;
    }

    static void add_abs(std::vector<int>& x, const std::vector<int>& y) {
        size_t n = y.size();
        int c = 0;
        for (size_t i = 0; i < std::max(x.size(), n) || c; ++i) {
            if (i == x.size()) 
                x.push_back(0);
            x[i] += c + (i < n ? y[i] : 0);
            c = x[i] >= base;
            if (c) 
                x[i] -= base;
        }
    }

    static void sub_abs(std::vector<int>& x, const std::vector<int>& y) {
        int c = 0;
        for (size_t i = 0; i < y.size() || c; ++i) {
            x[i] -= c + (i < y.size() ? y[i] : 0);
            c = x[i] < 0;
            if (c) 
                x[i] += base;
        }
    }

    void shl(int k) {
        if (k > 0 && !is_zero()) 
            d.insert(d.begin(), k, 0);
    }

    void shr(int k) {
        if (k <= 0 || is_zero()) 
            return;
        if (k >= static_cast<int>(d.size())) {
            d.clear();
            sgn = 1;
            return;
        }
        d.erase(d.begin(), d.begin() + k);
        trim();
    }

    bigint inv(int k) const {
        if (k <= 64) {
            bigint p;
            p.d.assign(2 * k + 1, 0);
            p.d.back() = 1;
            return div_small(p, *this).first;
        }

        int m = (k + 1) / 2;
        bigint t = *this;
        t.shr(k - m);

        bigint x = t.inv(m);
        bigint t1 = x;
        long long c = 0;
        for (int& v : t1.d) {
            long long cur = v * 2LL + c;
            v = static_cast<int>(cur % base);
            c = cur / base;
        }
        if (c) 
            t1.d.push_back(static_cast<int>(c));
        t1.shl(k + m);

        bigint nx = t1 - (x * (*this)) * x;
        nx.shr(2 * m);

        bigint p;
        p.d.assign(2 * k + 1, 0);
        p.d.back() = 1;

        bigint pr = nx * (*this);
        if (pr > p) {
            bigint df = pr - p;
            while (!df.is_zero() && df >= *this) {
                df -= *this;
                --nx;
            }
            if (!df.is_zero()) 
                --nx;
        } else {
            bigint df = p - pr;
            while (df >= *this) {
                df -= *this;
                ++nx;
            }
        }
        return nx;
    }

    static std::pair<bigint, bigint> div_small(const bigint& lhs, const bigint& rhs) {
        bigint a = wrap(1, lhs.d);
        bigint b = wrap(1, rhs.d);
        if (a < b) 
            return {bigint(0), lhs};

        long long norm = base / (b.d.back() + 1);
        a *= norm;
        b *= norm;

        int n = static_cast<int>(a.d.size());
        int m = static_cast<int>(b.d.size());
        bigint q(0);
        q.d.assign(n - m + 1, 0);
        a.d.push_back(0);

        for (int i = n - m; i >= 0; --i) {
            long long t = static_cast<long long>(a.d[i + m]) * base + a.d[i + m - 1];
            long long qg = t / b.d.back();
            long long rg = t % b.d.back();

            while (qg == base || (m > 1 && qg * b.d[m - 2] > rg * base + a.d[i + m - 2])) {
                --qg;
                rg += b.d.back();
                if (rg >= base) 
                    break;
            }

            long long c = 0;
            for (int j = 0; j < m; ++j) {
                long long pr = qg * b.d[j] + c;
                long long df = a.d[i + j] - (pr % base);
                c = pr / base;
                if (df < 0) {
                    df += base;
                    ++c;
                }
                a.d[i + j] = static_cast<int>(df);
            }
            a.d[i + m] -= static_cast<int>(c);

            if (a.d[i + m] < 0) {
                --qg;
                c = 0;
                for (int j = 0; j < m; ++j) {
                    long long s = a.d[i + j] + b.d[j] + c;
                    a.d[i + j] = static_cast<int>(s % base);
                    c = s / base;
                }
                a.d[i + m] += static_cast<int>(c);
            }
            q.d[i] = static_cast<int>(qg);
        }

        q.sgn = lhs.sgn * rhs.sgn;
        q.trim();

        a.trim();
        bigint r = a / norm;
        r.sgn = lhs.sgn;
        if (r.is_zero()) 
            r.sgn = 1;
        return {q, r};
    }
};

} // namespace ds

namespace traits {

template <>
inline constexpr bool is_bigint_v<ds::bigint> = true;

} // namespace traits

} // namespace cp
#endif

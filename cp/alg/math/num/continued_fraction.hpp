#include <algorithm>
#include <cmath>
#include <compare>
#include <utility>
#include <vector>

#include "../../../traits/type_traits.hpp"

#ifndef CP_ALG_MATH_NUM_CONTINUED_FRACTION
#define CP_ALG_MATH_NUM_CONTINUED_FRACTION
namespace cp {
namespace alg {
namespace math {

/// @brief Xây dựng liên phân số từ phân số n/d
template <typename Tp>
std::vector<Tp> to_continued_fraction(Tp n, Tp d) {
    std::vector<Tp> coeffs;
    while (d != 0) {
        coeffs.push_back(n / d);
        n %= d;
        std::swap(n, d);
    }
    return coeffs;
}

/// @brief Xấp xỉ một số thực x thành dãy liên phân số với giới hạn mẫu số
/// @param limit_q Giới hạn tối đa của mẫu số (để tránh tràn số Tp)
template <typename Tp>
std::vector<Tp> to_continued_fraction_real(long double x, Tp limit_q) {
    std::vector<Tp> coeffs;
    Tp p_prev = 0, p_curr = 1;
    Tp q_prev = 1, q_curr = 0;

    while (true) {
        Tp a = static_cast<Tp>(std::floor(x + 1E-12L));
        Tp q_next = a * q_curr + q_prev;

        if (q_next > limit_q) {
            break;
        }

        coeffs.push_back(a);

        Tp p_next = a * p_curr + p_prev;
        p_prev = p_curr;
        p_curr = p_next;
        q_prev = q_curr;
        q_curr = q_next;

        if (std::abs(x - a) < 1E-12L) {
            break;
        }
        x = 1.0L / (x - a);
    }

    return coeffs;
}

/// @brief Tính tất cả các giản phân (convergents) P_k/Q_k từ dãy hệ số
/// @return Vector các cặp {tử_số, mẫu_số}
template <typename Tp>
std::vector<std::pair<Tp, Tp>> get_convergents(const std::vector<Tp>& coeffs) {
    std::vector<std::pair<Tp, Tp>> res;
    if (coeffs.empty()) {
        return res;
    }

    Tp p_prev = 1, p_curr = coeffs[0];
    Tp q_prev = 0, q_curr = 1;
    res.push_back({p_curr, q_curr});

    for (int i = 1; i < int(coeffs.size()); ++i) {
        Tp p_next = coeffs[i] * p_curr + p_prev;
        Tp q_next = coeffs[i] * q_curr + q_prev;
        p_prev = p_curr;
        p_curr = p_next;
        q_prev = q_curr;
        q_curr = q_next;
        res.push_back({p_curr, q_curr});
    }

    return res;
}

/// @brief Tính giản phân thứ k (P_k/Q_k)
template <typename Tp>
std::pair<Tp, Tp> get_nth_convergent(const std::vector<Tp>& coeffs, int k) {
    int n = std::min(int(coeffs.size()) - 1, k);
    Tp p_prev = 1, p_curr = coeffs[0];
    Tp q_prev = 0, q_curr = 1;

    for (int i = 1; i <= n; ++i) {
        Tp p_next = coeffs[i] * p_curr + p_prev;
        Tp q_next = coeffs[i] * q_curr + q_prev;
        p_prev = p_curr;
        p_curr = p_next;
        q_prev = q_curr;
        q_curr = q_next;
    }

    return {p_curr, q_curr};
}

/// @brief So sánh hai phân số dương a/b và c/d không tràn số bằng liên phân số.
template <typename Tp>
constexpr std::partial_ordering cmp_fraction_cf(Tp a, Tp b, Tp c, Tp d) {
    while (true) {
        Tp q1 = a / b;
        Tp q2 = c / d;
        if (q1 != q2) {
            return q1 < q2 ? std::partial_ordering::less : std::partial_ordering::greater;
        }
        Tp r1 = a - q1 * b;
        Tp r2 = c - q2 * d;
        if (r1 == Tp(0) && r2 == Tp(0)) {
            return std::partial_ordering::equivalent;
        }
        if (r1 == Tp(0)) {
            return std::partial_ordering::less;
        }
        if (r2 == Tp(0)) {
            return std::partial_ordering::greater;
        }
        Tp na = d, nb = r2, nc = b, nd = r1;
        a = std::move(na);
        b = std::move(nb);
        c = std::move(nc);
        d = std::move(nd);
    }
}

/// @brief Tìm phân số xấp xỉ gần nhất của số thực không âm x với mẫu số <= max_den (kèm giới hạn max_val).
template <typename Tp, typename ToLd, typename FromLd>
std::pair<Tp, Tp> approx_fraction(long double x, const Tp& max_den, bool has_bound, const Tp& max_val, ToLd to_long_double, FromLd from_long_double) {
    const long double ld_mxden = to_long_double(max_den);
    const long double ld_bound = has_bound ? to_long_double(max_val) : 1E300L;
    constexpr long double stop_eps = 1E-18L;

    Tp p0 = 0, q0 = 1;
    Tp p1 = 1, q1 = 0;
    long double cf = x;

    auto pick_best = [&](const Tp& np, const Tp& nq) -> std::pair<Tp, Tp> {
        if (nq == Tp(0)) {
            return {p1, q1};
        }
        if (q1 == Tp(0)) {
            return {np, nq};
        }
        long double err1 = std::abs(to_long_double(p1) / to_long_double(q1) - x);
        long double err2 = std::abs(to_long_double(np) / to_long_double(nq) - x);
        return err2 <= err1 ? std::pair<Tp, Tp>{np, nq} : std::pair<Tp, Tp>{p1, q1};
    };

    for (int iter = 0; iter < 128; ++iter) {
        long double af = std::floor(cf);
        if (!std::isfinite(af) || af < 0) {
            break;
        }

        Tp k_lim = max_den;
        if (q1 > Tp(0)) {
            k_lim = std::min(k_lim, (max_den - q0) / q1);
        }
        if (has_bound && p1 > Tp(0)) {
            k_lim = std::min(k_lim, (max_val - p0) / p1);
        }

        if ((has_bound && af > ld_bound) || af > ld_mxden) {
            if (k_lim > Tp(0)) {
                return pick_best(p0 + k_lim * p1, q0 + k_lim * q1);
            }
            return {p1, q1};
        }

        Tp a = from_long_double(af);
        if ((q1 > Tp(0) || (has_bound && p1 > Tp(0))) && a > k_lim) {
            if (k_lim > Tp(0)) {
                return pick_best(p0 + k_lim * p1, q0 + k_lim * q1);
            }
            return {p1, q1};
        }

        Tp p2 = p0 + a * p1;
        Tp q2 = q0 + a * q1;
        p0 = std::move(p1);
        q0 = std::move(q1);
        p1 = std::move(p2);
        q1 = std::move(q2);

        long double rem = cf - af;
        if (rem <= stop_eps) {
            break;
        }
        if (std::abs(to_long_double(p1) / to_long_double(q1) - x) <= stop_eps * (x > 1.0L ? x : 1.0L)) {
            break;
        }
        cf = 1.0L / rem;
    }

    if (q1 == Tp(0)) {
        return {Tp(0), Tp(1)};
    }
    return {p1, q1};
}

/// @brief Rút gọn xấp xỉ phân số không âm n/d sao cho mẫu số <= max_den.
template <typename Tp>
std::pair<Tp, Tp> limit_denominator(const Tp& n_in, const Tp& d_in, const Tp& max_den) {
    if (d_in <= max_den) {
        return {n_in, d_in};
    }

    Tp p0 = 0, q0 = 1;
    Tp p1 = 1, q1 = 0;
    Tp n = n_in;
    Tp d = d_in;

    while (true) {
        Tp a = n / d;
        Tp q2 = q0 + a * q1;
        if (q2 > max_den) {
            break;
        }
        Tp p2 = p0 + a * p1;
        p0 = std::move(p1);
        q0 = std::move(q1);
        p1 = std::move(p2);
        q1 = std::move(q2);
        Tp r = n - a * d;
        if (r == Tp(0)) {
            break;
        }
        n = std::move(d);
        d = std::move(r);
    }

    Tp k = (max_den - q0) / q1;
    Tp b1_n = p0 + k * p1;
    Tp b1_d = q0 + k * q1;
    Tp b2_n = p1;
    Tp b2_d = q1;

    // So sánh |b2 - n_in/d_in| <= |b1 - n_in/d_in| bằng nhân chéo (dùng make_wider_t khi có).
    using wide_t = traits::make_wider_t<Tp>;
    wide_t lhs1 = static_cast<wide_t>(b1_n) * static_cast<wide_t>(d_in);
    wide_t rhs1 = static_cast<wide_t>(n_in) * static_cast<wide_t>(b1_d);
    wide_t d1 = lhs1 >= rhs1 ? lhs1 - rhs1 : rhs1 - lhs1;
    wide_t lhs2 = static_cast<wide_t>(b2_n) * static_cast<wide_t>(d_in);
    wide_t rhs2 = static_cast<wide_t>(n_in) * static_cast<wide_t>(b2_d);
    wide_t d2 = lhs2 >= rhs2 ? lhs2 - rhs2 : rhs2 - lhs2;

    if (cmp_fraction_cf(d2, static_cast<wide_t>(b2_d), d1, static_cast<wide_t>(b1_d)) != std::partial_ordering::greater) {
        return {b2_n, b2_d};
    }
    return {b1_n, b1_d};
}

} // namespace math
} // namespace alg
} // namespace cp
#endif

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <concepts>
#include <type_traits>
#include <vector>

#include "../mod/mod_inverse.hpp"
#include "../mod/primitive_root.hpp"
#include "../mod/safe_mod.hpp"
#include "../../../traits/is_modint.hpp"
#include "../../../ds/math/mod/montgomery_modint.hpp"
#include "../../../ds/math/mod/static_modint.hpp"

#ifndef CP_ALG_MATH_POLY_NTT
#define CP_ALG_MATH_POLY_NTT

namespace cp {

namespace internal {

template <typename mint, unsigned long long g = alg::math::primitive_root(mint::mod())>
struct ntt_info {
    static constexpr int rank2 = std::countr_zero(static_cast<unsigned long long>(mint::mod() - 1));
    std::array<mint, rank2 + 1> root{};
    std::array<mint, rank2 + 1> iroot{};
    std::array<mint, (rank2 >= 2 ? rank2 - 1 : 1)> rate2{};
    std::array<mint, (rank2 >= 2 ? rank2 - 1 : 1)> irate2{};
    std::array<mint, (rank2 >= 3 ? rank2 - 2 : 1)> rate3{};
    std::array<mint, (rank2 >= 3 ? rank2 - 2 : 1)> irate3{};

    constexpr ntt_info() {
        root[rank2] = mint(g).pow((mint::mod() - 1) >> rank2);
        iroot[rank2] = root[rank2].inv();
        for (int i = rank2 - 1; i >= 0; --i) {
            root[i] = root[i + 1] * root[i + 1];
            iroot[i] = iroot[i + 1] * iroot[i + 1];
        }

        mint prod = 1, iprod = 1;
        for (int i = 0; i <= rank2 - 2; ++i) {
            rate2[i] = root[i + 2] * prod;
            irate2[i] = iroot[i + 2] * iprod;
            prod *= iroot[i + 2];
            iprod *= root[i + 2];
        }

        prod = 1;
        iprod = 1;
        for (int i = 0; i <= rank2 - 3; ++i) {
            rate3[i] = root[i + 3] * prod;
            irate3[i] = iroot[i + 3] * iprod;
            prod *= iroot[i + 3];
            iprod *= root[i + 3];
        }
    }
};

constexpr bool is_ntt_friendly(unsigned long long mod) noexcept {
    return mod > 1 && std::countr_zero(mod - 1) >= 15;
}

template <typename Tp>
constexpr std::vector<Tp> convolution_naive(const std::vector<Tp>& a, const std::vector<Tp>& b) {
    int n = static_cast<int>(a.size());
    int m = static_cast<int>(b.size());
    if (n == 0 || m == 0) {
        return {};
    }

    std::vector<Tp> ans(n + m - 1, Tp(0));
    if (n < m) {
        for (int j = 0; j < m; ++j) {
            for (int i = 0; i < n; ++i) {
                ans[i + j] += a[i] * b[j];
            }
        }
    } else {
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                ans[i + j] += a[i] * b[j];
            }
        }
    }
    return ans;
}

} // namespace internal

namespace alg {
namespace math {

/**
 * @brief Biến đổi Number Theoretic Transform thuận (NTT) tại chỗ.
 *
 * @tparam mint Kiểu modulo thỏa mãn `traits::modint<mint>` và `MOD - 1` chia hết cho `a.size()`.
 * @param a Mảng hệ số có kích thước là lũy thừa của `2`.
 * @note Độ phức tạp: `O(N log N)`.
 */
template <traits::modint mint>
constexpr void ntt(std::vector<mint>& a) {
    int n = static_cast<int>(a.size());
    if (n <= 1) {
        return;
    }

    assert(std::has_single_bit(static_cast<unsigned int>(n)));

    int h = std::countr_zero(static_cast<unsigned int>(n));
    static constexpr internal::ntt_info<mint> info;

    int len = 0;
    while (len < h) {
        if (h - len == 1) {
            int p = 1 << (h - len - 1);
            mint rot = 1;
            for (int s = 0; s < (1 << len); ++s) {
                int offset = s << (h - len);
                for (int i = 0; i < p; ++i) {
                    auto l = a[i + offset];
                    auto r = a[i + offset + p] * rot;
                    a[i + offset] = l + r;
                    a[i + offset + p] = l - r;
                }
                if (s + 1 != (1 << len)) {
                    rot *= info.rate2[std::countr_zero(~static_cast<unsigned int>(s))];
                }
            }
            ++len;
        } else {
            int p = 1 << (h - len - 2);
            mint rot = 1, imag = info.root[2];
            for (int s = 0; s < (1 << len); ++s) {
                mint rot2 = rot * rot;
                mint rot3 = rot2 * rot;
                int offset = s << (h - len);
                for (int i = 0; i < p; ++i) {
                    auto a0 = a[i + offset];
                    auto a1 = a[i + offset + p] * rot;
                    auto a2 = a[i + offset + 2 * p] * rot2;
                    auto a3 = a[i + offset + 3 * p] * rot3;

                    auto t0 = a0 + a2;
                    auto t2 = a0 - a2;
                    auto t1 = a1 + a3;
                    auto t3 = (a1 - a3) * imag;

                    a[i + offset]         = t0 + t1;
                    a[i + offset + p]     = t0 - t1;
                    a[i + offset + 2 * p] = t2 + t3;
                    a[i + offset + 3 * p] = t2 - t3;
                }
                if (s + 1 != (1 << len)) {
                    rot *= info.rate3[std::countr_zero(~static_cast<unsigned int>(s))];
                }
            }
            len += 2;
        }
    }
}

/**
 * @brief Biến đổi Number Theoretic Transform nghịch đảo (INTT) tại chỗ (đã chia cho `N`).
 *
 * @tparam mint Kiểu modulo thỏa mãn `traits::modint<mint>` và `MOD - 1` chia hết cho `a.size()`.
 * @param a Mảng giá trị trong miền NTT có kích thước là lũy thừa của `2`.
 * @note Độ phức tạp: `O(N log N)`.
 */
template <traits::modint mint>
constexpr void intt(std::vector<mint>& a) {
    int n = static_cast<int>(a.size());
    if (n <= 1) {
        return;
    }

    assert(std::has_single_bit(static_cast<unsigned int>(n)));

    int h = std::countr_zero(static_cast<unsigned int>(n));
    static constexpr internal::ntt_info<mint> info;

    int len = h;
    while (len > 0) {
        if (len == 1) {
            int p = 1 << (h - len);
            mint irot = 1;
            for (int s = 0; s < (1 << (len - 1)); ++s) {
                int offset = s << (h - len + 1);
                for (int i = 0; i < p; ++i) {
                    auto l = a[i + offset];
                    auto r = a[i + offset + p];
                    a[i + offset] = l + r;
                    a[i + offset + p] = (l - r) * irot;
                }
                if (s + 1 != (1 << (len - 1))) {
                    irot *= info.irate2[std::countr_zero(~static_cast<unsigned int>(s))];
                }
            }
            --len;
        } else {
            int p = 1 << (h - len);
            mint irot = 1, iimag = info.iroot[2];
            for (int s = 0; s < (1 << (len - 2)); ++s) {
                mint irot2 = irot * irot;
                mint irot3 = irot2 * irot;
                int offset = s << (h - len + 2);
                for (int i = 0; i < p; ++i) {
                    auto a0 = a[i + offset];
                    auto a1 = a[i + offset + p];
                    auto a2 = a[i + offset + 2 * p];
                    auto a3 = a[i + offset + 3 * p];

                    auto t0 = a0 + a1;
                    auto t2 = a0 - a1;
                    auto t1 = a2 + a3;
                    auto t3 = (a2 - a3) * iimag;

                    a[i + offset]         = t0 + t1;
                    a[i + offset + p]     = (t2 + t3) * irot;
                    a[i + offset + 2 * p] = (t0 - t1) * irot2;
                    a[i + offset + 3 * p] = (t2 - t3) * irot3;
                }
                if (s + 1 != (1 << (len - 2))) {
                    irot *= info.irate3[std::countr_zero(~static_cast<unsigned int>(s))];
                }
            }
            len -= 2;
        }
    }

    mint inv_n = mint(n).inv();
    for (auto& val : a) {
        val *= inv_n;
    }
}

/**
 * @brief Nhân chập (Convolution) cho hai dãy hệ số kiểu `traits::modint`.
 *
 * Tự động chọn thuật toán tối ưu:
 * - Nhân trực tiếp `O(NM)` khi `min(N, M) <= 60`.
 * - NTT trực tiếp (hoặc block-NTT nếu kích thước vượt lũy thừa 2 lớn nhất chia hết `MOD - 1`) khi `MOD` thân thiện NTT.
 * - CRT 3-modulo (`998244353`, `754974721`, `469762049`) khi `MOD` là modulo bất kỳ (ví dụ `10^9 + 7`).
 *
 * @tparam mint Kiểu modulo (`traits::modint<mint>`).
 * @param a Dãy hệ số thứ nhất.
 * @param b Dãy hệ số thứ hai.
 * @return Dãy kết quả kích thước `a.size() + b.size() - 1` (hoặc rỗng nếu một trong hai dãy rỗng).
 * @note Độ phức tạp: `O((N + M) log(N + M))`.
 */
template <traits::modint mint>
constexpr std::vector<mint> convolution(const std::vector<mint>& a, const std::vector<mint>& b) {
    int n = static_cast<int>(a.size());
    int m = static_cast<int>(b.size());
    if (n == 0 || m == 0) {
        return {};
    }
    if (std::min(n, m) <= 60) {
        return internal::convolution_naive(a, b);
    }

    int req = n + m - 1;
    int siz = static_cast<int>(std::bit_ceil(static_cast<unsigned int>(req)));

    if constexpr (internal::is_ntt_friendly(mint::mod())) {
        int rank = std::countr_zero(static_cast<unsigned long long>(mint::mod() - 1));
        int len = 1 << rank;

        if (req <= len) {
            std::vector<mint> fa(siz), fb(siz);
            std::ranges::copy(a, fa.begin());
            std::ranges::copy(b, fb.begin());
            ntt(fa);
            ntt(fb);
            for (int i = 0; i < siz; ++i) {
                fa[i] *= fb[i];
            }
            intt(fa);
            fa.resize(req);
            return fa;
        }

        int h = len >> 1;
        int b1 = (n + h - 1) / h;
        int b2 = (m + h - 1) / h;
        std::vector<std::vector<mint>> as(b1, std::vector<mint>(len, mint(0)));
        std::vector<std::vector<mint>> bs(b2, std::vector<mint>(len, mint(0)));

        for (int i = 0; i < b1; ++i) {
            int l = i * h;
            int r = std::min(n, l + h);
            std::copy(a.begin() + l, a.begin() + r, as[i].begin());
            ntt(as[i]);
        }
        for (int i = 0; i < b2; ++i) {
            int l = i * h;
            int r = std::min(m, l + h);
            std::copy(b.begin() + l, b.begin() + r, bs[i].begin());
            ntt(bs[i]);
        }

        int b3 = b1 + b2 - 1;
        std::vector<std::vector<mint>> cs(b3, std::vector<mint>(len, mint(0)));
        for (int i = 0; i < b1; ++i) {
            for (int j = 0; j < b2; ++j) {
                for (int k = 0; k < len; ++k) {
                    cs[i + j][k] += as[i][k] * bs[j][k];
                }
            }
        }

        std::vector<mint> res(req, mint(0));
        for (int i = 0; i < b3; ++i) {
            intt(cs[i]);
            int offset = i * h;
            int kmax = std::min(len, req - offset);
            for (int k = 0; k < kmax; ++k) {
                res[offset + k] += cs[i][k];
            }
        }
        return res;
    } else {
        using m1 = ds::montgomery_modint<998244353>;
        using m2 = ds::montgomery_modint<754974721>;
        using m3 = ds::montgomery_modint<469762049>;

        std::vector<m1> a1(siz), b1(siz);
        std::vector<m2> a2(siz), b2(siz);
        std::vector<m3> a3(siz), b3(siz);

        for (int i = 0; i < n; ++i) {
            auto v = a[i].val();
            a1[i] = v;
            a2[i] = v;
            a3[i] = v;
        }
        for (int i = 0; i < m; ++i) {
            auto v = b[i].val();
            b1[i] = v;
            b2[i] = v;
            b3[i] = v;
        }

        ntt(a1); ntt(b1);
        ntt(a2); ntt(b2);
        ntt(a3); ntt(b3);

        for (int i = 0; i < siz; ++i) {
            a1[i] *= b1[i];
            a2[i] *= b2[i];
            a3[i] *= b3[i];
        }
        intt(a1);
        intt(a2);
        intt(a3);

        constexpr unsigned long long p1 = 998244353;
        constexpr unsigned long long p2 = 754974721;
        static constexpr m2 i1 = m2(p1).inv();
        static constexpr m3 i2 = m3(p1 * p2).inv();

        const mint vp1(p1);
        const mint vp12 = vp1 * mint(p2);

        std::vector<mint> res(req);
        for (int i = 0; i < req; ++i) {
            unsigned long long x = a1[i].val();
            unsigned long long y = ((a2[i] - m2(x)) * i1).val();
            unsigned long long z = ((a3[i] - m3(x) - m3(y) * m3(p1)) * i2).val();
            res[i] = mint(x) + mint(y) * vp1 + mint(z) * vp12;
        }
        return res;
    }
}

/**
 * @brief Nhân chập hai dãy số nguyên theo modulo hằng `mod` chỉ định.
 *
 * @tparam mod Modulo NTT sử dụng khi tính tích chập.
 * @tparam Tp Kiểu số nguyên (`std::integral`).
 * @param a Dãy thứ nhất.
 * @param b Dãy thứ hai.
 * @return Dãy kết quả kích thước `a.size() + b.size() - 1` theo modulo `mod`.
 */
template <unsigned long long mod, std::integral Tp>
constexpr std::vector<Tp> convolution(const std::vector<Tp>& a, const std::vector<Tp>& b) {
    int n = static_cast<int>(a.size());
    int m = static_cast<int>(b.size());
    if (n == 0 || m == 0) {
        return {};
    }

    using mint = ds::static_modint<mod>;

    std::vector<mint> a2(n), b2(m);
    for (int i = 0; i < n; ++i) 
        a2[i] = mint(a[i]);
    for (int i = 0; i < m; ++i) 
        b2[i] = mint(b[i]);

    auto c2 = convolution(a2, b2);
    std::vector<Tp> c(c2.size());
    for (std::size_t i = 0; i < c2.size(); ++i) {
        c[i] = static_cast<Tp>(c2[i].val());
    }
    return c;
}

/**
 * @brief Nhân chập hai dãy số nguyên (chính xác bằng CRT 3-modulo, hoặc trực tiếp cho kiểu khác).
 *
 * @tparam Tp Kiểu phần tử (hỗ trợ số nguyên dùng CRT chính xác tới `~3.5e25`, hoặc kiểu số học khác nhân trực tiếp).
 * @param a Dãy thứ nhất.
 * @param b Dãy thứ hai.
 * @return Dãy tích chập kích thước `a.size() + b.size() - 1`.
 * @note Độ phức tạp: `O((N + M) log(N + M))` cho kiểu số nguyên.
 */
template <typename Tp>
    requires (!traits::modint<Tp>)
constexpr std::vector<Tp> convolution(const std::vector<Tp>& a, const std::vector<Tp>& b) {
    if constexpr (std::integral<Tp>) {
        int n = static_cast<int>(a.size());
        int m = static_cast<int>(b.size());
        if (n == 0 || m == 0) {
            return {};
        }
        if (std::min(n, m) <= 60) {
            return internal::convolution_naive(a, b);
        }

        int req = n + m - 1;
        int siz = static_cast<int>(std::bit_ceil(static_cast<unsigned int>(req)));

        using m1 = ds::montgomery_modint<998244353>;
        using m2 = ds::montgomery_modint<754974721>;
        using m3 = ds::montgomery_modint<469762049>;

        std::vector<m1> a1(siz), b1(siz);
        std::vector<m2> a2(siz), b2(siz);
        std::vector<m3> a3(siz), b3(siz);

        for (int i = 0; i < n; ++i) {
            a1[i] = a[i];
            a2[i] = a[i];
            a3[i] = a[i];
        }
        for (int i = 0; i < m; ++i) {
            b1[i] = b[i];
            b2[i] = b[i];
            b3[i] = b[i];
        }

        ntt(a1); ntt(b1);
        ntt(a2); ntt(b2);
        ntt(a3); ntt(b3);

        for (int i = 0; i < siz; ++i) {
            a1[i] *= b1[i];
            a2[i] *= b2[i];
            a3[i] *= b3[i];
        }
        intt(a1);
        intt(a2);
        intt(a3);

        constexpr unsigned long long p1 = 998244353;
        constexpr unsigned long long p2 = 754974721;
        constexpr unsigned long long p3 = 469762049;
        static constexpr m2 i1 = m2(p1).inv();
        static constexpr m3 i2 = m3(p1 * p2).inv();
        constexpr __int128 p12 = static_cast<__int128>(p1) * p2;
        constexpr __int128 p123 = p12 * p3;

        std::vector<Tp> res(req);
        for (int i = 0; i < req; ++i) {
            unsigned long long x = a1[i].val();
            unsigned long long y = ((a2[i] - m2(x)) * i1).val();
            unsigned long long z = ((a3[i] - m3(x) - m3(y) * m3(p1)) * i2).val();
            __int128 val = static_cast<__int128>(x) + static_cast<__int128>(y) * p1 + static_cast<__int128>(z) * p12;
            if constexpr (std::is_signed_v<Tp>) {
                if (val > p123 / 2) val -= p123;
            }
            res[i] = static_cast<Tp>(val);
        }
        return res;
    } else {
        return internal::convolution_naive(a, b);
    }
}

} // namespace math
} // namespace alg
} // namespace cp

#endif // CP_ALG_MATH_POLY_NTT

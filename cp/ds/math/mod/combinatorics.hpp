#include <algorithm>
#include <vector>
#include "montgomery_modint.hpp"

#ifndef CP_DS_MATH_MOD_COMBINATORICS
#define CP_DS_MATH_MOD_COMBINATORICS

namespace cp {
namespace ds {

/**
 * @brief Lớp tiện ích tính toán Tổ hợp (Combinatorics) tổng quát theo C++20.
 *
 * Tự động tối ưu theo kiểu dữ liệu `Tp`:
 * - Nếu `Tp` có phương thức `.inv()` (ví dụ: `static_modint`, `montgomery_modint`, `dynamic_modint`):
 *   tiền xử lý đồng thời bảng `facts` (`i!`), `inv_facts` (`(i!)^-1`) và `invs` (`i^-1`) trong `O(N + log MOD)`
 *   để mọi truy vấn tổ hợp đạt `O(1)`.
 * - Nếu `Tp` không có `.inv()` (ví dụ: `double`, `long double`, `fraction`, `bigint`):
 *   tiền xử lý bảng `facts` và dùng phép chia `/` trực tiếp.
 *
 * @tparam Tp Kiểu dữ liệu giá trị trả về (cần hỗ trợ `Tp(0)`, `Tp(1)`, `+`, `-`, `*`, `/`).
 *
 * @note Đây là lớp thuần tĩnh (không thể khởi tạo đối tượng), gọi trực tiếp qua `combinatorics<Tp>::ten_ham(...)`.
 *
 * ### Ví dụ sử dụng
 * ```cpp
 * using mint = cp::ds::mont998244353;
 * using comb = cp::ds::combinatorics<mint>;
 *
 * comb::init(200000);
 * mint c1 = comb::binom(100000, 50000);      // O(1)
 * mint c2 = comb::binom_large(1e18, 1000);   // O(k) với n lớn, k nhỏ
 * mint cat = comb::catalan(500);             // O(1)
 * ```
 */
template <typename Tp>
class combinatorics {
public:
    using value_type = Tp;

    combinatorics() = delete;

    /**
     * @brief Tiền xử lý bảng giai thừa (và bảng nghịch đảo nếu `Tp` có `.inv()`) đến `n`.
     *
     * Nếu `n <= s` thì hàm không thực hiện gì.
     *
     * @param n Giới hạn lớn nhất cần tiền xử lý (`n >= 0`).
     * @note Độ phức tạp: `O((n - s) + log MOD)` khi có `.inv()`, hoặc `O(n - s)`.
     */
    static void init(int n) {
        if (n <= s) return;

        facts.resize(n + 1);
        for (int i = s + 1; i <= n; ++i) {
            facts[i] = facts[i - 1] * value_type(i);
        }

        if constexpr (has_inv) {
            inv_facts.resize(n + 1);
            invs.resize(n + 1);

            inv_facts[n] = facts[n].inv();
            for (int i = n; i > s + 1; --i) {
                inv_facts[i - 1] = inv_facts[i] * value_type(i);
                invs[i] = inv_facts[i] * facts[i - 1];
            }
            if (n > s) {
                invs[s + 1] = inv_facts[s + 1] * facts[s];
            }
        }

        s = n;
    }

    /**
     * @brief Trả về giai thừa `n!`.
     *
     * Tự động mở rộng bảng tiền xử lý theo chiến lược nhân đôi nếu `n > s`.
     *
     * @param n Số nguyên không âm (`n >= 0`).
     * @return Giá trị `n!`.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type fact(int n) {
        if (n > s) init(std::max(n, s << 1));
        return facts[n];
    }

    /**
     * @brief Trả về nghịch đảo của giai thừa `(n!)^-1`.
     *
     * Tự động dùng bảng cache `O(1)` nếu `Tp` có `.inv()`, ngược lại tính `1 / fact(n)`.
     *
     * @param n Số nguyên không âm (`n >= 0`).
     * @return Giá trị `(n!)^-1`.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type inv_fact(int n) {
        if constexpr (has_inv) {
            if (n > s) init(std::max(n, s << 1));
            return inv_facts[n];
        } else {
            return value_type(1) / fact(n);
        }
    }

    /**
     * @brief Trả về nghịch đảo của `n`: `n^-1`.
     *
     * Tự động dùng bảng cache `O(1)` nếu `Tp` có `.inv()`, ngược lại tính `1 / Tp(n)`.
     *
     * @param n Số nguyên cần lấy nghịch đảo (`n >= 1`, với `n == 0` trả về `0`).
     * @return Giá trị `n^-1`.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type inv(int n) {
        if (n == 0) 
            return value_type(0);
        if constexpr (has_inv) {
            if (n > s) init(std::max(n, s << 1));
            return invs[n];
        } else {
            return value_type(1) / value_type(n);
        }
    }

    /**
     * @brief Tính tổ hợp `C(n, k)`: số cách chọn `k` phần tử từ `n` phần tử (không xét thứ tự).
     *
     * Công thức: `fact(n) * inv_fact(k) * inv_fact(n - k)` (hoặc `fact(n) / (fact(k) * fact(n - k))`).
     *
     * @param n Tổng số phần tử.
     * @param k Số phần tử được chọn.
     * @return Giá trị `C(n, k)`, trả về `0` nếu `k < 0` hoặc `k > n`.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type binom(int n, int k) {
        if (k < 0 || k > n) 
            return value_type(0);
        if constexpr (has_inv) {
            return fact(n) * inv_fact(k) * inv_fact(n - k);
        } else {
            return fact(n) / (fact(k) * fact(n - k));
        }
    }

    /**
     * @brief Tính chỉnh hợp `A(n, k)`: số cách chọn có thứ tự `k` phần tử từ `n` phần tử.
     *
     * @param n Tổng số phần tử.
     * @param k Số phần tử được chọn.
     * @return Giá trị `A(n, k)`, trả về `0` nếu `k < 0` hoặc `k > n`.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type perm(int n, int k) {
        if (k < 0 || k > n) return value_type(0);
        if constexpr (has_inv) {
            return fact(n) * inv_fact(n - k);
        } else {
            return fact(n) / fact(n - k);
        }
    }

    /**
     * @brief Tính tổ hợp `C(n, k)` khi `n` rất lớn (`<= 10^18`) nhưng `k` nhỏ.
     *
     * Công thức: `(n * (n - 1) * ... * (n - k + 1)) * inv_fact(k)`.
     *
     * @param n Tổng số phần tử (`long long`).
     * @param k Số phần tử được chọn.
     * @return Giá trị `C(n, k)`, trả về `0` nếu `k < 0` hoặc `n < k`.
     * @note Độ phức tạp: `O(k)` (tự động dùng `O(1)` nếu `n <= s`).
     */
    static value_type binom_large(long long n, int k) {
        if (k < 0 || n < k) 
            return value_type(0);
        if (k == 0 || k == n) 
            return value_type(1);
        if (n <= s) 
            return binom(static_cast<int>(n), k);

        value_type num(1);
        for (int i = 0; i < k; ++i) {
            num *= value_type(n - i);
        }
        return num * inv_fact(k);
    }

    /**
     * @brief Tính chỉnh hợp / giai thừa giảm `n^{underline{k}}` khi `n` lớn (`<= 10^18`) và `k` nhỏ.
     *
     * @param n Giá trị bắt đầu (`long long`).
     * @param k Số thừa số cần nhân (`k >= 0`).
     * @return Giá trị `n * (n - 1) * ... * (n - k + 1)`, trả về `0` nếu `k < 0` hoặc `n < k`.
     * @note Độ phức tạp: `O(k)`.
     */
    static value_type perm_large(long long n, int k) {
        if (k < 0 || n < k) 
            return value_type(0);
        if (k == 0) 
            return value_type(1);
        if (n <= s) 
            return perm(static_cast<int>(n), k);

        value_type res(1);
        for (int i = 0; i < k; ++i) {
            res *= value_type(n - i);
        }
        return res;
    }

    /**
     * @brief Tính giai thừa tăng (Rising Factorial): `n^{overline{k}} = n(n + 1)...(n + k - 1)`.
     *
     * @param n Giá trị bắt đầu (`long long`).
     * @param k Số thừa số liên tiếp (`k >= 0`).
     * @return Giá trị `n^{overline{k}}`, trả về `0` nếu `k < 0`, `1` nếu `k == 0`.
     * @note Độ phức tạp: `O(k)`.
     */
    static value_type rising_fact(long long n, int k) {
        if (k < 0) 
            return value_type(0);
        if (k == 0) 
            return value_type(1);
        return perm_large(n + k - 1, k);
    }

    /**
     * @brief Tính tổ hợp lặp `H(n, k)` (Stars and Bars): số cách chia `k` phần tử giống nhau vào `n` nhóm phân biệt.
     *
     * @param n Số nhóm (`n >= 0`).
     * @param k Số phần tử giống nhau (`k >= 0`).
     * @return Giá trị `H(n, k) = C(n + k - 1, k)`. Trả về `1` nếu `n == 0 && k == 0`; `0` nếu âm.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type multichoose(int n, int k) {
        if (n < 0 || k < 0) 
            return value_type(0);
        if (n == 0 && k == 0) 
            return value_type(1);
        return binom(n + k - 1, k);
    }

    /**
     * @brief Giải bài toán Ballot: đếm đường đi từ `(0, 0)` đến `(n, m)` luôn thỏa `x >= y`.
     *
     * @param n Số bước sang phải (`n >= m`).
     * @param m Số bước lên trên (`m >= 0`).
     * @return Số đường đi hợp lệ `C(n + m, m) - C(n + m, m - 1)`, trả về `0` nếu `m < 0` hoặc `n < m`.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type ballot(int n, int m) {
        if (m < 0 || n < m) 
            return value_type(0);
        if (m == 0)
            return value_type(1);
        return binom(n + m, m) - binom(n + m, m - 1);
    }

    /**
     * @brief Tính số Catalan thứ `n`: `C_n = C(2n, n) / (n + 1)`.
     *
     * @param n Chỉ số Catalan (`n >= 0`).
     * @return Số Catalan thứ `n`, trả về `0` nếu `n < 0`.
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type catalan(int n) {
        if (n < 0) 
            return value_type(0);
        return ballot(n, n);
    }

    /**
     * @brief Tính số Catalan bậc `k`: hệ số `[x^n] C(x)^k = ballot(n + k - 1, n)`.
     *
     * @param n Tổng số cặp ngoặc / số đỉnh (`n >= 0`).
     * @param k Bậc của chuỗi Catalan (`k >= 0`).
     * @return Hệ số `[x^n] C(x)^k`, trả về `0` nếu tham số âm hoặc (`k == 0 && n > 0`).
     * @note Độ phức tạp: `O(1)` khấu hao.
     */
    static value_type catalan_k(int n, int k) {
        if (n < 0 || k < 0) 
            return value_type(0);
        if (k == 0) 
            return n == 0 ? value_type(1) : value_type(0);
        if (n == 0) 
            return value_type(1);
        return ballot(n + k - 1, n);
    }

private:
    static constexpr bool has_inv = requires(Tp v) { 
        v.inv(); 
    };

    inline static int s = 0;
    inline static std::vector<value_type> facts{value_type(1)};
    inline static std::vector<value_type> inv_facts{value_type(1)};
    inline static std::vector<value_type> invs{value_type(0)};
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_MOD_COMBINATORICS

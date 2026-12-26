#include <algorithm>
#include <cassert>
#include <concepts>
#include <initializer_list>
#include <iostream>
#include <ranges>
#include <string>
#include <type_traits>
#include <vector>

#include "../mod/combinatorics.hpp"
#include "../../../alg/math/arith/builtin/arith.hpp"
#include "../../../alg/math/arith/types/modint.hpp"
#include "../../../alg/math/poly/ntt.hpp"

#ifndef CP_DS_MATH_POLY_POLYNOMIAL
#define CP_DS_MATH_POLY_POLYNOMIAL

namespace cp {
namespace ds {

/**
 * @brief Lớp Đa thức và Chuỗi lũy thừa hình thức (Polynomial / Formal Power Series).
 *
 * Biểu diễn đa thức `P(x) = f[0] + f[1]x + f[2]x^2 + ... + f[d]x^d` với các hệ số
 * lưu trong `std::vector<Tp>` (tự động cắt bỏ các hệ số `0` ở bậc cao nhất).
 * Phép nhân đa thức sử dụng trực tiếp `cp::alg::math::convolution` từ `cp/alg/math/poly/ntt.hpp`.
 *
 * @tparam Tp Kiểu hệ số (ví dụ: `mont998244353`, `mint1000000007`, `long long`, `double`).
 *
 * @note Đa thức `0` được biểu diễn chuẩn tắc là vector rỗng (`empty() == true`, `deg() == -1`, `size() == 0`).
 *       Các thuật toán mở rộng (`taylor_shift`, `eval_multi`, `interpolate`, `lagrange`, `stirling_first`)
 *       được tách riêng thành từng module trong `cp/alg/math/poly/`.
 *
 * ### Ví dụ sử dụng
 * ```cpp
 * using mint = cp::ds::mont998244353;
 * using poly = cp::ds::polynomial<mint>;
 *
 * poly A = {1, 2, 3};              // 1 + 2x + 3x^2
 * poly B = {4, 5};                 // 4 + 5x
 * poly C = A * B;                  // 4 + 13x + 22x^2 + 15x^3
 * poly invA = A.inv(5);            // Nghịch đảo A(x) mod x^5
 * poly expB = (B - poly{4}).exp(5); // exp(5x) mod x^5
 * ```
 */
template <typename Tp>
class polynomial {
public:
    using value_type = Tp;

    /**
     * @brief Khởi tạo đa thức `0` (rỗng, bậc `-1`).
     */
    polynomial() = default;

    /**
     * @brief Khởi tạo đa thức gồm `n` hệ số có giá trị ban đầu `v` (không tự `trim`).
     *
     * Hữu ích khi cần cấp phát sẵn kích thước để nhập dữ liệu bằng `std::cin >> p`
     * hoặc gán từng hệ số.
     *
     * @param n Số lượng hệ số (`n >= 0`).
     * @param v Giá trị khởi tạo mặc định cho mỗi hệ số (mặc định `0`).
     */
    explicit polynomial(int n, const value_type& v = value_type(0))
        : f(std::max(0, n), v) {}

    /**
     * @brief Khởi tạo đa thức từ một `std::vector` có kiểu phần tử chuyển đổi được sang `Tp`.
     *
     * @tparam Up Kiểu phần tử của vector nguồn (`std::convertible_to<Up, value_type>`).
     * @param v Vector hệ số theo thứ tự tăng dần của bậc (`v[i]` là hệ số của `x^i`).
     */
    template <std::convertible_to<value_type> Up>
    polynomial(const std::vector<Up>& v)
        : f(v.begin(), v.end()) { trim(); }

    /**
     * @brief Khởi tạo đa thức bằng cách di chuyển (move) `std::vector<value_type>`.
     *
     * @param v Vector hệ số rvalue (sẽ được tự động cắt `0` ở cuối).
     */
    polynomial(std::vector<value_type>&& v)
        : f(std::move(v)) { trim(); }

    /**
     * @brief Khởi tạo đa thức từ cặp iterator `[first, last)`.
     *
     * @tparam InputIt Kiểu iterator đầu vào.
     * @param first Iterator đầu dãy hệ số.
     * @param last Iterator cuối dãy hệ số.
     */
    template <std::input_iterator InputIt>
    polynomial(InputIt first, InputIt last)
        : f(first, last) { trim(); }

    /**
     * @brief Khởi tạo đa thức từ một range bất kỳ trong C++20 (ví dụ `std::span`, `std::array`, ...).
     *
     * @tparam Range Kiểu range có phần tử chuyển đổi được sang `value_type`.
     * @param r Range chứa các hệ số theo bậc tăng dần.
     */
    template <std::ranges::input_range Range>
        requires std::convertible_to<std::ranges::range_value_t<Range>, value_type> &&
                 (!std::same_as<std::remove_cvref_t<Range>, polynomial>) &&
                 (!std::same_as<std::remove_cvref_t<Range>, std::vector<value_type>>)
    explicit polynomial(const Range& r)
        : f(std::ranges::begin(r), std::ranges::end(r)) { trim(); }

    /**
     * @brief Khởi tạo đa thức từ danh sách khởi tạo `{a_0, a_1, ..., a_d}`.
     *
     * @param v Danh sách hệ số tương ứng `a_0 + a_1*x + ... + a_d*x^d`.
     */
    polynomial(std::initializer_list<value_type> v)
        : f(v) { trim(); }

    /**
     * @brief Số lượng hệ số đang lưu của đa thức.
     *
     * @return `0` nếu là đa thức `0`; ngược lại trả về `deg() + 1`.
     */
    int size() const noexcept {
        return static_cast<int>(f.size());
    }

    /**
     * @brief Kiểm tra đa thức có phải đa thức `0` hay không.
     *
     * @return `true` nếu đa thức bằng `0` (không có hệ số khác `0`), ngược lại `false`.
     */
    bool empty() const noexcept {
        return f.empty();
    }

    /**
     * @brief Bậc của đa thức.
     *
     * @return Bậc cao nhất có hệ số khác `0` (hoặc `size() - 1` nếu chưa `trim`); trả về `-1` nếu là đa thức `0`.
     */
    int deg() const noexcept {
        return size() - 1;
    }

    /**
     * @brief Lấy tham chiếu hằng tới `std::vector<value_type>` chứa các hệ số `[a_0, a_1, ...]`.
     *
     * @return Tham chiếu hằng tới vector hệ số của đa thức.
     */
    const std::vector<value_type>& data() const noexcept {
        return f;
    }

    /**
     * @brief Toán tử ép kiểu sang `std::vector<value_type>`.
     *
     * @return Bản sao vector hệ số.
     */
    operator std::vector<value_type>() const {
        return f;
    }

    /**
     * @brief Truy cập và ghi vào hệ số bậc `i`.
     *
     * Nếu `i >= size()`, đa thức tự động mở rộng và điền `0` đến bậc `i`.
     *
     * @param i Chỉ số bậc (`i >= 0`).
     * @return Tham chiếu tới hệ số `f[i]`.
     */
    value_type& operator[](int i) {
        assert(i >= 0);
        if (i >= size()) {
            f.resize(i + 1, value_type(0));
        }
        return f[i];
    }

    /**
     * @brief Đọc hệ số bậc `i` (an toàn ngoài biên).
     *
     * @param i Chỉ số bậc.
     * @return Hệ số `f[i]` nếu `0 <= i < size()`, ngược lại trả về `0`.
     */
    value_type operator[](int i) const noexcept {
        return (i >= 0 && i < size()) ? f[i] : value_type(0);
    }

    /**
     * @brief Lấy phần dư khi chia cho `x^n` (giữ lại tối đa `n` hệ số đầu tiên `0..n-1`).
     *
     * @param n Số lượng hệ số giữ lại (`n >= 0`).
     * @return Đa thức `P(x) mod x^n` (đã cắt `0` ở cuối).
     */
    polynomial mod_xk(int n) const {
        if (n <= 0 || empty()) 
            return polynomial();
        int take = std::min(size(), n);
        return polynomial(f.begin(), f.begin() + take);
    }

    /**
     * @brief Toán tử cộng một ngôi `+P(x)`.
     *
     * @return Bản sao của đa thức hiện tại.
     */
    polynomial operator+() const {
        return *this;
    }

    /**
     * @brief Toán tử đổi dấu `-P(x)`.
     *
     * @return Đa thức có mọi hệ số bị đổi dấu.
     */
    polynomial operator-() const {
        polynomial res = *this;
        for (auto& val : res.f) {
            val = -val;
        }
        return res;
    }

    /**
     * @brief Cộng dồn đa thức: `P(x) += Q(x)`.
     *
     * @param rhs Đa thức cần cộng thêm.
     * @return Tham chiếu tới `*this`.
     * @note Độ phức tạp: `O(max(|P|, |Q|))`.
     */
    polynomial& operator+=(const polynomial& rhs) {
        if (size() < rhs.size()) 
            f.resize(rhs.size(), value_type(0));
        for (int i = 0; i < rhs.size(); ++i) {
            f[i] += rhs.f[i];
        }
        trim();
        return *this;
    }

    /**
     * @brief Trừ dồn đa thức: `P(x) -= Q(x)`.
     *
     * @param rhs Đa thức cần trừ đi.
     * @return Tham chiếu tới `*this`.
     * @note Độ phức tạp: `O(max(|P|, |Q|))`.
     */
    polynomial& operator-=(const polynomial& rhs) {
        if (size() < rhs.size()) 
            f.resize(rhs.size(), value_type(0));
        for (int i = 0; i < rhs.size(); ++i) {
            f[i] -= rhs.f[i];
        }
        trim();
        return *this;
    }

    /**
     * @brief Nhân đa thức với một hằng số: `P(x) *= c`.
     *
     * @param scalar Giá trị hằng số `c`.
     * @return Tham chiếu tới `*this`.
     * @note Độ phức tạp: `O(N)`.
     */
    polynomial& operator*=(const value_type& scalar) {
        if (scalar == value_type(0)) {
            f.clear();
            return *this;
        }
        for (auto& val : f) {
            val *= scalar;
        }
        trim();
        return *this;
    }

    /**
     * @brief Nhân đa thức bằng NTT / CRT: `P(x) *= Q(x)`.
     *
     * @param rhs Đa thức nhân cùng.
     * @return Tham chiếu tới `*this`.
     * @note Độ phức tạp: `O(N log N)` với `N = |P| + |Q|`.
     */
    polynomial& operator*=(const polynomial& rhs) {
        if (f.empty() || rhs.empty()) {
            f.clear();
        } else {
            f = alg::math::convolution(f, rhs.f);
            trim();
        }
        return *this;
    }

    /**
     * @brief Chia đa thức lấy thương (Euclidean Division): `P(x) = Q(x) * D(x) + R(x)`.
     *
     * Gán `*this` thành thương `Q(x)`. Yêu cầu `rhs` khác đa thức `0` và hệ số bậc cao nhất của `rhs` khả nghịch.
     *
     * @param rhs Đa thức chia (`!rhs.empty()`).
     * @return Tham chiếu tới `*this` (đa thức thương).
     * @note Độ phức tạp: `O(N log N)`.
     */
    polynomial& operator/=(const polynomial& rhs) {
        assert(!rhs.empty());
        if (size() < rhs.size()) {
            f.clear();
            return *this;
        }

        int k = size() - rhs.size() + 1;
        polynomial a(std::vector<value_type>(f.rbegin(), f.rbegin() + k));
        polynomial b(std::vector<value_type>(rhs.f.rbegin(), rhs.f.rend()));

        polynomial q = (a * b.inv(k)).mod_xk(k);
        q.f.resize(k, value_type(0));
        std::ranges::reverse(q.f);
        q.trim();

        f = std::move(q.f);
        return *this;
    }

    /**
     * @brief Chia đa thức lấy dư (Euclidean Remainder): `*this %= rhs`.
     *
     * @param rhs Đa thức chia (`!rhs.empty()`).
     * @return Tham chiếu tới `*this` (đa thức dư có bậc `< rhs.deg()`).
     * @note Độ phức tạp: `O(N log N)`.
     */
    polynomial& operator%=(const polynomial& rhs) {
        assert(!rhs.empty());
        if (size() < rhs.size()) 
            return *this;
        polynomial q = *this / rhs;
        *this -= q * rhs;
        if (size() > rhs.size() - 1) {
            f.resize(std::max(0, rhs.size() - 1));
            trim();
        }
        return *this;
    }

    /**
     * @brief Nhân đa thức với `x^k` (dịch phải các hệ số lên `k` bậc).
     *
     * Nếu `k < 0`, tương đương dịch trái `>> (-k)`.
     *
     * @param k Số bậc cần tăng.
     * @return Đa thức `P(x) * x^k`.
     */
    polynomial operator<<(int k) const {
        if (k < 0) 
            return *this >> (-k);
        if (empty() || k == 0) 
            return *this;

        std::vector<value_type> res(size() + k, value_type(0));
        std::ranges::copy(f, res.begin() + k);
        return polynomial(std::move(res));
    }

    /**
     * @brief Chia nguyên đa thức cho `x^k` (bỏ `k` hệ số bậc thấp nhất).
     *
     * Nếu `k < 0`, tương đương dịch phải `<< (-k)`.
     *
     * @param k Số bậc cần dịch xuống.
     * @return Đa thức `floor(P(x) / x^k)`.
     */
    polynomial operator>>(int k) const {
        if (k < 0) 
            return *this << (-k);
        if (k == 0) 
            return *this;
        if (k >= size()) 
            return polynomial();
        return polynomial(f.begin() + k, f.end());
    }

    /// @brief Cộng hai đa thức: `lhs + rhs`.
    friend polynomial operator+(polynomial lhs, const polynomial& rhs) {
        return lhs += rhs;
    }

    /// @brief Trừ hai đa thức: `lhs - rhs`.
    friend polynomial operator-(polynomial lhs, const polynomial& rhs) {
        return lhs -= rhs;
    }

    /// @brief Nhân hai đa thức: `lhs * rhs`.
    friend polynomial operator*(polynomial lhs, const polynomial& rhs) {
        return lhs *= rhs;
    }

    /// @brief Nhân đa thức với hằng số: `lhs * scalar`.
    friend polynomial operator*(polynomial lhs, const value_type& scalar) {
        return lhs *= scalar;
    }

    /// @brief Nhân hằng số với đa thức: `scalar * rhs`.
    friend polynomial operator*(const value_type& scalar, polynomial rhs) {
        return rhs *= scalar;
    }

    /// @brief Chia lấy thương hai đa thức: `lhs / rhs`.
    friend polynomial operator/(polynomial lhs, const polynomial& rhs) {
        return lhs /= rhs;
    }

    /// @brief Chia lấy dư hai đa thức: `lhs % rhs`.
    friend polynomial operator%(polynomial lhs, const polynomial& rhs) {
        return lhs %= rhs;
    }

    /// @brief So sánh bằng hai đa thức (C++20 tự sinh luôn `!=`).
    friend bool operator==(const polynomial& lhs, const polynomial& rhs) = default;

    /**
     * @brief Đọc `p.size()` hệ số từ luồng nhập `is` theo thứ tự bậc `0 .. size()-1` rồi tự `trim()`.
     */
    friend std::istream& operator>>(std::istream& is, polynomial& p) {
        for (int i = 0; i < p.size(); ++i) is >> p.f[i];
        p.trim();
        return is;
    }

    /**
     * @brief In đa thức ra luồng xuất `os` dưới dạng biểu thức đại số từ bậc cao xuống thấp.
     */
    friend std::ostream& operator<<(std::ostream& os, const polynomial& p) {
        if (p.empty()) {
            return os << '0';
        }

        bool first = true;
        for (int i = p.size() - 1; i >= 0; --i) {
            if (p.f[i] == value_type(0)) {
                continue;
            }

            if (!first) {
                os << " + ";
            }
            os << p.f[i];
            if (i > 0) {
                os << 'x' << (i > 1 ? "^" + std::to_string(i) : "");
            }
            first = false;
        }
        if (first) {
            os << '0';
        }
        return os;
    }

    /**
     * @brief Tính đạo hàm hình thức của đa thức: `P'(x)`.
     *
     * Công thức: `(sum a_i * x^i)' = sum_{i >= 1} (i * a_i) * x^{i-1}`.
     *
     * @return Đa thức đạo hàm `P'(x)` (trả về đa thức `0` nếu `deg() <= 0`).
     * @note Độ phức tạp: `O(N)`.
     */
    polynomial derivative() const {
        if (size() <= 1) {
            return polynomial();
        }

        std::vector<value_type> res(size() - 1);
        for (int i = 1; i < size(); ++i) {
            res[i - 1] = f[i] * value_type(i);
        }
        return polynomial(std::move(res));
    }

    /**
     * @brief Tính nguyên hàm hình thức của đa thức: `∫ P(x) dx` (với hằng số `C = 0`).
     *
     * Tái sử dụng `cp::ds::combinatorics<Tp>::inv(i + 1)` khi `Tp` có `.inv()`,
     * hoặc chia trực tiếp `1 / (i + 1)` cho kiểu thực/phân số.
     *
     * @return Đa thức nguyên hàm `Q(x)` thỏa `Q(0) = 0` và `Q'(x) = P(x)`.
     * @note Độ phức tạp: `O(N)` khấu hao. Yêu cầu `1..size()` khả nghịch trong `Tp`.
     */
    polynomial integral() const {
        if (empty()) {
            return polynomial();
        }

        std::vector<value_type> res(size() + 1, value_type(0));
        for (int i = 0; i < size(); ++i) {
            res[i + 1] = f[i] * combinatorics<value_type>::inv(i + 1);
        }
        return polynomial(std::move(res));
    }

    /**
     * @brief Tính nghịch đảo chuỗi lũy thừa `P(x)^-1 mod x^n` bằng phương pháp Newton.
     *
     * Tìm đa thức `Q(x)` bậc `< n` sao cho `P(x) * Q(x) ≡ 1 (mod x^n)`.
     * Yêu cầu hệ số tự do `P[0] != 0` và khả nghịch.
     *
     * @param n Độ chính xác modulo `x^n` (`n >= 0`).
     * @return Đa thức nghịch đảo `P(x)^-1 mod x^n` (trả về `0` nếu `n <= 0`).
     * @note Độ phức tạp: `O(n log n)`.
     */
    polynomial inv(int n) const {
        if (n <= 0)
            return polynomial();
        assert(!empty() && f[0] != value_type(0));

        polynomial res({alg::math::inv(f[0])});
        for (int m = 1; m < n; m <<= 1) {
            polynomial cur = mod_xk(m * 2);
            polynomial nxt = (res * cur).mod_xk(m * 2);

            for (auto& val : nxt.f) 
                val = -val;
            nxt[0] += value_type(2);
            nxt.trim();

            res = (res * nxt).mod_xk(m * 2);
        }
        return res.mod_xk(n);
    }

    /**
     * @brief Tính logarit tự nhiên hình thức `ln(P(x)) mod x^n`.
     *
     * Công thức: `ln(P(x)) = ∫ (P'(x) * P(x)^-1) dx (mod x^n)`.
     * Yêu cầu hệ số tự do `P[0] == 1`.
     *
     * @param n Độ chính xác modulo `x^n` (`n >= 0`).
     * @return Đa thức `ln(P(x)) mod x^n` (trả về `0` nếu `n <= 0`).
     * @note Độ phức tạp: `O(n log n)`.
     */
    polynomial log(int n) const {
        if (n <= 0) 
            return polynomial();
        assert(!empty() && f[0] == value_type(1));
        if (n == 1) 
            return polynomial();

        polynomial prod = (derivative().mod_xk(n - 1) * inv(n)).mod_xk(n - 1);
        return prod.integral().mod_xk(n);
    }

    /**
     * @brief Tính hàm mũ hình thức `exp(P(x)) mod x^n` bằng phương pháp Newton.
     *
     * Yêu cầu hệ số tự do `P[0] == 0`.
     *
     * @param n Độ chính xác modulo `x^n` (`n >= 0`).
     * @return Đa thức `exp(P(x)) mod x^n` (trả về `0` nếu `n <= 0`; trả về `{1}` nếu `P == 0`).
     * @note Độ phức tạp: `O(n log n)`.
     */
    polynomial exp(int n) const {
        if (n <= 0) 
            return polynomial();
        assert(empty() || f[0] == value_type(0));

        polynomial res({value_type(1)});
        for (int m = 1; m < n; m <<= 1) {
            polynomial cur = mod_xk(m * 2);
            polynomial nxt = -res.log(m * 2);
            nxt[0] += value_type(1);
            nxt += cur;
            res = (res * nxt).mod_xk(m * 2);
        }
        return res.mod_xk(n);
    }

    /**
     * @brief Tính căn bậc hai hình thức `sqrt(P(x)) mod x^n` bằng phương pháp Newton.
     *
     * Tìm `Q(x)` thỏa `Q(x)^2 ≡ P(x) (mod x^n)`.
     * Yêu cầu hệ số tự do `P[0] == 1` (chọn nhánh `Q[0] = 1`).
     *
     * @param n Độ chính xác modulo `x^n` (`n >= 0`).
     * @return Đa thức `sqrt(P(x)) mod x^n` (trả về `0` nếu `n <= 0`).
     * @note Độ phức tạp: `O(n log n)`.
     */
    polynomial sqrt(int n) const {
        if (n <= 0) 
            return polynomial();
        assert(!empty() && f[0] == value_type(1));

        polynomial res({value_type(1)});
        value_type inv2 = combinatorics<value_type>::inv(2);

        for (int m = 1; m < n; m <<= 1) {
            polynomial cur = mod_xk(m * 2);
            res = ((res + cur * res.inv(m * 2)) * inv2).mod_xk(m * 2);
        }
        return res.mod_xk(n);
    }

    /**
     * @brief Tính lũy thừa đa thức `P(x)^k mod x^n`.
     *
     * Hỗ trợ `k >= 0` rất lớn (`long long`), `P[0] != 1` và cả trường hợp `P` có các hệ số `0` ở bậc thấp.
     *
     * @param k Số mũ nguyên không âm (`k >= 0`).
     * @param n Độ chính xác modulo `x^n` (`n >= 0`).
     * @return Đa thức `P(x)^k mod x^n`. Trả về `1` nếu `k == 0 && n > 0`; trả về `0` nếu `n <= 0` hoặc bậc thấp nhất vượt `n`.
     * @note Độ phức tạp: `O(n log n)`.
     */
    polynomial pow(long long k, int n) const {
        assert(k >= 0);
        if (n <= 0) 
            return polynomial();
        if (k == 0) 
            return polynomial({value_type(1)});
        if (k == 1) 
            return mod_xk(n);
        if (empty()) 
            return polynomial();

        int sh = 0;
        while (sh < size() && f[sh] == value_type(0)) 
            ++sh;
        if (sh == size() || sh > (n - 1) / k)
            return polynomial();

        int offset = static_cast<int>(sh * k);
        int m = n - offset;

        value_type scale = f[sh];
        polynomial p = (*this >> sh) * alg::math::inv(scale);
        p = (p.log(m) * value_type(k)).exp(m) * alg::math::pow(scale, k);
        return (p << offset).mod_xk(n);
    }

    /**
     * @brief Tính giá trị đa thức tại một điểm `P(x)` bằng phương pháp Horner.
     *
     * @param x Giá trị điểm cần tính.
     * @return Giá trị `P(x)`.
     * @note Độ phức tạp: `O(N)`.
     */
    value_type eval(const value_type& x) const {
        value_type res = 0;
        for (int i = size() - 1; i >= 0; --i) {
            res = res * x + f[i];
        }
        return res;
    }

private:
    std::vector<value_type> f;

    void trim() {
        while (!f.empty() && f.back() == value_type(0)) {
            f.pop_back();
        }
    }
};

} // namespace ds
} // namespace cp

#endif // CP_DS_MATH_POLY_POLYNOMIAL

#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <initializer_list>
#include <ranges>
#include <string_view>
#include <utility>
#include "hash_base.hpp"

#ifndef CP_DS_STRING_ROLLING_HASH
#define CP_DS_STRING_ROLLING_HASH

namespace cp {
namespace ds {

/// @brief Cấu trúc lưu trữ giá trị hash kèm độ dài của một đoạn/chuỗi (Monoid).
/// @tparam mint Kiểu số học modulo thỏa mãn concept cp::traits::modint.
template <traits::modint mint>
struct basic_hash_t {
    using value_type = mint;

    value_type h;  ///< Giá trị hash modulo MOD.
    long long len; ///< Độ dài của đoạn/chuỗi tương ứng.

    /// @brief Khởi tạo hash rỗng (h = 0, len = 0).
    constexpr basic_hash_t() noexcept : h(0), len(0) {}

    /// @brief Khởi tạo hash_type từ giá trị hash và độ dài cho trước.
    /// @param h Giá trị hash modulo MOD.
    /// @param len Độ dài đoạn (len >= 0).
    constexpr basic_hash_t(value_type h, long long len) noexcept : h(h), len(len) {
        assert(len >= 0);
    }

    /// @brief Lấy giá trị số học modulo thuần túy của hash.
    constexpr value_type val() const noexcept {
        return h;
    }

    /// @brief Lấy độ dài của đoạn/chuỗi.
    constexpr long long size() const noexcept {
        return len;
    }

    /// @brief Kiểm tra đoạn có rỗng hay không (len == 0).
    constexpr bool empty() const noexcept {
        return len == 0;
    }

    /// @brief Ép kiểu tường minh sang value_type (lấy giá trị hash thuần).
    explicit constexpr operator value_type() const noexcept {
        return h;
    }

    /// @brief Nối thêm một đoạn hash khác vào phía sau (*this = *this + rhs).
    basic_hash_t& operator+=(const basic_hash_t& rhs) {
        if (rhs.len == 0) 
            return *this;
        if (len == 0) {
            *this = rhs;
            return *this;
        }
        h = h * hash_base<mint>::pow(rhs.len) + rhs.h;
        len += rhs.len;
        return *this;
    }

    /// @brief Nối hai đoạn hash: lhs + rhs.
    friend basic_hash_t operator+(basic_hash_t lhs, const basic_hash_t& rhs) {
        return lhs += rhs;
    }

    /// @brief Nối thêm một ký tự / số nguyên đơn lẻ vào phía sau.
    template <std::integral Tp>
    basic_hash_t& operator+=(Tp x) {
        h = h * hash_base<mint>::base() + value_type(x);
        ++len;
        return *this;
    }

    /// @brief Nối thêm một ký tự / số nguyên vào phía sau hash: lhs + x.
    template <std::integral Tp>
    friend basic_hash_t operator+(basic_hash_t lhs, Tp x) {
        return lhs += x;
    }

    /// @brief Nối thêm một ký tự / số nguyên vào phía trước hash: x + rhs.
    template <std::integral Tp>
    friend basic_hash_t operator+(Tp x, const basic_hash_t& rhs) {
        hash_base<mint>::base();
        return basic_hash_t(value_type(x), 1) + rhs;
    }

    /// @brief Lặp lại đoạn hash hiện tại k lần trong O(log k).
    /// @param k Số lần lặp (k >= 0).
    basic_hash_t repeat(long long k) const {
        assert(k >= 0);
        if (k == 0 || len == 0) 
            return basic_hash_t{};

        value_type res_h(0);
        value_type cur_h = h;
        value_type p = hash_base<mint>::pow(len);
        long long kk = k;
        while (kk > 0) {
            if (kk & 1) 
                res_h = res_h * p + cur_h;
            kk >>= 1;
            if (kk > 0) {
                cur_h = cur_h * p + cur_h;
                p *= p;
            }
        }
        return basic_hash_t(res_h, len * k);
    }

    /// @brief Lặp lại đoạn hash hiện tại k lần (*this = *this * k).
    basic_hash_t& operator*=(long long k) {
        *this = repeat(k);
        return *this;
    }

    /// @brief Lặp lại đoạn hash k lần: lhs * k.
    friend basic_hash_t operator*(const basic_hash_t& lhs, long long k) {
        return lhs.repeat(k);
    }

    /// @brief Lặp lại đoạn hash k lần: k * rhs.
    friend basic_hash_t operator*(long long k, const basic_hash_t& rhs) {
        return rhs.repeat(k);
    }

    /// @brief So sánh bằng cả độ dài và giá trị hash (tránh đụng độ số 0 ở đầu).
    friend constexpr bool operator==(const basic_hash_t& lhs, const basic_hash_t& rhs) noexcept {
        return lhs.len == rhs.len && lhs.h == rhs.h;
    }

    /// @brief So sánh thứ tự (<, <=, >, >=) theo cặp (len, h) để dùng trong std::set / std::map.
    friend constexpr std::strong_ordering operator<=>(const basic_hash_t& lhs, const basic_hash_t& rhs) noexcept {
        if (auto cmp = lhs.len <=> rhs.len; cmp != 0) 
            return cmp;
        if (lhs.h < rhs.h) 
            return std::strong_ordering::less;
        if (lhs.h > rhs.h) 
            return std::strong_ordering::greater;
        return std::strong_ordering::equal;
    }
};

/// @brief Cấu trúc Rolling Hash 1D hỗ trợ nối đoạn, lặp đoạn, sửa cục bộ và LCP/LCS trong O(log N).
/// @tparam mint Kiểu số học modulo (mặc định: montgomery_modint<(1ULL << 61) - 1>).
template <traits::modint mint = montgomery_modint<(1ULL << 61) - 1>>
class basic_rolling_hash : public hash_base<mint> {
    using base_contex = hash_base<mint>;

public:
    using value_type = mint;
    using hash_type = basic_hash_t<mint>;

    using base_contex::base;
    using base_contex::pow;

    /// @brief Khởi tạo rolling_hash rỗng (độ dài 0).
    basic_rolling_hash() : _n(0), _pref(1, value_type(0)) {}

    /// @brief Khởi tạo rolling_hash từ chuỗi ký tự / std::string_view (không tính ký tự '\0').
    explicit basic_rolling_hash(std::string_view s) {
        init(s);
    }

    /// @brief Khởi tạo rolling_hash từ một dãy bất kỳ (vector, string, views::reverse, ...).
    template <std::ranges::input_range Range>
        requires (!(std::is_array_v<std::remove_cvref_t<Range>> &&
                    std::same_as<std::remove_cv_t<std::remove_extent_t<std::remove_cvref_t<Range>>>, char>))
    explicit basic_rolling_hash(const Range& a) {
        init(a);
    }

    /// @brief Xây dựng lại bảng tiền tố hash từ std::string_view.
    void init(std::string_view s) {
        init<std::string_view>(s);
    }

    /// @brief Xây dựng lại bảng tiền tố hash từ một range bất kỳ trong O(N).
    template <std::ranges::input_range Range>
    void init(const Range& a) {
        value_type b = base();
        if constexpr (std::ranges::sized_range<Range>) {
            _n = static_cast<int>(std::ranges::size(a));
            prepare_pow(_n);
            _pref.resize(_n + 1);
            _pref[0] = value_type(0);
            int idx = 0;
            for (const auto& x : a) {
                _pref[idx + 1] = _pref[idx] * b + value_type(x);
                ++idx;
            }
        } else {
            _pref.assign(1, value_type(0));
            for (const auto& x : a) {
                _pref.push_back(_pref.back() * b + value_type(x));
            }
            _n = static_cast<int>(_pref.size()) - 1;
            prepare_pow(_n);
        }
    }

    /// @brief Xóa toàn bộ dữ liệu về trạng thái rỗng.
    void clear() {
        _n = 0;
        _pref.assign(1, value_type(0));
    }

    /// @brief Thêm một phần tử vào cuối chuỗi/mảng hiện tại trong O(1) amortized.
    template <std::integral Tp>
    void push_back(Tp x) {
        value_type b = base();
        if (_pref.empty()) 
            _pref.push_back(value_type(0));
        ++_n;
        prepare_pow(_n);
        _pref.push_back(_pref.back() * b + value_type(x));
    }

    /// @brief Xóa phần tử cuối cùng trong O(1).
    void pop_back() {
        assert(_n > 0);
        --_n;
        _pref.pop_back();
    }

    /// @brief Độ dài chuỗi/mảng hiện tại.
    int size() const noexcept {
        return _n;
    }

    /// @brief Kiểm tra chuỗi/mảng có rỗng hay không.
    bool empty() const noexcept {
        return _n == 0;
    }

    /// @brief Lấy hash_type của nửa khoảng [l, r) trong O(1).
    /// @param l Chỉ số bắt đầu (0 <= l <= r).
    /// @param r Chỉ số kết thúc (l <= r <= size()).
    hash_type range(int l, int r) const {
        assert(0 <= l && l <= r && r <= _n);
        return hash_type(_pref[r] - _pref[l] * _pow[r - l], r - l);
    }

    /// @brief Cú pháp viết tắt của range(l, r): rh(l, r).
    hash_type operator()(int l, int r) const {
        return range(l, r);
    }

    /// @brief Lấy hash_type của toàn bộ chuỗi [0, size()).
    hash_type all() const {
        return range(0, _n);
    }

    /// @brief Tạo hash_type cho một ký tự / phần tử đơn lẻ x.
    template <std::integral Tp>
    static hash_type single(Tp x) {
        base();
        return hash_type(value_type(x), 1);
    }

    /// @brief Tính nhanh hash_type của chuỗi mà không cần cấp phát mảng tiền tố.
    static hash_type of(std::string_view s) {
        return of<std::string_view>(s);
    }

    /// @brief Tính nhanh hash_type của một range mà không cần cấp phát mảng tiền tố.
    template <std::ranges::input_range Range>
    static hash_type of(const Range& a) {
        value_type b = base();
        value_type h(0);
        long long len = 0;
        for (const auto& x : a) {
            h = h * b + value_type(x);
            ++len;
        }
        return hash_type(h, len);
    }

    /// @brief Nối nhiều đoạn [l, r) liên tiếp trên cùng đối tượng rolling_hash.
    /// @param segs Danh sách các cặp {l, r}, ví dụ: {{l1, r1}, {l2, r2}, {l3, r3}}.
    hash_type concat(std::initializer_list<std::pair<int, int>> segs) const {
        hash_type res;
        for (const auto& [l, r] : segs) {
            res += range(l, r);
        }
        return res;
    }

    /// @brief Nối nhiều đoạn [l, r) từ một container/range chứa các cặp {l, r}.
    template <std::ranges::input_range Segs>
    hash_type concat(const Segs& segs) const {
        hash_type res;
        for (const auto& [l, r] : segs) {
            res += range(l, r);
        }
        return res;
    }

    /// @brief Lấy hash của [l, r) sau khi thay phần tử tại pos thành new_val trong O(1).
    template <std::integral Tp>
    hash_type replace(int l, int r, int pos, Tp new_val) const {
        assert(0 <= l && l <= pos && pos < r && r <= _n);
        return range(l, pos) + single(new_val) + range(pos + 1, r);
    }

    /// @brief Lấy hash của [l, r) sau khi xóa phần tử tại pos trong O(1).
    hash_type erase(int l, int r, int pos) const {
        assert(0 <= l && l <= pos && pos < r && r <= _n);
        return range(l, pos) + range(pos + 1, r);
    }

    /// @brief Lấy hash của [l, r) sau khi chèn val vào ngay trước vị trí pos trong O(1).
    template <std::integral Tp>
    hash_type insert(int l, int r, int pos, Tp val) const {
        assert(0 <= l && l <= pos && pos <= r && r <= _n);
        return range(l, pos) + single(val) + range(pos, r);
    }

    /// @brief Tìm độ dài tiền tố chung dài nhất (LCP) giữa this->[l1, r1) và rhs->[l2, r2) trong O(log N).
    int lcp(const basic_rolling_hash& rhs, int l1, int r1, int l2, int r2) const {
        assert(0 <= l1 && l1 <= r1 && r1 <= _n);
        assert(0 <= l2 && l2 <= r2 && r2 <= rhs._n);
        int lo = 0, hi = std::min(r1 - l1, r2 - l2);
        while (lo < hi) {
            int mid = lo + (hi - lo + 1) / 2;
            if (range(l1, l1 + mid) == rhs.range(l2, l2 + mid)) {
                lo = mid;
            } else {
                hi = mid - 1;
            }
        }
        return lo;
    }

    /// @brief Tìm LCP giữa hậu tố bắt đầu từ i của *this và từ j của rhs.
    int lcp(const basic_rolling_hash& rhs, int i, int j) const {
        return lcp(rhs, i, _n, j, rhs._n);
    }

    /// @brief Tìm LCP giữa hai hậu tố bắt đầu từ i và j trên cùng *this.
    int lcp(int i, int j) const {
        return lcp(*this, i, _n, j, _n);
    }

    /// @brief Tìm độ dài hậu tố chung dài nhất (LCS) giữa this->[l1, r1) và rhs->[l2, r2) trong O(log N).
    int lcs(const basic_rolling_hash& rhs, int l1, int r1, int l2, int r2) const {
        assert(0 <= l1 && l1 <= r1 && r1 <= _n);
        assert(0 <= l2 && l2 <= r2 && r2 <= rhs._n);
        int lo = 0, hi = std::min(r1 - l1, r2 - l2);
        while (lo < hi) {
            int mid = lo + (hi - lo + 1) / 2;
            if (range(r1 - mid, r1) == rhs.range(r2 - mid, r2)) {
                lo = mid;
            } else {
                hi = mid - 1;
            }
        }
        return lo;
    }

    /// @brief Tìm LCS của hai tiền tố [0, i) và [0, j) trên cùng *this.
    int lcs(int i, int j) const {
        return lcs(*this, 0, i, 0, j);
    }

    /// @brief So sánh thứ tự từ điển giữa a1[l1..r1) và a2[l2..r2) trong O(log N).
    /// @return -1 nếu nhỏ hơn, 0 nếu bằng nhau, 1 nếu lớn hơn.
    template <typename Array1, typename Array2>
    static int compare(const basic_rolling_hash& rh1, const Array1& a1, int l1, int r1,
                       const basic_rolling_hash& rh2, const Array2& a2, int l2, int r2) {
        int len = rh1.lcp(rh2, l1, r1, l2, r2);
        if (l1 + len == r1 && l2 + len == r2) 
            return 0;
        if (l1 + len == r1) 
            return -1;
        if (l2 + len == r2) 
            return 1;
        return a1[l1 + len] < a2[l2 + len] ? -1 : 1;
    }

    /// @brief So sánh thứ tự từ điển giữa hai đoạn [l1, r1) và [l2, r2) trên cùng mảng gốc a.
    template <typename Array>
    int compare(const Array& a, int l1, int r1, int l2, int r2) const {
        return compare(*this, a, l1, r1, *this, a, l2, r2);
    }

private:
    using base_contex::_base;
    using base_contex::_pow;
    using base_contex::prepare_pow;

    int _n;
    std::vector<value_type> _pref;
};

/// @brief Rolling Hash mặc định dùng modulo 2^61 - 1.
using rolling_hash = basic_rolling_hash<>;

} // namespace ds
} // namespace cp

namespace std {

template <cp::traits::modint mint>
struct hash<cp::ds::basic_hash_t<mint>> {
    size_t operator()(const cp::ds::basic_hash_t<mint>& x) const noexcept {
        size_t h1 = std::hash<mint>{}(x.h);
        size_t h2 = std::hash<long long>{}(x.len);
        return h1 ^ (h2 * 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
    }
};

} // namespace std

#endif
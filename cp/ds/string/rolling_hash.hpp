#include "../math/algebra/polyhash.hpp"

#ifndef CP_DS_STRING_ROLLING_HASH
#define CP_DS_STRING_ROLLING_HASH

namespace cp {
namespace ds {

/// @brief Cấu trúc Rolling Hash 1D hỗ trợ nối đoạn, lặp đoạn, sửa cục bộ và LCP/LCS trong O(log N).
/// @tparam mint Kiểu số học modulo (mặc định: montgomery_modint<(1ULL << 61) - 1>).
/// @tparam Tag  Tag phân biệt không gian cơ số (mặc định: 0).
template <traits::modint mint = montgomery_modint<(1ULL << 61) - 1>, typename Tag = void>
class basic_rolling_hash {
public:
    using value_type = mint;
    using hash_type = basic_polyhash<mint, Tag>;

    static value_type base() {
        return hash_type::base();
    }

    static value_type pow(long long k) {
        return hash_type::pow(k);
    }

    /// @brief Khởi tạo rolling_hash rỗng (độ dài 0).
    basic_rolling_hash() : _n(0), _pref(1, value_type(0)) {}

    /// @brief Khởi tạo rolling_hash từ chuỗi ký tự / std::string_view (không tính ký tự '\0').
    explicit basic_rolling_hash(std::string_view s) {
        init(s);
    }

    /// @brief Khởi tạo rolling_hash từ một dãy bất kỳ (vector, views::reverse, ...).
    template <std::ranges::input_range Range>
        requires (!std::convertible_to<const Range&, std::string_view>)
    explicit basic_rolling_hash(const Range& a) {
        init(a);
    }

    /// @brief Xây dựng lại bảng tiền tố hash từ std::string_view.
    void init(std::string_view s) {
        init_impl(s);
    }

    /// @brief Xây dựng lại bảng tiền tố hash từ một range bất kỳ trong O(N).
    template <std::ranges::input_range Range>
        requires (!std::convertible_to<const Range&, std::string_view>)
    void init(const Range& a) {
        init_impl(a);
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
        hash_type::prepare_pow(_n);
        _pref.push_back(_pref.back() * b + to_value(x));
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
        const auto& pw = hash_type::pow_table();
        return hash_type::raw(_pref[r] - _pref[l] * pw[r - l], r - l);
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
        return hash_type(x);
    }

    /// @brief Tính nhanh hash_type của chuỗi mà không cần cấp phát mảng tiền tố.
    static hash_type of(std::string_view s) {
        return hash_type::of(s);
    }

    /// @brief Tính nhanh hash_type của một range mà không cần cấp phát mảng tiền tố.
    template <std::ranges::input_range Range>
        requires (!std::convertible_to<const Range&, std::string_view>)
    static hash_type of(const Range& a) {
        return hash_type::of(a);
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
    int _n;
    std::vector<value_type> _pref;

    template <typename Tp>
    static constexpr value_type to_value(const Tp& x) {
        if constexpr (std::same_as<std::remove_cvref_t<Tp>, char>) {
            return value_type(static_cast<unsigned char>(x));
        } else {
            return value_type(x);
        }
    }

    template <typename Range>
    void init_impl(const Range& a) {
        value_type b = base();
        if constexpr (std::ranges::sized_range<Range>) {
            _n = static_cast<int>(std::ranges::size(a));
            hash_type::prepare_pow(_n);
            _pref.resize(static_cast<size_t>(_n) + 1);
            _pref[0] = value_type(0);
            int idx = 0;
            for (const auto& x : a) {
                _pref[idx + 1] = _pref[idx] * b + to_value(x);
                ++idx;
            }
        } else {
            _pref.assign(1, value_type(0));
            for (const auto& x : a) {
                _pref.push_back(_pref.back() * b + to_value(x));
            }
            _n = static_cast<int>(_pref.size()) - 1;
            hash_type::prepare_pow(_n);
        }
    }
};

/// @brief Rolling Hash mặc định dùng modulo 2^61 - 1.
using rolling_hash = basic_rolling_hash<>;

} // namespace ds
} // namespace cp

#endif
#include <compare>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <ranges>
#include <string>
#include <vector>

#include "../../../alg/utils/random.hpp"
#include "../mod/montgomery_modint.hpp"

#ifndef CP_DS_MATH_ALGEGRA_POLYHASH
#define CP_DS_MATH_ALGEGRA_POLYHASH

namespace cp {
namespace ds {

/// @brief Kiểu dữ liệu giá trị hash đa thức (Polynomial Hash) kèm độ dài dãy.
/// @tparam mint Kiểu số học modulo thỏa mãn concept cp::traits::modint.
/// @tparam Tag  Tag phân biệt các không gian base độc lập (dùng cho double/multi hash).
template <traits::modint mint = montgomery_modint<(1ULL << 61) - 1>, typename Tag = void>
class basic_polyhash {
public:
    using value_type = mint;

    // =========================================================================
    // Context quản lý base & bảng lũy thừa (gộp từ hash_base)
    // =========================================================================

    /// @brief Trả về cơ số ngẫu nhiên dùng chung cho toàn bộ đối tượng cùng (mint, Tag).
    /// @return Giá trị cơ số trong khoảng [min_base, MOD - 1].
    static value_type base() {
        if (_base == value_type(0)) {
            const unsigned long long mod = static_cast<unsigned long long>(value_type::mod());
            assert(mod > 1);
            const unsigned long long min_base = mod > 257 ? 256ULL : (mod > 2 ? 2ULL : 1ULL);
            _base = value_type(std::uniform_int_distribution<unsigned long long>(
                min_base,
                mod - 1
            )(alg::random64));
        }
        return _base;
    }

    /// @brief Trả về nghịch đảo modulo của cơ số (base^-1 mod MOD).
    static value_type inv_base() {
        if (_inv_base == value_type(0)) {
            _inv_base = base().inv();
        }
        return _inv_base;
    }

    /// @brief Tính giá trị base^k modulo MOD.
    /// @param k Số mũ không âm (k >= 0).
    /// @return base^k trong O(1) nếu k <= MAX_POW_CACHE (cache tự động), ngược lại O(log k).
    static value_type pow(long long k) {
        assert(k >= 0);
        value_type b = base();
        if (k <= MAX_POW_CACHE) {
            prepare_pow(static_cast<int>(k));
            return _pow[k];
        }
        return b.pow(k);
    }

    /// @brief Tính giá trị base^-k modulo MOD.
    /// @param k Số mũ không âm (k >= 0).
    static value_type inv_pow(long long k) {
        assert(k >= 0);
        value_type ib = inv_base();
        if (k <= MAX_POW_CACHE) {
            prepare_inv_pow(static_cast<int>(k));
            return _inv_pow[k];
        }
        return ib.pow(k);
    }

    /// @brief Tiền tính bảng lũy thừa _pow[0..limit].
    static void prepare_pow(int limit) {
        assert(limit >= 0);
        value_type b = base();
        if (_pow.empty()) {
            _pow.push_back(value_type(1));
        }
        if (static_cast<int>(_pow.size()) <= limit) {
            _pow.reserve(static_cast<size_t>(limit) + 1);
            while (static_cast<int>(_pow.size()) <= limit) {
                _pow.push_back(_pow.back() * b);
            }
        }
    }

    /// @brief Tiền tính bảng lũy thừa nghịch đảo _inv_pow[0..limit].
    static void prepare_inv_pow(int limit) {
        assert(limit >= 0);
        value_type ib = inv_base();
        if (_inv_pow.empty()) {
            _inv_pow.push_back(value_type(1));
        }
        if (static_cast<int>(_inv_pow.size()) <= limit) {
            _inv_pow.reserve(static_cast<size_t>(limit) + 1);
            while (static_cast<int>(_inv_pow.size()) <= limit) {
                _inv_pow.push_back(_inv_pow.back() * ib);
            }
        }
    }

    /// @brief Truy cập trực tiếp bảng _pow đã tiền tính (dành cho rolling_hash).
    static const std::vector<value_type>& pow_table() {
        if (_pow.empty()) {
            prepare_pow(0);
        }
        return _pow;
    }

    constexpr basic_polyhash() noexcept : h(0), len(0) {}

    basic_polyhash(std::nullptr_t) = delete;

    template <std::integral Tp>
    basic_polyhash(Tp x) : h(value_type(x)), len(1) {
        base();
    }

    basic_polyhash(std::string_view s) : h(0), len(static_cast<long long>(s.size())) {
        value_type b = base();
        for (unsigned char c : s) {
            h = h * b + value_type(c);
        }
    }

    basic_polyhash(const std::string& s) : basic_polyhash(std::string_view(s)) {}

    basic_polyhash(const char* s)
        : basic_polyhash((assert(s != nullptr), std::string_view(s))) {}

    template <std::integral Tp>
    basic_polyhash(std::initializer_list<Tp> il)
        : h(0), len(static_cast<long long>(il.size())) {
        value_type b = base();
        for (Tp x : il) {
            h = h * b + value_type(x);
        }
    }

    template <std::ranges::input_range Range>
        requires (!std::same_as<std::remove_cvref_t<Range>, basic_polyhash> &&
                  !std::convertible_to<const Range&, std::string_view>)
    explicit basic_polyhash(const Range& a) : h(0), len(0) {
        value_type b = base();
        for (const auto& x : a) {
            h = h * b + value_type(x);
            ++len;
        }
    }

    /// @brief Khởi tạo trực tiếp từ cặp giá trị (h, len) nội bộ.
    static constexpr basic_polyhash raw(value_type h, long long len) noexcept {
        assert(len >= 0);
        basic_polyhash res;
        res.h = h;
        res.len = len;
        return res;
    }

    static basic_polyhash of(std::string_view s) {
        return basic_polyhash(s);
    }

    template <std::ranges::input_range Range>
        requires (!std::convertible_to<const Range&, std::string_view>)
    static basic_polyhash of(const Range& a) {
        return basic_polyhash(a);
    }

    constexpr value_type val() const noexcept {
        return h;
    }

    constexpr long long size() const noexcept {
        return len;
    }

    constexpr bool empty() const noexcept {
        return len == 0;
    }

    explicit constexpr operator value_type() const noexcept {
        return h;
    }

    basic_polyhash& operator+=(const basic_polyhash& rhs) {
        if (rhs.len == 0)
            return *this;
        if (len == 0) {
            *this = rhs;
            return *this;
        }
        assert(len <= std::numeric_limits<long long>::max() - rhs.len);
        h = h * pow(rhs.len) + rhs.h;
        len += rhs.len;
        return *this;
    }

    template <std::integral Tp>
    basic_polyhash& operator+=(Tp x) {
        assert(len < std::numeric_limits<long long>::max());
        h = h * base() + value_type(x);
        ++len;
        return *this;
    }

    basic_polyhash& operator+=(std::string_view s) {
        value_type b = base();
        long long n = static_cast<long long>(s.size());
        assert(len <= std::numeric_limits<long long>::max() - n);
        for (unsigned char c : s) {
            h = h * b + value_type(c);
        }
        len += n;
        return *this;
    }

    basic_polyhash& operator+=(const std::string& s) {
        return *this += std::string_view(s);
    }

    basic_polyhash& operator+=(const char* s) {
        assert(s != nullptr);
        return *this += std::string_view(s);
    }

    friend basic_polyhash operator+(basic_polyhash lhs, const basic_polyhash& rhs) {
        return lhs += rhs;
    }

    template <std::integral Tp>
    friend basic_polyhash operator+(basic_polyhash lhs, Tp x) {
        return lhs += x;
    }

    template <std::integral Tp>
    friend basic_polyhash operator+(Tp x, const basic_polyhash& rhs) {
        return basic_polyhash(x) + rhs;
    }


    basic_polyhash repeat(long long k) const {
        assert(k >= 0);
        if (k == 0 || len == 0)
            return basic_polyhash{};
        if (k == 1)
            return *this;
        assert(len <= std::numeric_limits<long long>::max() / k);

        value_type p = pow(len);
        value_type res(0);
        value_type a = h;
        long long b = k;

        while (b > 0) {
            if (b & 1)
                res = res * p + a;
            b >>= 1;
            if (b > 0) {
                a = a * p + a;
                p *= p;
            }
        }
        return raw(res, len * k);
    }

    basic_polyhash& operator*=(long long k) {
        *this = repeat(k);
        return *this;
    }

    friend basic_polyhash operator*(const basic_polyhash& lhs, long long k) {
        return lhs.repeat(k);
    }

    friend basic_polyhash operator*(long long k, const basic_polyhash& rhs) {
        return rhs.repeat(k);
    }


    /// @brief Cắt tiền tố có hash `prefix` ra khỏi dãy hiện tại (không cần inv).
    basic_polyhash remove_prefix(const basic_polyhash& prefix) const {
        assert(len >= prefix.len);
        long long new_len = len - prefix.len;
        return raw(h - prefix.h * pow(new_len), new_len);
    }

    /// @brief Cắt hậu tố có hash `suffix` ra khỏi dãy hiện tại (yêu cầu MOD nguyên tố).
    basic_polyhash remove_suffix(const basic_polyhash& suffix) const {
        assert(len >= suffix.len);
        long long new_len = len - suffix.len;
        return raw((h - suffix.h) * inv_pow(suffix.len), new_len);
    }

    friend constexpr bool operator==(const basic_polyhash& lhs, const basic_polyhash& rhs) noexcept {
        return lhs.len == rhs.len && lhs.h == rhs.h;
    }

    /// @brief Thứ tự toàn phần xác định (theo len rồi theo biểu diễn nội bộ của hash)
    ///        chỉ dùng cho std::set / std::map / std::sort, KHÔNG phải thứ tự từ điển.
    friend constexpr std::strong_ordering operator<=>(const basic_polyhash& lhs, const basic_polyhash& rhs) noexcept {
        if (auto cmp = lhs.len <=> rhs.len; cmp != 0)
            return cmp;
        if constexpr (requires { lhs.h.repr(); }) {
            return lhs.h.repr() <=> rhs.h.repr();
        } else {
            if (lhs.h < rhs.h) 
                return std::strong_ordering::less;
            if (lhs.h > rhs.h) 
                return std::strong_ordering::greater;
            return std::strong_ordering::equal;
        }
    }

    friend std::ostream& operator<<(std::ostream& os, const basic_polyhash& x) {
        return os << x.h;
    }

private:
    static constexpr long long MAX_POW_CACHE = 1 << 20;

    value_type h;
    long long len;

    inline static value_type _base{};
    inline static value_type _inv_base{};
    inline static std::vector<value_type> _pow{};
    inline static std::vector<value_type> _inv_pow{};
};

using polyhash = basic_polyhash<>;

} // namespace ds
} // namespace cp

namespace std {

template <cp::traits::modint mint, typename Tag>
struct hash<cp::ds::basic_polyhash<mint, Tag>> {
    size_t operator()(const cp::ds::basic_polyhash<mint, Tag>& x) const noexcept {
        size_t h1 = std::hash<mint>{}(x.val());
        size_t h2 = std::hash<long long>{}(x.size());
        return h1 ^ (h2 * 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
    }
};

} // namespace std

#endif
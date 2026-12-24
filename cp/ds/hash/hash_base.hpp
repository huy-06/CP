#include <vector>
#include "../../alg/utils/random.hpp"
#include "../math/mod/montgomery_modint.hpp"

#ifndef CP_DS_STRING_HASH_BASE
#define CP_DS_STRING_HASH_BASE

namespace cp {
namespace ds {

/// @brief Lớp nền quản lý cơ số (base) và bảng lũy thừa (pow) dùng chung cho từng kiểu mint.
/// @tparam mint Kiểu số học modulo thỏa mãn concept cp::traits::modint.
template <traits::modint mint>
class hash_base {
public:
    using value_type = mint;

    /// @brief Trả về cơ số ngẫu nhiên dùng chung cho toàn bộ các đối tượng cùng kiểu mint.
    /// @return Giá trị cơ số trong khoảng [min_base, MOD - 1].
    static value_type base() {
        if (_base.val() == 0) {
            constexpr unsigned long long min_base = value_type::mod() > 257 ? 256ULL : 2ULL;
            _base = value_type(std::uniform_int_distribution<unsigned long long>(
                min_base,
                value_type::mod() - 1
            )(alg::random64));
        }
        return _base;
    }

    /// @brief Tính giá trị base^k modulo MOD.
    /// @param k Số mũ không âm (k >= 0).
    /// @return base^k trong O(1) nếu đã tiền tính, ngược lại O(log k).
    static value_type pow(long long k) {
        assert(k >= 0);
        value_type b = base();
        if (k < static_cast<long long>(_pow.size())) {
            return _pow[k];
        }
        return b.pow(k);
    }

protected:
    inline static value_type _base = value_type(0);
    inline static std::vector<value_type> _pow = {value_type(1)};

    /// @brief Tiền tính bảng lũy thừa _pow[0..limit].
    static void prepare_pow(int limit) {
        value_type b = base();
        if (_pow.empty()) 
            _pow.push_back(value_type(1));
        if (static_cast<int>(_pow.size()) <= limit) {
            _pow.reserve(limit + 1);
            while (static_cast<int>(_pow.size()) <= limit) {
                _pow.push_back(_pow.back() * b);
            }
        }
    }
};

} // namespace ds
} // namespace cp
#endif
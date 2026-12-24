#include <vector>
#include <algorithm>
#include <bit>
#include <cassert>
#include "../../../traits/monoid.hpp"

#ifndef CP_DS_QUERY_SPARSE_DISJOINT_SPARSE_TABLE
#define CP_DS_QUERY_SPARSE_DISJOINT_SPARSE_TABLE
namespace cp {
namespace ds {

/**
 * @brief Disjoint Sparse Table cho truy vấn `O(1)` trên đoạn tĩnh.
 *
 * Chỉ yêu cầu phép toán **kết hợp** (KHÔNG cần lũy đẳng như Sparse Table / RMQ thường),
 * phù hợp với: cộng, nhân, xor, min, max, gcd, nhân ma trận...
 * KHÔNG hỗ trợ cập nhật (Static range queries).
 *
 * @tparam Info Kiểu Monoid (vd: `cp::ds::monoid::mul<long long>`) HOẶC kiểu phần tử `info`.
 * @tparam fop  (Tùy chọn) Hàm kết hợp `op(a, b)` — nhận `info`, `const info&`, hoặc lambda không capture.
 * @tparam fe   (Tùy chọn) Hàm trả về phần tử đơn vị `e()`.
 *
 * **Ví dụ:**
 * ```cpp
 * cp::ds::disjoint_sparse_table<cp::ds::monoid::min<int>> dst1(data);
 *
 * struct info { int mn; };
 * info op(const info& a, const info& b) { return {std::min(a.mn, b.mn)}; }
 * info e() { return {1e9}; }
 * cp::ds::disjoint_sparse_table<info, op, e> dst2(data);
 * ```
 */
template <
    class Info,
    auto fop = nullptr,
    auto fe = nullptr
>
class disjoint_sparse_table {
public:
    using monoid_type = cp::traits::resolve_monoid_t<Info, fop, fe>;
    using value_type = typename monoid_type::value_type;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return monoid_type::op(a, b);
    }

    static constexpr value_type e() {
        return monoid_type::e();
    }

    disjoint_sparse_table() : n(0) {}

    disjoint_sparse_table(const std::vector<value_type>& data) {
        init(data);
    }

    void init(const std::vector<value_type>& data) {
        n = static_cast<int>(data.size());
        if (n == 0) return;

        int levels = 0;
        while ((1 << levels) < n) levels++;
        
        data_copy = data; 
        table.assign(levels, std::vector<value_type>(n));

        for (int k = 0; k < levels; ++k) {
            int len = 1 << (k + 1);
            int mid_offset = 1 << k;

            for (int start = 0; start < n; start += len) {
                int mid = start + mid_offset;
                if (mid >= n) break;

                value_type cur = data[mid - 1];
                table[k][mid - 1] = cur;
                for (int i = mid - 2; i >= start; --i) {
                    cur = op(data[i], cur);
                    table[k][i] = cur;
                }

                cur = data[mid];
                table[k][mid] = cur;
                int end = std::min(start + len, n);
                for (int i = mid + 1; i < end; ++i) {
                    cur = op(cur, data[i]);
                    table[k][i] = cur;
                }
            }
        }
    }

    /**
     * @brief Truy vấn giá trị tại vị trí `p` (0-indexed) trong O(1).
     * @param p chỉ số phần tử cần lấy (0 <= p < n)
     * @return Giá trị phần tử tại vị trí `p`
     */
    value_type point_query(int p) const {
        assert(0 <= p && p < n);
        return data_copy[p];
    }

    /**
     * @brief Truy vấn đoạn [l, r) - Nửa khoảng mở
     * @param l chỉ số bắt đầu (inclusive)
     * @param r chỉ số kết thúc (exclusive)
     * @return Kết quả gộp đoạn [l, r-1]
     */
    value_type range_query(int l, int r) const {
        assert(0 <= l && l <= r && r <= n);
        
        if (l == r) {
            return e();
        }

        int r_inclusive = r - 1;

        if (l == r_inclusive) {
            return data_copy[l];
        }

        int k = std::bit_width(static_cast<unsigned int>(l ^ r_inclusive)) - 1;
        
        return op(table[k][l], table[k][r_inclusive]);
    }

private:
    int n;
    std::vector<value_type> data_copy;
    std::vector<std::vector<value_type>> table;
};

} // namespace ds
} // namespace cp
#endif
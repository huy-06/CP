#include <vector>
#include <cassert>
#include <type_traits>
#include "../../../traits/algebra.hpp"
#include "../monoid/monoid.hpp"

#ifndef CP_DS_QUERY_FENWICK_TREE
#define CP_DS_QUERY_FENWICK_TREE
namespace cp {
namespace internal {

template <typename Spec, auto fop, auto fe, auto finv, bool only_first =
    cp::traits::is_null_fn_v<decltype(fop)> &&
    cp::traits::is_null_fn_v<decltype(fe)> &&
    cp::traits::is_null_fn_v<decltype(finv)>>
struct resolve_fenwick_monoid;

// Nhánh chỉ truyền 1 tham số: nếu là Monoid thì dùng luôn, không thì tự hiểu là monoid::add<Spec>.
template <typename Spec, auto fop, auto fe, auto finv>
struct resolve_fenwick_monoid<Spec, fop, fe, finv, true> {
    using type = std::conditional_t<
        cp::traits::monoid<Spec>,
        Spec,
        cp::ds::monoid::add<Spec>
    >;
};

// Nhánh truyền hàm rời (Tp, op, e[, inv]): chuyển cho resolve_monoid_t kiểm tra.
template <typename Spec, auto fop, auto fe, auto finv>
struct resolve_fenwick_monoid<Spec, fop, fe, finv, false> {
    using type = cp::traits::resolve_monoid_t<Spec, fop, fe, finv>;
};

template <typename Spec, auto fop, auto fe, auto finv>
using resolve_fenwick_monoid_t = typename resolve_fenwick_monoid<Spec, fop, fe, finv>::type;

} // namespace internal

namespace ds {

/**
 * @brief Cấu trúc dữ liệu Fenwick Tree (Binary Indexed Tree) tổng quát theo Monoid / Group.
 *
 * Ràng buộc đại số:
 * - Bắt buộc là **Monoid giao hoán** (`commutative_monoid`) cho `add` và `prefix_query`.
 * - Để gọi `range_query(l, r)`, `point_query(p)`, `modify(p, val)` thì bắt buộc phải là
 *   **Group** (có hàm nghịch đảo `inv(a)`).
 * - Để gọi `min_left(k)`, `max_right(k)` thì `value_type` cần hỗ trợ `<` và `<=` (và tính đơn điệu).
 *
 * @tparam Spec Kiểu phần tử `Tp` (tự hiểu thành `monoid::add<Tp>`), HOẶC kiểu Monoid/Group
 *               (vd: `monoid::bit_xor<int>`, `monoid::max<long long>`), HOẶC kiểu `Tp` khi truyền hàm rời.
 * @tparam fop   (Tùy chọn) Hàm kết hợp `op(a, b)` — nhận `Tp`, `const Tp&`, hoặc lambda không capture.
 * @tparam fe    (Tùy chọn) Hàm trả về phần tử đơn vị `e()`.
 * @tparam finv  (Tùy chọn) Hàm trả về phần tử nghịch đảo `inv(a)`.
 *
 * @par Ví dụ sử dụng:
 * @code
 * cp::ds::fenwick_tree<long long> bit_sum(n);                    // tự dùng monoid::add<long long>
 * cp::ds::fenwick_tree<cp::ds::monoid::bit_xor<int>> bit_xor(n); // XOR có sẵn inv
 * cp::ds::fenwick_tree<Info, op, e, inv> bit_group(n);           // custom Group
 * cp::ds::fenwick_tree<Info, op, e> bit_pref(n);                 // custom Monoid (chỉ add / prefix_query)
 * @endcode
 */
template <
    typename Spec,
    auto fop = nullptr,
    auto fe = nullptr,
    auto finv = nullptr
>
class fenwick_tree {
public:
    using monoid_type = cp::internal::resolve_fenwick_monoid_t<Spec, fop, fe, finv>;
    using value_type = typename monoid_type::value_type;

    static_assert(cp::traits::commutative_monoid<monoid_type>,
                  "fenwick_tree requires a commutative monoid.");

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return monoid_type::op(a, b);
    }

    static constexpr value_type e() {
        return monoid_type::e();
    }

    static constexpr value_type inv(const value_type& a)
        requires cp::traits::group<monoid_type>
    {
        return monoid_type::inv(a);
    }

    /// @brief Khởi tạo cây rỗng
    fenwick_tree() : n(0) {}

    /// @brief Khởi tạo cây với n phần tử, giá trị mặc định là val (mặc định e())
    explicit fenwick_tree(int n, const value_type& val = e()) {
        init(n, val);
    }

    /// @brief Khởi tạo cây từ mảng vector có sẵn trong O(N)
    template <typename T>
    explicit fenwick_tree(const std::vector<T>& data) {
        init(data);
    }

    /// @brief Cấp phát lại cây với n phần tử có giá trị val trong O(N)
    void init(int n, const value_type& val = e()) {
        this->n = n;
        tree.assign(this->n, val);
        for (int i = 1; i <= this->n; ++i) {
            int j = i + (i & -i);
            if (j <= this->n) {
                tree[j - 1] = op(tree[j - 1], tree[i - 1]);
            }
        }
    }

    /// @brief Xây dựng lại cây từ vector data trong O(N)
    template <typename T>
    void init(const std::vector<T>& data) {
        n = static_cast<int>(data.size());
        tree.assign(n, e());

        for (int i = 0; i < n; ++i) {
            tree[i] = static_cast<value_type>(data[i]);
        }

        for (int i = 1; i <= n; ++i) {
            int j = i + (i & -i);
            if (j <= n) {
                tree[j - 1] = op(tree[j - 1], tree[i - 1]);
            }
        }
    }

    /// @brief Kết hợp thêm giá trị `val` vào vị trí `p` (`a[p] = op(a[p], val)`, 0-indexed)
    void add(int p, const value_type& val) {
        assert(0 <= p && p < n);

        for (int i = p + 1; i <= n; i += i & -i) {
            tree[i - 1] = op(tree[i - 1], val);
        }
    }

    /// @brief Gán lại giá trị `val` cho vị trí `p` (yêu cầu Group có `inv`)
    void modify(int p, const value_type& val)
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= p && p < n);

        value_type cur = point_query(p);
        add(p, op(val, inv(cur)));
    }

    /// @brief Truy vấn tiền tố [0, p) (dùng được cho mọi Monoid giao hoán)
    value_type prefix_query(int p) const {
        assert(0 <= p && p <= n);

        value_type ans = e();
        for (int i = p; i > 0; i -= i & -i) {
            ans = op(ans, tree[i - 1]);
        }

        return ans;
    }

    /// @brief Lấy giá trị tại vị trí `p` (yêu cầu Group có `inv`)
    value_type point_query(int p) const
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= p && p < n);

        return range_query(p, p + 1);
    }

    /// @brief Truy vấn trong nửa khoảng [l, r) (0-indexed, yêu cầu Group có `inv`)
    value_type range_query(int l, int r) const
        requires cp::traits::group<monoid_type>
    {
        assert(0 <= l && l <= r && r <= n);
        if (l == r) return e();

        return op(prefix_query(r), inv(prefix_query(l)));
    }

    /// @brief Tìm vị trí p nhỏ nhất sao cho prefix_query(p) >= k (cần tính đơn điệu)
    int min_left(const value_type& k) const
        requires cp::traits::ordered<value_type>
    {
        if (k <= e()) return 0;

        int p = 1;
        while ((p << 1) <= n) p <<= 1;

        value_type cur = e();
        int x = 0;
        for (int i = p; i > 0; i >>= 1) {
            if (x + i <= n) {
                value_type nxt = op(cur, tree[x + i - 1]);
                if (nxt < k) {
                    cur = nxt;
                    x += i;
                }
            }
        }

        return x;
    }

    /// @brief Tìm vị trí p lớn nhất sao cho prefix_query(p) <= k (cần tính đơn điệu)
    int max_right(const value_type& k) const
        requires cp::traits::ordered<value_type>
    {
        int p = 1;
        while ((p << 1) <= n) p <<= 1;

        value_type cur = e();
        int x = 0;
        for (int i = p; i > 0; i >>= 1) {
            if (x + i <= n) {
                value_type nxt = op(cur, tree[x + i - 1]);
                if (nxt <= k) {
                    cur = nxt;
                    x += i;
                }
            }
        }

        return x;
    }

private:
    int n;
    std::vector<value_type> tree;
};

} // namespace ds
} // namespace cp
#endif
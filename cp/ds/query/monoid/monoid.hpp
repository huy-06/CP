#include <limits>
#include <numeric>
#include "../../../traits/is_modint.hpp"

#ifndef CP_DS_QUERY_MONOID
#define CP_DS_QUERY_MONOID
namespace cp {
namespace ds {
/**
 * @brief Tập các Monoid / Group dựng sẵn dùng cho cấu trúc dữ liệu KHÔNG lazy.
 *
 * Bao gồm: `segment_tree`, `persistent_segment_tree`, `segment_tree_2d`,
 * `implicit_treap`, `disjoint_sparse_table`, `fenwick_tree` (1D/2D/3D).
 *
 * @note Quy ước các cờ tính chất:
 * - `is_commutative`: phép toán giao hoán (`op(a, b) == op(b, a)`). Cần cho Fenwick Tree.
 * - `is_idempotent`: phép toán lũy đẳng (`op(a, a) == a`). Cần cho RMQ / Sparse Table.
 * - Có hàm `inv(a)`: tạo thành Group (nhóm), cho phép `range_query` và `modify` trên Fenwick Tree.
 */
namespace monoid {

/**
 * @brief Monoid / Group phép cộng: `op(a, b) = a + b`, `e() = 0`, `inv(a) = -a`.
 *
 * Dùng được với mọi kiểu có `operator+`, `operator-` (một ngôi) và `Tp(0)`.
 */
template <typename Tp>
struct add {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = false;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a + b;
    }

    static constexpr value_type inv(const value_type& a) {
        return -a;
    }

    static constexpr value_type e() {
        return value_type(0);
    }
};

/// @brief Tên gọi khác của `add<Tp>` để tiện nhớ khi tính tổng.
template <typename Tp>
using sum = add<Tp>;

/**
 * @brief Monoid / Group phép XOR bit: `op(a, b) = a ^ b`, `e() = 0`, `inv(a) = a`.
 *
 * Do `a ^ a == 0` nên XOR tự là nghịch đảo của chính nó, dùng đầy đủ trên Fenwick Tree.
 */
template <typename Tp>
struct bit_xor {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = false;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a ^ b;
    }

    static constexpr value_type inv(const value_type& a) {
        return a;
    }

    static constexpr value_type e() {
        return value_type(0);
    }
};

/**
 * @brief Monoid phép nhân: `op(a, b) = a * b`, `e() = 1`.
 *
 * Nếu `Tp` là `modint` hoặc số thực, có thêm `inv(a)` (chỉ hợp lệ khi `a != 0`).
 * Với số nguyên thường (`int`, `long long`), không có `inv` vì không phải mọi phần tử đều khả nghịch.
 */
template <typename Tp>
struct mul {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = false;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a * b;
    }

    static constexpr value_type e() {
        return value_type(1);
    }

    static constexpr value_type inv(const value_type& a)
        requires (cp::traits::modint<Tp> || std::is_floating_point_v<Tp>)
    {
        if constexpr (cp::traits::modint<Tp>) {
            return a.inv();
        } else {
            return value_type(1) / a;
        }
    }
};

/**
 * @brief Monoid tìm giá trị lớn nhất: `op(a, b) = max(a, b)`, `e() = -inf`.
 *
 * @note Dùng `std::numeric_limits<Tp>::lowest()` để đúng cả với số thực lẫn số nguyên có dấu.
 *       Không có `inv`, nên trên Fenwick Tree chỉ dùng được `add` và `prefix_query`.
 */
template <typename Tp>
struct max {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = true;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a < b ? b : a;
    }

    static constexpr value_type e() {
        return std::numeric_limits<value_type>::lowest();
    }
};

/**
 * @brief Monoid tìm giá trị nhỏ nhất: `op(a, b) = min(a, b)`, `e() = +inf`.
 *
 * @note Không có `inv`, nên trên Fenwick Tree chỉ dùng được `add` và `prefix_query`.
 */
template <typename Tp>
struct min {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = true;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a < b ? a : b;
    }

    static constexpr value_type e() {
        return std::numeric_limits<value_type>::max();
    }
};

/**
 * @brief Monoid ước chung lớn nhất: `op(a, b) = gcd(a, b)`, `e() = 0`.
 *
 * Giao hoán và lũy đẳng (`gcd(a, a) == a`), không có `inv`.
 */
template <typename Tp>
struct gcd {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = true;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return std::gcd(a, b);
    }

    static constexpr value_type e() {
        return value_type(0);
    }
};

/**
 * @brief Monoid phép AND bit: `op(a, b) = a & b`, `e() = ~0` (bật toàn bộ bit).
 *
 * Giao hoán và lũy đẳng, không có `inv`.
 */
template <typename Tp>
struct bit_and {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = true;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a & b;
    }

    static constexpr value_type e() {
        return static_cast<value_type>(~value_type(0));
    }
};

/**
 * @brief Monoid phép OR bit: `op(a, b) = a | b`, `e() = 0`.
 *
 * Giao hoán và lũy đẳng, không có `inv`.
 */
template <typename Tp>
struct bit_or {
    using value_type = Tp;
    static constexpr bool is_commutative = true;
    static constexpr bool is_idempotent = true;

    static constexpr value_type op(const value_type& a, const value_type& b) {
        return a | b;
    }

    static constexpr value_type e() {
        return value_type(0);
    }
};

} // namespace monoid
} // namespace ds
} // namespace cp
#endif

#include <vector>
#include <cassert>
#include <algorithm>
#include <optional>
#include <utility>

#ifndef CP_DS_TREE_DSU_DISJOINT_SET_UNION
#define CP_DS_TREE_DSU_DISJOINT_SET_UNION

namespace cp {
namespace ds {

class disjoint_set_union {
public:
    explicit disjoint_set_union(int n = 0) : n(n), comps(n), f(n, -1) {}

    /**
     * @brief Gộp hai thành phần chứa `a` và `b` (Union by Size).
     * @return `{new_root, old_root}` (`first` là gốc mới, `second` là gốc cũ bị gộp),
     *         hoặc `std::nullopt` nếu `a` và `b` đã chung thành phần.
     * @note Có thể dùng trực tiếp trong `if (d.merge(a, b))` như `bool`.
     */
    std::optional<std::pair<int, int>> merge(int a, int b) {
        assert(0 <= a && a < n);
        assert(0 <= b && b < n);
        a = leader(a);
        b = leader(b);
        if (a == b) 
            return std::nullopt;
        if (-f[a] < -f[b]) 
            std::swap(a, b);
        f[a] += f[b];
        f[b] = a;
        --comps;
        return std::pair{a, b};
    }

    [[nodiscard]] bool same(int a, int b) {
        assert(0 <= a && a < n);
        assert(0 <= b && b < n);
        return leader(a) == leader(b);
    }

    [[nodiscard]] int find(int a) {
        assert(0 <= a && a < n);
        return leader(a);
    }

    [[nodiscard]] int operator[](int a) {
        return find(a);
    }

    [[nodiscard]] int size(int a) {
        assert(0 <= a && a < n);
        return -f[leader(a)];
    }

    [[nodiscard]] int num_components() const noexcept {
        return comps;
    }

    [[nodiscard]] int size() const noexcept {
        return n;
    }

    std::vector<std::vector<int>> groups() {
        std::vector<int> roots(n), group_idx(n, -1);
        std::vector<int> sizes(comps, 0);
        int idx = 0;

        for (int i = 0; i < n; ++i) {
            roots[i] = leader(i);
            if (group_idx[roots[i]] == -1) {
                group_idx[roots[i]] = idx++;
            }
            ++sizes[group_idx[roots[i]]];
        }

        std::vector<std::vector<int>> res(comps);
        for (int i = 0; i < comps; ++i) {
            res[i].reserve(sizes[i]);
        }

        for (int i = 0; i < n; ++i) {
            res[group_idx[roots[i]]].push_back(i);
        }

        return res;
    }

    [[nodiscard]] int leader(int a) {
        if (f[a] < 0) return a;
        return f[a] = leader(f[a]);
    }

private:
    int n = 0;
    int comps = 0;
    std::vector<int> f;
};

} // namespace ds
} // namespace cp

#endif // CP_DS_TREE_DSU_DSU
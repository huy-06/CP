#include <vector>
#include <cassert>
#include <utility>
#include "../../../ds/graph/graph.hpp"

#ifndef CP_ALG_GRAPH_CONN_CONNECTIVITY
#define CP_ALG_GRAPH_CONN_CONNECTIVITY

namespace cp {
namespace alg {

/**
 * @brief Kiểm tra đồ thị VÔ HƯỚNG có liên thông hay không.
 */
template <typename Graph>
[[nodiscard]] bool is_connected(const Graph& g) {
    int n = g.num_vertices();
    if (n <= 1) return true;

    std::vector<bool> vis(n, false);
    std::vector<int> q;
    q.reserve(n);

    vis[0] = true;
    q.push_back(0);

    for (std::size_t i = 0; i < q.size(); ++i) {
        int u = q[i];
        for (int v : g.neighbors(u)) {
            if (!vis[v]) {
                vis[v] = true;
                q.push_back(v);
            }
        }
    }

    return static_cast<int>(q.size()) == n;
}

/**
 * @brief Gán ID thành phần liên thông cho từng đỉnh của đồ thị VÔ HƯỚNG.
 * @return Cặp {số_thành_phần, mảng_comp_id}.
 */
template <typename Graph>
[[nodiscard]] std::pair<int, std::vector<int>> component_ids(const Graph& g) {
    int n = g.num_vertices();
    std::vector<int> comp(n, -1);
    std::vector<int> q;
    q.reserve(n);
    int cnt = 0;

    for (int src = 0; src < n; ++src) {
        if (comp[src] != -1) continue;

        int id = cnt++;
        comp[src] = id;
        q.clear();
        q.push_back(src);

        for (std::size_t i = 0; i < q.size(); ++i) {
            int u = q[i];
            for (int v : g.neighbors(u)) {
                if (comp[v] == -1) {
                    comp[v] = id;
                    q.push_back(v);
                }
            }
        }
    }

    return {cnt, comp};
}

/**
 * @brief Đếm số thành phần liên thông của đồ thị VÔ HƯỚNG.
 */
template <typename Graph>
[[nodiscard]] int count_components(const Graph& g) {
    return component_ids(g).first;
}

/**
 * @brief Trả về danh sách các thành phần liên thông của đồ thị VÔ HƯỚNG.
 */
template <typename Graph>
[[nodiscard]] std::vector<std::vector<int>> connected_components(const Graph& g) {
    int n = g.num_vertices();
    auto [cnt, comp] = component_ids(g);

    std::vector<int> sizes(cnt, 0);
    for (int id : comp) {
        ++sizes[id];
    }

    std::vector<std::vector<int>> groups(cnt);
    for (int i = 0; i < cnt; ++i) {
        groups[i].reserve(sizes[i]);
    }
    for (int u = 0; u < n; ++u) {
        groups[comp[u]].push_back(u);
    }

    return groups;
}

/**
 * @brief Kiểm tra có đường đi từ đỉnh `s` tới đỉnh `t` hay không (hỗ trợ cả có hướng và vô hướng).
 */
template <typename Graph>
[[nodiscard]] bool is_reachable(const Graph& g, int s, int t) {
    int n = g.num_vertices();
    assert(0 <= s && s < n);
    assert(0 <= t && t < n);
    if (s == t) return true;

    std::vector<bool> vis(n, false);
    std::vector<int> q;
    q.reserve(n);

    vis[s] = true;
    q.push_back(s);

    for (std::size_t i = 0; i < q.size(); ++i) {
        int u = q[i];
        for (int v : g.neighbors(u)) {
            if (v == t) return true;
            if (!vis[v]) {
                vis[v] = true;
                q.push_back(v);
            }
        }
    }

    return false;
}

/**
 * @brief Kiểm tra đồ thị VÔ HƯỚNG (mỗi cạnh lưu 2 chiều bằng `add_unedge`) có phải là cây hay không.
 */
template <typename Graph>
[[nodiscard]] bool is_tree(const Graph& g) {
    int n = g.num_vertices();
    return n > 0 && g.num_edges() == 2 * (n - 1) && is_connected(g);
}

} // namespace alg
} // namespace cp

#endif // CP_ALG_GRAPH_CONN_CONNECTIVITY

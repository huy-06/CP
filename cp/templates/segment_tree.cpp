/// @author Thuw🐻
/// @since  17:20:32 28/11/2026
#include <bits/stdc++.h>

struct segment_tree {
    using info = long long;

    info op(const info& a, const info& b) {
        return a + b;
    }

    info e() {
        return 0;
    }

    int n;
    std::vector<info> tree;

    segment_tree() = default;

    segment_tree(int n, info val = {}) {
        init(std::vector<info>(n, val));
    }

    segment_tree(const std::vector<info>& vec) {
        init(vec);
    }

    void init(const std::vector<info>& vec) {
        n = vec.size();
        tree.resize(4 * n);

        auto build = [&](auto&& self, int p, int l, int r) -> void {
            if (l == r) {
                tree[p] = vec[l];
                return;
            }
            int m = (l + r) / 2;
            self(self, 2 * p, l, m);
            self(self, 2 * p + 1, m + 1, r);
            tree[p] = op(tree[2 * p], tree[2 * p + 1]);
        };

        build(build, 1, 0, n - 1);
    }

    void modify(int i, const info& val) {
        auto build = [&](auto&& self, int p, int l, int r) -> void {
            if (l == r) {
                tree[p] = val;
                return;
            }
            int m = (l + r) / 2;
            if (i <= m) {
                self(self, 2 * p, l, m);
            } else {
                self(self, 2 * p + 1, m + 1, r);
            }
            tree[p] = op(tree[2 * p], tree[2 * p + 1]);
        };

        build(build, 1, 0, n - 1);
    }

    info range_query(int ql, int qr) {
        --qr;

        auto build = [&](auto&& self, int p, int l, int r) -> info {
            if (r < ql || qr < l) {
                return e();
            }
            if (ql <= l && r <= qr) {
                return tree[p];
            }
            int m = (l + r) / 2;
            return op(self(self, 2 * p, l, m), self(self, 2 * p + 1, m + 1, r));
        };

        return build(build, 1, 0, n - 1);
    }

    template <class F>
    int max_right(int ql, F&& pred) {
        info acc = e();

        auto build = [&](auto&& self, int p, int l, int r) -> int {
            if (r < ql) {
                return ql - 1;
            }
            if (ql <= l) {
                info nxt = op(acc, tree[p]);
                if (pred(nxt)) {
                    acc = nxt;
                    return r;
                }
                if (l == r) {
                    return l - 1;
                }
            }
            int m = (l + r) / 2;
            int res = self(self, 2 * p, l, m);
            if (res < m) {
                return res;
            }
            return self(self, 2 * p + 1, m + 1, r);
        };

        return build(build, 1, 0, n - 1) + 1;
    }

    template <class F>
    int min_left(int qr, F&& pred) {
        --qr;
        info acc = e();

        auto build = [&](auto&& self, int p, int l, int r) -> int {
            if (l > qr) {
                return qr + 1;
            }
            if (r <= qr) {
                info nxt = op(tree[p], acc);
                if (pred(nxt)) {
                    acc = nxt;
                    return l;
                }
                if (l == r) {
                    return r + 1;
                }
            }
            int m = (l + r) / 2;
            int res = self(self, 2 * p + 1, m + 1, r);
            if (res > m + 1) {
                return res;
            }
            return self(self, 2 * p, l, m);
        };

        return build(build, 1, 0, n - 1);
    }
};

signed main(signed argc, char* argv[]) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, q;
    if (!(std::cin >> n >> q)) return 0;

    std::vector<long long> a(n);
    for (int i = 0; i < n; ++i) {
        std::cin >> a[i];
    }

    segment_tree seg(a);

    while (q--) {
        int type;
        std::cin >> type;
        if (type == 1) {
            int i;
            long long val;
            std::cin >> i >> val;
            seg.modify(i, val);
        } else if (type == 2) {
            int ql, qr;
            std::cin >> ql >> qr;
            std::cout << seg.range_query(ql, qr) << '\n';
        } else if (type == 3) {
            int ql;
            long long k;
            std::cin >> ql >> k;
            std::cout << seg.max_right(ql, [&](long long s) { return s <= k; }) << '\n';
        } else if (type == 4) {
            int qr;
            long long k;
            std::cin >> qr >> k;
            std::cout << seg.min_left(qr, [&](long long s) { return s <= k; }) << '\n';
        }
    }

    return 0;
}
/*
[IN]
5 8
2 0 3 1 4
2 0 5
2 2 2
3 1 3
3 5 0
4 3 3
4 0 0
1 1 5
4 2 0
[OUT]
10
0
3
5
1
0
2
[GEN: templates/gen_segment_tree.cpp 10]
[BRUTE: templates/segment_tree.cpp]
*/
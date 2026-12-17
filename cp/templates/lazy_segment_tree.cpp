#include <bits/stdc++.h>

struct lazy_segment_tree {
    using info = long long;
    using tag  = long long;

    info op(const info& a, const info& b) {
        return a + b;
    }

    info e() {
        return 0;
    }

    info mapping(const tag& f, const info& x, int len) {
        return x + f * len;
    }

    tag composition(const tag& f, const tag& g) {
        return f + g; // f là tag mới đè lên tag cũ g
    }

    tag id() {
        return 0;
    }

    int n;
    std::vector<info> tree;
    std::vector<tag> lazy;

    lazy_segment_tree() = default;

    lazy_segment_tree(int n, info val = {}) {
        init(std::vector<info>(n, val));
    }

    lazy_segment_tree(const std::vector<info>& vec) {
        init(vec);
    }

    void apply(int p, int l, int r, const tag& f) {
        tree[p] = mapping(f, tree[p], r - l + 1);
        if (l != r) {
            lazy[p] = composition(f, lazy[p]);
        }
    }

    void push(int p, int l, int r) {
        if (lazy[p] == id()) return; // Nếu tag là struct không có == thì bỏ dòng này hoặc viết hàm kiểm tra rỗng
        int m = (l + r) / 2;
        apply(2 * p, l, m, lazy[p]);
        apply(2 * p + 1, m + 1, r, lazy[p]);
        lazy[p] = id();
    }

    void init(const std::vector<info>& vec) {
        n = vec.size();
        tree.resize(4 * n);
        lazy.assign(4 * n, id());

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
        auto update = [&](auto&& self, int p, int l, int r) -> void {
            if (l == r) {
                tree[p] = val;
                return;
            }
            push(p, l, r); // <--- Thêm đúng dòng này trước m!
            int m = (l + r) / 2;
            if (i <= m) {
                self(self, 2 * p, l, m);
            } else {
                self(self, 2 * p + 1, m + 1, r);
            }
            tree[p] = op(tree[2 * p], tree[2 * p + 1]);
        };

        update(update, 1, 0, n - 1);
    }

    // Hàm mới: áp dụng tag f lên nửa khoảng [ql, qr)
    void range_apply(int ql, int qr, const tag& f) {
        --qr;

        auto update = [&](auto&& self, int p, int l, int r) -> void {
            if (r < ql || qr < l) {
                return;
            }
            if (ql <= l && r <= qr) {
                apply(p, l, r, f);
                return;
            }
            push(p, l, r); // <--- Thêm đúng dòng này trước m!
            int m = (l + r) / 2;
            self(self, 2 * p, l, m);
            self(self, 2 * p + 1, m + 1, r);
            tree[p] = op(tree[2 * p], tree[2 * p + 1]);
        };

        update(update, 1, 0, n - 1);
    }

    info range_query(int ql, int qr) {
        --qr;

        auto query = [&](auto&& self, int p, int l, int r) -> info {
            if (r < ql || qr < l) {
                return e();
            }
            if (ql <= l && r <= qr) {
                return tree[p];
            }
            push(p, l, r); // <--- Thêm đúng dòng này trước m!
            int m = (l + r) / 2;
            return op(self(self, 2 * p, l, m), self(self, 2 * p + 1, m + 1, r));
        };

        return query(query, 1, 0, n - 1);
    }

    template <class F>
    int max_right(int ql, F&& pred) {
        info acc = e();

        auto walk = [&](auto&& self, int p, int l, int r) -> int {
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
            push(p, l, r); // <--- Thêm đúng dòng này trước m!
            int m = (l + r) / 2;
            int res = self(self, 2 * p, l, m);
            if (res < m) {
                return res;
            }
            return self(self, 2 * p + 1, m + 1, r);
        };

        return walk(walk, 1, 0, n - 1) + 1;
    }

    template <class F>
    int min_left(int qr, F&& pred) {
        --qr;
        info acc = e();

        auto walk = [&](auto&& self, int p, int l, int r) -> int {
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
            push(p, l, r); // <--- Thêm đúng dòng này trước m!
            int m = (l + r) / 2;
            int res = self(self, 2 * p + 1, m + 1, r);
            if (res > m + 1) {
                return res;
            }
            return self(self, 2 * p, l, m);
        };

        return walk(walk, 1, 0, n - 1);
    }
};
#include <bits/stdc++.h>

std::mt19937_64 rng(std::chrono::steady_clock::now().time_since_epoch().count());

long long nint(long long l, long long r) {
    return std::uniform_int_distribution<long long>(l, r)(rng);
}

int main() {
    int profile = nint(0, 4);
    int n, q;

    if (profile == 0) {
        // Test siêu nhỏ: n = 1..1
        n = (nint(1, 3) == 1) ? 1 : nint(2, 10);
        q = nint(50, 150);
    } else if (profile == 1) {
        // Test biên 2^k - 1, 2^k, 2^k + 1
        std::vector<int> sizes = {3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257};
        n = sizes[nint(0, (int)sizes.size() - 1)];
        q = nint(100, 300);
    } else if (profile == 2 || profile == 3) {
        // Test vừa với nhiều pattern dữ liệu hiểm
        n = nint(30, 200);
        q = nint(200, 400);
    } else {
        // Test lớn (cây sâu 10-11 tầng, brute vẫn chạy < 5ms)
        n = nint(500, 1500);
        q = nint(500, 1500);
    }

    auto gen_val = [&]() -> long long {
        if (profile == 2) {
            // 70% số 0 (tạo các cụm 0 dài), 30% gai 10^9
            int r = nint(1, 10);
            if (r <= 7) return 0;
            return nint(900000000, 1000000000);
        }
        int r = nint(1, 10);
        if (r <= 3) return 0;
        if (r <= 8) return nint(1, 30);
        return nint(100000000, 1000000000);
    };

    std::cout << n << " " << q << "\n";
    std::vector<long long> a(n);
    for (int i = 0; i < n; ++i) {
        a[i] = gen_val();
        std::cout << a[i] << (i + 1 == n ? '\n' : ' ');
    }

    // Dồn 1 vùng thành toàn số 0 (trong 25% test) để ép max_right/min_left đi xuyên cụm 0
    if (nint(1, 4) == 1 && n >= 4) {
        int l = nint(0, n - 2), r = nint(l + 1, n);
        // (ghi đè bằng các lệnh modify ở đầu hoặc tạo chuỗi)
        // Ta giữ nguyên a[] để input khớp, sẽ rải modify=0 ở các query đầu
    }

    for (int step = 0; step < q; ++step) {
        int type = nint(1, 4);
        // Ép 20% query đầu có nhiều modify = 0 để tạo cụm 0 động
        if (step < q / 5 && nint(1, 3) == 1) type = 1;

        if (type == 1) {
            int i = nint(0, n - 1);
            long long val = (step < q / 5 && nint(1, 2) == 1) ? 0 : gen_val();
            a[i] = val;
            std::cout << 1 << " " << i << " " << val << "\n";
        } else if (type == 2) {
            int mode = nint(1, 10);
            int ql, qr;
            if (mode == 1) {
                // Đoạn rỗng [x, x)
                ql = qr = nint(0, n);
            } else if (mode == 2) {
                // Cả mảng [0, n)
                ql = 0; qr = n;
            } else if (mode == 3) {
                // Đúng 1 phần tử [x, x + 1)
                ql = nint(0, n - 1);
                qr = ql + 1;
            } else {
                ql = nint(0, n);
                qr = nint(0, n);
                if (ql > qr) std::swap(ql, qr);
            }
            std::cout << 2 << " " << ql << " " << qr << "\n";
        } else if (type == 3) {
            // max_right(ql, k): ql trong [0, n]
            int ql = (nint(1, 15) == 1) ? n : (nint(1, 10) == 1 ? 0 : nint(0, n - 1));
            long long k = 0;
            if (ql < n) {
                int mode = nint(1, 10);
                if (mode == 1) {
                    k = 0;
                } else if (mode == 2) {
                    k = 4e18; // Đảm bảo nuốt hết tới n
                } else {
                    // Tính đúng tổng tới một vị trí đích bất kỳ rồi +/- 1
                    int target = nint(ql, n - 1);
                    long long s = 0;
                    for (int idx = ql; idx <= target; ++idx) s += a[idx];
                    k = std::max(0LL, s + nint(-1, 1));
                }
            } else {
                k = nint(0, 100);
            }
            std::cout << 3 << " " << ql << " " << k << "\n";
        } else {
            // min_left(qr, k): qr trong [0, n]
            int qr = (nint(1, 15) == 1) ? 0 : (nint(1, 10) == 1 ? n : nint(1, n));
            long long k = 0;
            if (qr > 0) {
                int mode = nint(1, 10);
                if (mode == 1) {
                    k = 0;
                } else if (mode == 2) {
                    k = 4e18; // Đảm bảo nuốt hết về 0
                } else {
                    // Tính đúng tổng từ một vị trí đích bất kỳ tới qr - 1 rồi +/- 1
                    int target = nint(0, qr - 1);
                    long long s = 0;
                    for (int idx = target; idx < qr; ++idx) s += a[idx];
                    k = std::max(0LL, s + nint(-1, 1));
                }
            } else {
                k = nint(0, 100);
            }
            std::cout << 4 << " " << qr << " " << k << "\n";
        }
    }

    return 0;
}

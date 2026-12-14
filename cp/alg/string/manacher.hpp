#include <vector>
#include <string>

#ifndef CP_ALG_STRING_MANACHER
#define CP_ALG_STRING_MANACHER
namespace cp {
namespace alg {

/**
 * @brief Tính mảng bán kính xâu đối xứng lẻ (`d1`) và chẵn (`d2`) bằng thuật toán Manacher.
 *
 * Với chuỗi đầu vào @p s có độ dài @p n:
 * - `d1[i]` là bán kính xâu đối xứng độ dài lẻ nhận chỉ số `i` làm tâm (tính cả `s[i]`),
 *   tương ứng đoạn `[i - k + 1, i + k - 1]` với `k = d1[i]` và độ dài `2 * d1[i] - 1`.
 * - `d2[i]` là số cặp ký tự đối xứng quanh tâm chẵn nằm giữa `i - 1` và `i` (`i` là đầu nửa phải),
 *   tương ứng đoạn `[i - k, i + k - 1]` với `k = d2[i]` và độ dài `2 * d2[i]`.
 *
 * @param s Chuỗi ký tự đầu vào cần tìm các xâu con đối xứng.
 * @return Cặp `{d1, d2}` gồm hai `std::vector<int>` kích thước bằng `s.size()`.
 *
 * @note Độ phức tạp thời gian: \f$O(n)\f$, độ phức tạp không gian: \f$O(n)\f$ (không tính chuỗi đầu vào).
 */
std::pair<std::vector<int>, std::vector<int>> manacher(const std::string& s) {
    int n = static_cast<int>(s.size());
    std::vector<int> d1(n), d2(n);

    for (int i = 0, l = 0, r = -1; i < n; ++i) {
        int k = 1;
        if (i <= r) k = std::min(d1[l + r - i], r - i + 1);
        while (0 <= i - k && i + k < n && s[i - k] == s[i + k]) ++k;
        d1[i] = k;
        if (i + k - 1 > r) {
            l = i - k + 1;
            r = i + k - 1;
        }
    }

    for (int i = 0, l = 0, r = -1; i < n; ++i) {
        int k = 0;
        if (i <= r) k = std::min(d2[l + r - i + 1], r - i + 1);
        while (0 <= i - k - 1 && i + k < n && s[i - k - 1] == s[i + k]) ++k;
        d2[i] = k;
        if (i + k - 1 > r) {
            l = i - k;
            r = i + k - 1;
        }
    }

    return {d1, d2};
}

} // namespace alg
} // namespace cp
#endif
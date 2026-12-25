#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <map>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#ifndef CP_DS_STRING_SUFFIX_AUTOMATON
#define CP_DS_STRING_SUFFIX_AUTOMATON
namespace cp {
namespace ds {

/**
 * @brief Cấu trúc dữ liệu Suffix Automaton (hỗ trợ cả Online và Offline).
 *
 * @tparam Tp     Kiểu phần tử/ký tự (mặc định: `char`).
 * @tparam Alpha  Kích thước bảng chữ cái cố định:
 *                - `Alpha > 0`: dùng `std::array` tốc độ O(1) (vd: 26 cho `'a'-'z'`).
 *                - `Alpha == 0`: dùng `std::map` cho bảng chữ cái lớn hoặc dữ liệu Online.
 * @tparam Offset Phần tử nhỏ nhất khi `Alpha > 0` (vd: `'a'`).
 *
 * **Preset hay dùng:**
 * ```cpp
 * cp::ds::lowercase_sam sam("abacaba"); // tối ưu cho 'a'..'z'
 * cp::ds::dynamic_sam<int> sam_int;     // tối ưu cho mảng số / online không cần nén
 * ```
 */
template <typename Tp = char, int Alpha = 0, Tp Offset = Tp{}>
class suffix_automaton {
    static_assert(Alpha >= 0, "Alpha must be >= 0 (0 for dynamic alphabet).");

public:
    using value_type = Tp;
    using sequence_type = std::conditional_t<std::same_as<Tp, char>, std::string, std::vector<Tp>>;

    /// @brief Kết quả tìm xâu con chung dài nhất (Longest Common Substring).
    struct lcs_result {
        int length = 0;      ///< Độ dài xâu con chung dài nhất.
        int start_in_s = -1; ///< Vị trí bắt đầu trong xâu của SAM (0-indexed), -1 nếu rỗng.
        int start_in_t = -1; ///< Vị trí bắt đầu trong xâu đối chiếu (0-indexed), -1 nếu rỗng.
    };

    /// @brief Khởi tạo Suffix Automaton rỗng.
    suffix_automaton() {
        init();
    }

    /// @brief Khởi tạo SAM từ một mảng phần tử có sẵn.
    explicit suffix_automaton(const std::vector<Tp>& data) {
        init(data);
    }

    /// @brief Khởi tạo SAM từ một chuỗi ký tự (`std::string`, `std::string_view`, literal).
    explicit suffix_automaton(std::string_view s) requires std::same_as<Tp, char> {
        init(s);
    }

    /// @brief Đưa SAM về trạng thái rỗng ban đầu.
    void init() {
        states.clear();
        states.emplace_back();
        last_idx = 0;
        total_len = 0;
        distinct_cnt = 0;
        invalidate();
    }

    /// @brief Xây dựng lại SAM từ mảng phần tử `data`.
    void init(const std::vector<Tp>& data) {
        init();
        extend(data);
    }

    /// @brief Xây dựng lại SAM từ chuỗi ký tự `s`.
    void init(std::string_view s) requires std::same_as<Tp, char> {
        init();
        extend(s);
    }

    /// @brief Cấp phát trước bộ nhớ cho xâu có độ dài dự kiến `n`.
    void reserve(int n) {
        assert(n >= 0);
        states.reserve((static_cast<std::size_t>(n) << 1) + 1);
    }

    /// @brief Thêm 1 ký tự/phần tử vào cuối xâu (Online O(1) trung bình), trả về `last()`.
    int extend(const Tp& ch) {
        int cur = static_cast<int>(states.size());

        states.emplace_back();
        states[cur].len = states[last_idx].len + 1;
        states[cur].first_pos = states[cur].len - 1;
        states[cur].is_clone = false;

        int p = last_idx;
        while (p != -1 && get_next(p, ch) == -1) {
            set_next(p, ch, cur);
            p = states[p].link;
        }

        if (p == -1) {
            states[cur].link = 0;
        } else {
            int q = get_next(p, ch);
            if (states[p].len + 1 == states[q].len) {
                states[cur].link = q;
            } else {
                int clone = static_cast<int>(states.size());
                states.emplace_back();
                states[clone].len = states[p].len + 1;
                states[clone].next = states[q].next;
                states[clone].link = states[q].link;
                states[clone].first_pos = states[q].first_pos;
                states[clone].is_clone = true;

                while (p != -1 && get_next(p, ch) == q) {
                    set_next(p, ch, clone);
                    p = states[p].link;
                }
                states[q].link   = clone;
                states[cur].link = clone;
            }
        }

        last_idx = cur;
        ++total_len;
        distinct_cnt += states[cur].len - states[states[cur].link].len;
        invalidate();
        
        return last_idx;
    }

    /// @brief Nối thêm một mảng phần tử vào cuối xâu.
    void extend(const std::vector<Tp>& data) {
        reserve(total_len + static_cast<int>(data.size()));
        for (const auto& ch : data) {
            extend(ch);
        }
    }

    /// @brief Nối thêm một chuỗi ký tự vào cuối xâu.
    void extend(std::string_view s) requires std::same_as<Tp, char> {
        reserve(total_len + static_cast<int>(s.size()));
        for (char ch : s) {
            extend(ch);
        }
    }

    /// @brief Độ dài xâu hiện tại trong SAM.
    int length() const noexcept { 
        return total_len;
    }

    /// @brief Số lượng đỉnh (trạng thái) hiện có trong SAM.
    int size() const noexcept {
        return static_cast<int>(states.size());
    }

    /// @brief Đỉnh gốc (xâu rỗng, luôn là `0`).
    static constexpr int root() noexcept {
        return 0;
    }

    /// @brief Đỉnh đại diện cho toàn bộ xâu hiện tại.
    int last() const noexcept {
        return last_idx;
    }

    /// @brief Số xâu con PHÂN BIỆT (khác rỗng) trong O(1).
    long long distinct_substrings() const noexcept {
        return distinct_cnt;
    }

    /// @brief Tổng số xâu con (tính cả trùng lặp, khác rỗng) trong O(1).
    long long total_substrings() const noexcept {
        return 1LL * total_len * (total_len + 1) / 2;
    }

    /// @brief Kiểm tra `pat` có phải xâu con của xâu hiện tại không.
    bool contains(const std::vector<Tp>& pat) const {
        return find(pat) != -1;
    }

    /// @brief Kiểm tra `pat` có phải xâu con của xâu hiện tại không.
    bool contains(std::string_view pat) const requires std::same_as<Tp, char> {
        return find(pat) != -1;
    }

    /// @brief Đếm số lần xuất hiện của `pat`.
    long long count(const std::vector<Tp>& pat) const {
        return count_by_state(find(pat), pat.empty());
    }

    /// @brief Đếm số lần xuất hiện của `pat`.
    long long count(std::string_view pat) const requires std::same_as<Tp, char> {
        return count_by_state(find(pat), pat.empty());
    }

    /// @brief Vị trí xuất hiện ĐẦU TIÊN (0-indexed) của `pat`, hoặc `-1` nếu không có.
    int first_pos(const std::vector<Tp>& pat) const {
        return first_pos_by_state(find(pat), static_cast<int>(pat.size()));
    }

    /// @brief Vị trí xuất hiện ĐẦU TIÊN (0-indexed) của `pat`, hoặc `-1` nếu không có.
    int first_pos(std::string_view pat) const requires std::same_as<Tp, char> {
        return first_pos_by_state(find(pat), static_cast<int>(pat.size()));
    }

    /// @brief Liệt kê TẤT CẢ vị trí xuất hiện (0-indexed) của `pat`.
    std::vector<int> all_pos(const std::vector<Tp>& pat, bool sorted = true) const {
        return all_pos_by_state(find(pat), static_cast<int>(pat.size()), sorted);
    }

    /// @brief Liệt kê TẤT CẢ vị trí xuất hiện (0-indexed) của `pat`.
    std::vector<int> all_pos(std::string_view pat, bool sorted = true) const
        requires std::same_as<Tp, char> {
        return all_pos_by_state(find(pat), static_cast<int>(pat.size()), sorted);
    }

    /// @brief Tìm xâu con PHÂN BIỆT nhỏ thứ `k` theo thứ tự từ điển (1-indexed).
    sequence_type kth_distinct(long long k) const {
        if (k <= 0 || k > distinct_cnt) {
            return {};
        }

        ensure_dp_distinct();

        sequence_type res;
        int u = 0;

        while (k > 0) {
            bool moved = false;
            for_each_edge(u, [&](const Tp& ch, int v) -> bool {
                if (k <= dp_distinct_cache[v]) {
                    res.push_back(ch);
                    --k;
                    u = v;
                    moved = true;
                    return false;
                }
                k -= dp_distinct_cache[v];
                return true;
            });

            if (!moved) {
                break;
            }
        }
        return res;
    }

    /// @brief Tìm xâu con nhỏ thứ `k` (tính cả trùng lặp) theo thứ tự từ điển (1-indexed).
    sequence_type kth_substring(long long k) const {
        if (k <= 0 || k > total_substrings()) {
            return {};
        }

        ensure_dp_total();

        sequence_type res;
        int u = 0;

        while (k > 0) {
            bool moved = false;
            for_each_edge(u, [&](const Tp& ch, int v) -> bool {
                if (k <= dp_total_cache[v]) {
                    res.push_back(ch);
                    u = v;
                    k = (k <= occ_cache[u]) ? 0 : (k - occ_cache[u]);
                    moved = true;
                    return false;
                }
                k -= dp_total_cache[v];
                return true;
            });

            if (!moved) {
                break;
            }
        }
        return res;
    }

    /// @brief Tìm xâu con chung dài nhất giữa SAM và `other`.
    lcs_result lcs(const std::vector<Tp>& other) const { 
        return lcs_impl(other);
    }

    /// @brief Tìm xâu con chung dài nhất giữa SAM và `other`.
    lcs_result lcs(std::string_view other) const requires std::same_as<Tp, char> {
        return lcs_impl(other);
    }


    /// @brief Tìm ID đỉnh tương ứng với `pat`, trả về `-1` nếu không tồn tại.
    int find(const std::vector<Tp>& pat) const {
        return find_impl(pat);
    }

    /// @brief Tìm ID đỉnh tương ứng với `pat`, trả về `-1` nếu không tồn tại.
    int find(std::string_view pat) const requires std::same_as<Tp, char> {
        return find_impl(pat);
    }

    /// @brief Đỉnh kế tiếp khi đi từ `u` qua ký tự `ch` (`-1` nếu không có cạnh).
    int next(int u, const Tp& ch) const {
        assert(0 <= u && u < size());
        return get_next(u, ch);
    }

    /// @brief Suffix Link của đỉnh `u` (`-1` nếu `u == 0`).
    int link(int u) const {
        assert(0 <= u && u < size());
        return states[u].link;
    }

    /// @brief Độ dài lớn nhất của lớp xâu con tại đỉnh `u`.
    int max_len(int u) const {
        assert(0 <= u && u < size());
        return states[u].len;
    }

    /// @brief Độ dài nhỏ nhất của lớp xâu con tại đỉnh `u`.
    int min_len(int u) const {
        assert(0 <= u && u < size());
        return (u == 0) ? 0 : states[states[u].link].len + 1;
    }

    /// @brief Số lượng xâu con phân biệt mà riêng đỉnh `u` đại diện (`max_len - min_len + 1`).
    int distinct_at(int u) const {
        assert(0 <= u && u < size());
        return (u == 0) ? 0 : states[u].len - states[states[u].link].len;
    }

    /// @brief Số lần xuất hiện (kích thước tập `endpos`) của đỉnh `u`.
    long long occ(int u) const {
        assert(0 <= u && u < size());
        ensure_occ();
        return occ_cache[u];
    }

    /// @brief Vị trí kết thúc ĐẦU TIÊN (0-indexed) của đỉnh `u` trong xâu gốc.
    int end_pos(int u) const {
        assert(0 <= u && u < size());
        return states[u].first_pos;
    }

    /// @brief Kiểm tra đỉnh `u` có phải đỉnh nhân bản (clone) không.
    bool is_clone(int u) const {
        assert(0 <= u && u < size());
        return states[u].is_clone;
    }

    /// @brief Thứ tự Topo của DAG (theo `max_len` tăng dần) trong O(N).
    const std::vector<int>& topo() const {
        ensure_topo();
        return topo_cache;
    }

    /// @brief Danh sách kề của Suffix Link Tree (gốc `0`, hướng `link[u] -> u`).
    const std::vector<std::vector<int>>& tree() const {
        ensure_tree();
        return tree_cache;
    }

    /// @brief Duyệt mọi cạnh `(ch, v)` đi ra từ `u` theo thứ tự từ điển.
    /// Callback `fn(ch, v)` có thể trả về `void` hoặc `bool` (`false` để dừng sớm).
    template <typename F>
    void for_each_edge(int u, F&& fn) const {
        assert(0 <= u && u < size());
        using ret_t = std::invoke_result_t<F, const Tp&, int>;
        if constexpr (Alpha > 0) {
            for (int i = 0; i < Alpha; ++i) {
                if (states[u].next[i] != -1) {
                    Tp ch = static_cast<Tp>(static_cast<int>(Offset) + i);
                    if constexpr (std::is_same_v<ret_t, bool>) {
                        if (!fn(ch, states[u].next[i])) {
                            break;
                        }
                    } else {
                        fn(ch, states[u].next[i]);
                    }
                }
            }
        } else {
            for (const auto& [ch, v] : states[u].next) {
                if constexpr (std::is_same_v<ret_t, bool>) {
                    if (!fn(ch, v)) {
                        break;
                    }
                } else {
                    fn(ch, v);
                }
            }
        }
    }

private:
    using transition_table = std::conditional_t<
        (Alpha > 0),
        std::array<int, (Alpha > 0 ? Alpha : 1)>,
        std::map<Tp, int>
    >;

    struct state {
        int len = 0;
        int link = -1;
        int first_pos = -1;
        bool is_clone = false;
        transition_table next;

        state() {
            if constexpr (Alpha > 0) next.fill(-1);
        }
    };

    std::vector<state> states;
    int last_idx = 0;
    int total_len = 0;
    long long distinct_cnt = 0;

    mutable bool dirty_topo = true;
    mutable bool dirty_occ = true;
    mutable bool dirty_tree = true;
    mutable bool dirty_dp_distinct = true;
    mutable bool dirty_dp_total = true;

    mutable std::vector<int> topo_cache;
    mutable std::vector<long long> occ_cache;
    mutable std::vector<std::vector<int>> tree_cache;
    mutable std::vector<long long> dp_distinct_cache;
    mutable std::vector<long long> dp_total_cache;

    void invalidate() noexcept {
        dirty_topo = dirty_occ = dirty_tree = dirty_dp_distinct = dirty_dp_total = true;
    }

    int get_next(int u, const Tp& ch) const {
        if constexpr (Alpha > 0) {
            int idx = static_cast<int>(ch) - static_cast<int>(Offset);
            return (0 <= idx && idx < Alpha) ? states[u].next[idx] : -1;
        } else {
            auto it = states[u].next.find(ch);
            return (it == states[u].next.end()) ? -1 : it->second;
        }
    }

    void set_next(int u, const Tp& ch, int v) {
        if constexpr (Alpha > 0) {
            int idx = static_cast<int>(ch) - static_cast<int>(Offset);
            assert(0 <= idx && idx < Alpha);
            states[u].next[idx] = v;
        } else {
            states[u].next[ch] = v;
        }
    }

    void ensure_topo() const {
        if (!dirty_topo) {
            return;
        }

        int n = size();

        std::vector<int> cnt(total_len + 1, 0);
        for (const auto& st : states) {
            ++cnt[st.len];
        }
        for (int i = 1; i <= total_len; ++i) {
            cnt[i] += cnt[i - 1];
        }

        topo_cache.resize(n);
        for (int i = n - 1; i >= 0; --i) {
            topo_cache[--cnt[states[i].len]] = i;
        }
        dirty_topo = false;
    }

    void ensure_occ() const {
        if (!dirty_occ) {
            return;
        }

        ensure_topo();

        int n = size();

        occ_cache.assign(n, 0);
        for (int u = 1; u < n; ++u) {
            if (!states[u].is_clone) occ_cache[u] = 1;
        }
        for (int i = n - 1; i >= 1; --i) {
            int u = topo_cache[i];
            occ_cache[states[u].link] += occ_cache[u];
        }
        dirty_occ = false;
    }

    void ensure_tree() const {
        if (!dirty_tree) {
            return;
        }

        int n = size();

        tree_cache.assign(n, {});
        for (int u = 1; u < n; ++u) {
            tree_cache[states[u].link].push_back(u);
        }
        dirty_tree = false;
    }

    void ensure_dp_distinct() const {
        if (!dirty_dp_distinct) {
            return;
        }

        ensure_topo();

        int n = size();

        dp_distinct_cache.assign(n, 1);
        for (int i = n - 1; i >= 0; --i) {
            int u = topo_cache[i];
            for_each_edge(u, [&](const Tp&, int v) {
                dp_distinct_cache[u] += dp_distinct_cache[v];
            });
        }
        dirty_dp_distinct = false;
    }

    void ensure_dp_total() const {
        if (!dirty_dp_total) {
            return;
        }

        ensure_occ();

        int n = size();

        dp_total_cache.assign(n, 0);
        for (int i = n - 1; i >= 0; --i) {
            int u = topo_cache[i];
            dp_total_cache[u] = (u == 0 ? 0 : occ_cache[u]);
            for_each_edge(u, [&](const Tp&, int v) {
                dp_total_cache[u] += dp_total_cache[v];
            });
        }
        dirty_dp_total = false;
    }

    template <typename Seq>
    int find_impl(const Seq& pat) const {
        int u = 0;
        for (const auto& ch : pat) {
            u = get_next(u, static_cast<Tp>(ch));
            if (u == -1) {
                return -1;
            }
        }
        return u;
    }

    long long count_by_state(int u, bool is_empty) const {
        if (is_empty) {
            return static_cast<long long>(total_len) + 1;
        }
        if (u == -1) {
            return 0;
        }
        ensure_occ();
        return occ_cache[u];
    }

    int first_pos_by_state(int u, int pat_len) const {
        if (pat_len == 0) {
            return 0;
        }
        if (u == -1) {
            return -1;
        }
        return states[u].first_pos - pat_len + 1;
    }

    std::vector<int> all_pos_by_state(int u, int pat_len, bool sorted) const {
        if (pat_len == 0) {
            std::vector<int> res(total_len + 1);
            for (int i = 0; i <= total_len; ++i) {
                res[i] = i;
            }
            return res;
        }

        if (u == -1) {
            return {};
        }

        ensure_tree();

        std::vector<int> res, stk{u};
        while (!stk.empty()) {
            int cur = stk.back();
            stk.pop_back();
            if (cur != 0 && !states[cur].is_clone) {
                res.push_back(states[cur].first_pos - pat_len + 1);
            }
            for (int nxt : tree_cache[cur]) {
                stk.push_back(nxt);
            }
        }

        if (sorted) {
            std::sort(res.begin(), res.end());
        }

        return res;
    }

    template <typename Seq>
    lcs_result lcs_impl(const Seq& other) const {
        int u = 0, cur_len = 0;
        lcs_result best{};

        for (int i = 0; i < static_cast<int>(other.size()); ++i) {
            Tp ch = static_cast<Tp>(other[i]);
            while (u != 0 && get_next(u, ch) == -1) {
                u = states[u].link;
                cur_len = states[u].len;
            }

            int nxt = get_next(u, ch);
            if (nxt != -1) {
                u = nxt;
                ++cur_len;
            }
            
            if (cur_len > best.length) {
                best.length = cur_len;
                best.start_in_s = states[u].first_pos - cur_len + 1;
                best.start_in_t = i - cur_len + 1;
            }
        }
        return best;
    }
};

/// @brief SAM tối ưu O(1) cho chuỗi chữ thường `'a'-'z'`.
using lowercase_sam = suffix_automaton<char, 26, 'a'>;

/// @brief SAM tối ưu O(1) cho chuỗi chữ hoa `'A'-'Z'`.
using uppercase_sam = suffix_automaton<char, 26, 'A'>;

/// @brief SAM tối ưu O(1) cho bảng ASCII (0..127).
using ascii_sam = suffix_automaton<char, 128, '\0'>;

/// @brief SAM tổng quát dùng `std::map` cho mảng số hoặc bảng chữ cái lớn (hỗ trợ Online).
template <typename Tp = int>
using dynamic_sam = suffix_automaton<Tp, 0>;

} // namespace ds
} // namespace cp
#endif
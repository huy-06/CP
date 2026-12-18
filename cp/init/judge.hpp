#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <string_view>
#include <vector>

#include "runner_modules/config.hpp"

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#else
    #include <fcntl.h>
    #include <signal.h>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

#ifndef CP_INIT_JUDGE_HPP
#define CP_INIT_JUDGE_HPP

namespace cp {
namespace init {

namespace detail {

struct judge_run_result {
    int exit_code = 0;
    bool is_timeout = false;
    double time_taken = 0.0;
    std::string output;
    std::string error_output;
};

#ifdef _WIN32
inline judge_run_result execute_sol_process(const std::string& exe_path, const std::string& input, double timeout_sec) {
    judge_run_result res;
    char temp_dir[MAX_PATH];
    GetTempPathA(MAX_PATH, temp_dir);
    char in_file[MAX_PATH], out_file[MAX_PATH], err_file[MAX_PATH];
    GetTempFileNameA(temp_dir, "j_in", 0, in_file);
    GetTempFileNameA(temp_dir, "j_out", 0, out_file);
    GetTempFileNameA(temp_dir, "j_err", 0, err_file);

    {
        HANDLE h_in_write = CreateFileA(in_file, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h_in_write != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(h_in_write, input.data(), static_cast<DWORD>(input.size()), &written, NULL);
            CloseHandle(h_in_write);
        }
    }

    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    sa.lpSecurityDescriptor = NULL;

    HANDLE h_in = CreateFileA(in_file, GENERIC_READ, FILE_SHARE_READ, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    HANDLE h_out = CreateFileA(out_file, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    HANDLE h_err = CreateFileA(err_file, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    STARTUPINFOA si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags |= STARTF_USESTDHANDLES;
    si.hStdInput = h_in;
    si.hStdOutput = h_out;
    si.hStdError = h_err;

    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));

    std::string cmd = "\"" + exe_path + "\"";
    std::vector<char> cmd_buf(cmd.begin(), cmd.end());
    cmd_buf.push_back('\0');

    auto start_time = std::chrono::steady_clock::now();
    BOOL success = CreateProcessA(NULL, cmd_buf.data(), NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi);

    CloseHandle(h_in);
    CloseHandle(h_out);
    CloseHandle(h_err);

    if (!success) {
        res.exit_code = -1;
        res.error_output = "failed to start sol process";
        DeleteFileA(in_file); DeleteFileA(out_file); DeleteFileA(err_file);
        return res;
    }

    DWORD timeout_ms = static_cast<DWORD>(timeout_sec * 1000);
    DWORD wait_res = WaitForSingleObject(pi.hProcess, timeout_ms);
    auto end_time = std::chrono::steady_clock::now();
    res.time_taken = std::chrono::duration<double>(end_time - start_time).count();

    if (wait_res == WAIT_TIMEOUT) {
        res.is_timeout = true;
        TerminateProcess(pi.hProcess, 1);
        WaitForSingleObject(pi.hProcess, 1000);
        res.exit_code = 124;
    } else {
        DWORD code = 0;
        GetExitCodeProcess(pi.hProcess, &code);
        res.exit_code = static_cast<int>(code);
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    auto read_tmp = [](const char* path) -> std::string {
        HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (h == INVALID_HANDLE_VALUE) return "";
        DWORD sz = GetFileSize(h, NULL);
        std::string s;
        if (sz > 0 && sz != INVALID_FILE_SIZE) {
            s.resize(sz);
            DWORD read = 0;
            ReadFile(h, s.data(), sz, &read, NULL);
        }
        CloseHandle(h);
        DeleteFileA(path);
        return s;
    };

    DeleteFileA(in_file);
    res.output = read_tmp(out_file);
    res.error_output = read_tmp(err_file);
    return res;
}
#else
inline judge_run_result execute_sol_process(const std::string& exe_path, const std::string& input, double timeout_sec) {
    judge_run_result res;
    char in_tmpl[] = "/tmp/j_in_XXXXXX";
    char out_tmpl[] = "/tmp/j_out_XXXXXX";
    char err_tmpl[] = "/tmp/j_err_XXXXXX";

    int fd_in = mkstemp(in_tmpl);
    int fd_out = mkstemp(out_tmpl);
    int fd_err = mkstemp(err_tmpl);

    if (fd_in < 0 || fd_out < 0 || fd_err < 0) {
        if (fd_in >= 0) { close(fd_in); unlink(in_tmpl); }
        if (fd_out >= 0) { close(fd_out); unlink(out_tmpl); }
        if (fd_err >= 0) { close(fd_err); unlink(err_tmpl); }
        res.exit_code = -1;
        res.error_output = "failed to create temp files";
        return res;
    }

    if (!input.empty()) {
        (void)!write(fd_in, input.data(), input.size());
    }
    lseek(fd_in, 0, SEEK_SET);

    auto start_time = std::chrono::steady_clock::now();
    pid_t pid = fork();
    if (pid < 0) {
        res.exit_code = -1;
        res.error_output = "fork failed";
        close(fd_in); close(fd_out); close(fd_err);
        unlink(in_tmpl); unlink(out_tmpl); unlink(err_tmpl);
        return res;
    }

    if (pid == 0) {
        dup2(fd_in, STDIN_FILENO);
        dup2(fd_out, STDOUT_FILENO);
        dup2(fd_err, STDERR_FILENO);
        close(fd_in); close(fd_out); close(fd_err);
        execl(exe_path.c_str(), exe_path.c_str(), static_cast<char*>(NULL));
        _exit(127);
    }

    close(fd_in);
    close(fd_out);
    close(fd_err);

    int status = 0;
    int timeout_ms = static_cast<int>(timeout_sec * 1000);
    int elapsed_ms = 0;
    bool done = false;

    while (elapsed_ms < timeout_ms) {
        pid_t r = waitpid(pid, &status, WNOHANG);
        if (r == pid) {
            done = true;
            break;
        }
        usleep(1000);
        elapsed_ms += 1;
    }

    auto end_time = std::chrono::steady_clock::now();
    res.time_taken = std::chrono::duration<double>(end_time - start_time).count();

    if (!done) {
        res.is_timeout = true;
        kill(pid, SIGKILL);
        waitpid(pid, &status, 0);
        res.exit_code = 124;
    } else {
        if (WIFEXITED(status)) {
            res.exit_code = WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
            res.exit_code = 128 + WTERMSIG(status);
        }
    }

    auto read_tmp = [](const char* path) -> std::string {
        int fd = open(path, O_RDONLY);
        if (fd < 0) { unlink(path); return ""; }
        std::string s;
        char buf[4096];
        ssize_t n = 0;
        while ((n = read(fd, buf, sizeof(buf))) > 0) {
            s.append(buf, n);
        }
        close(fd);
        unlink(path);
        return s;
    };

    unlink(in_tmpl);
    res.output = read_tmp(out_tmpl);
    res.error_output = read_tmp(err_tmpl);
    return res;
}
#endif

} // namespace detail

/**
 * @brief Lớp hỗ trợ viết Checker và Custom Judge đồng bộ với std::cin / std::cout.
 *
 * Dùng `using judge = cp::init::judge;` rồi gọi trực tiếp qua `judge::...`.
 * - Trong Checker: không cần `argc, argv`; `std::cin` mặc định trỏ vào `out`
 *   (hoặc cấu hình `checker_default_stream` trong `config.hpp`), có thể chuyển bằng
 *   `judge::use_in()`, `judge::use_out()`, `judge::use_ans()` hoặc đọc thẳng qua
 *   `judge::in`, `judge::out`, `judge::ans`.
 * - Trong Judge: ghi input bằng `std::cout << ...` (hoặc `judge::io << ...`),
 *   gọi `judge::run()`, sau đó đọc output của solution bằng `std::cin >> ...`
 *   (hoặc `judge::io >> ...`). Nếu gọi `judge::run()` tiếp mà chưa ghi input mới,
 *   output của lần chạy trước sẽ tự động được làm input cho lần chạy kế tiếp.
 */
class judge {
public:
    using run_result = detail::judge_run_result;

    // Streams dành cho Checker mode
    inline static std::ifstream in;
    inline static std::ifstream out;
    inline static std::ifstream ans;

    // Proxy cho phép dùng judge::io << ... / judge::io >> ... tách biệt khi cần
    class io_proxy {
    public:
        template <typename Tp>
        io_proxy& operator<<(const Tp& val) {
            state().input_buf << val;
            return *this;
        }

        io_proxy& operator<<(std::ostream& (*manip)(std::ostream&)) {
            state().input_buf << manip;
            return *this;
        }

        template <typename Tp>
        io_proxy& operator>>(Tp& val) {
            current_read_stream() >> val;
            return *this;
        }

        explicit operator bool() const noexcept {
            return static_cast<bool>(current_read_stream());
        }
    };

    inline static io_proxy io{};

    // Khởi tạo thủ công khi chạy Checker ngoài Runner (tương thích argv[1..3])
    static void init(int argc, char* argv[]) {
        auto& s = state();
        s.mode = mode_t::checker;
        save_orig_stdio();
        if (argc > 1 && argv[1]) open_stream(in, argv[1]);
        if (argc > 2 && argv[2]) open_stream(out, argv[2]);
        if (argc > 3 && argv[3]) open_stream(ans, argv[3]);
        if (runner::config::judge_auto_stdio) {
            apply_default_checker_stream();
        }
    }

    // Chuyển hướng std::cin trong Checker mode
    static void use_in() { switch_cin(in); }
    static void use_out() { switch_cin(out); }
    static void use_ans() { switch_cin(ans); }

    static void rewind_in() { rewind_stream(in); }
    static void rewind_out() { rewind_stream(out); }
    static void rewind_ans() { rewind_stream(ans); }

    static void reset_stdio() {
        auto& s = state();
        if (s.orig_cin_buf) {
            std::cin.rdbuf(s.orig_cin_buf);
            std::cin.clear();
        }
        if (s.orig_cout_buf) {
            std::cout.rdbuf(s.orig_cout_buf);
            std::cout.clear();
        }
    }

    // Kiểm tra luồng đọc hiện tại (hoặc stream chỉ định) đã hết token chưa
    static bool eof(std::istream& is) {
        is >> std::ws;
        return is.eof();
    }

    static bool eof() {
        return eof(current_read_stream());
    }

    // Đẩy thủ công output lần chạy trước vào input buffer để nối thêm dữ liệu
    static void pipe() {
        auto& s = state();
        if (s.has_last_out) {
            s.input_buf.clear();
            s.input_buf << s.last_out;
        }
    }

    // Chạy solution với input thu từ std::cout / judge::io, hoặc auto-pipe output cũ
    static run_result call(double timeout = -1.0, bool auto_check = true) {
        auto& s = state();
        std::string input = s.input_buf.str();
        s.input_buf.str("");
        s.input_buf.clear();

        if (input.empty() && s.has_last_out) {
            input = s.last_out;
        }
        return call(input, timeout, auto_check);
    }

    // Chạy solution với chuỗi input chỉ định trực tiếp
    static run_result call(const std::string& input, double timeout = -1.0, bool auto_check = true) {
        auto& s = state();
        std::string sol_exe = get_env_str("CP_SOL_EXE");
        if (sol_exe.empty()) {
            restore_stdio();
            std::cerr << "judge error: solution executable path not specified (CP_SOL_EXE not set)\n";
            std::exit(2);
        }

        s.last_in = input;
        save_to_env_file("CP_JUDGE_LAST_IN", s.last_in);

        double t = (timeout > 0.0) ? timeout : get_default_timeout();
        run_result res = detail::execute_sol_process(sol_exe, input, t);
        s.total_sol_time += res.time_taken;
        s.last_out = res.output;
        s.has_last_out = true;
        save_to_env_file("CP_JUDGE_LAST_OUT", s.last_out);
        append_judge_log_entry(input, res.output);

        s.output_stream.str(s.last_out);
        s.output_stream.clear();
        if (s.stdio_enabled && s.mode == mode_t::judge) {
            std::cin.rdbuf(s.output_stream.rdbuf());
            std::cin.clear();
        }

        if (!res.error_output.empty()) {
            std::cerr << res.error_output << (res.error_output.back() == '\n' ? "" : "\n");
        }

        if (auto_check) {
            if (res.is_timeout) {
                tle();
            }
            if (res.exit_code != 0) {
                rte();
            }
        }
        return res;
    }

    static std::string run() {
        return call(-1.0, true).output;
    }

    static std::string run(double timeout) {
        return call(timeout, true).output;
    }

    static std::string run(const std::string& input, double timeout = -1.0) {
        return call(input, timeout, true).output;
    }

    static int test_id() {
        std::string s = get_env_str("CP_TEST_NUM");
        if (s.empty()) return 1;
        try {
            return std::stoi(s);
        } catch (...) {
            return 1;
        }
    }

    static double total_time() noexcept {
        return state().total_sol_time;
    }

    static const std::string& last_input() noexcept {
        return state().last_in;
    }

    static const std::string& last_output() noexcept {
        return state().last_out;
    }

    // Kết thúc chấm: AC (0), WA (1), RTE (2), TLE (3)
    [[noreturn]] static void ac(std::string_view msg = "") {
        reset_stdio();
        if (!msg.empty()) std::cout << msg << "\n";
        std::exit(0);
    }

    [[noreturn]] static void wa(std::string_view msg = "") {
        reset_stdio();
        if (!msg.empty()) std::cout << msg << "\n";
        std::exit(1);
    }

    [[noreturn]] static void rte(std::string_view msg = "") {
        reset_stdio();
        if (!msg.empty()) std::cerr << msg << "\n";
        std::exit(2);
    }

    [[noreturn]] static void tle(std::string_view msg = "") {
        reset_stdio();
        if (!msg.empty()) std::cerr << msg << "\n";
        std::exit(3);
    }

    // Giữ tương thích tên đầy đủ
    [[noreturn]] static void accept(std::string_view msg = "") { ac(msg); }
    [[noreturn]] static void wrong_answer(std::string_view msg = "") { wa(msg); }
    [[noreturn]] static void runtime_error(std::string_view msg = "") { rte(msg); }
    [[noreturn]] static void time_limit_exceeded(std::string_view msg = "") { tle(msg); }

    // Kiểm tra điều kiện hợp lệ (nếu sai -> WA)
    static void ensure(bool ok_cond, std::string_view wa_msg = "") {
        if (!ok_cond) {
            wa(wa_msg);
        }
    }

    // Kiểm tra điều kiện lỗi (giữ tương thích: nếu true -> WA)
    static void check(bool fail_cond, std::string_view wa_msg = "") {
        if (fail_cond) {
            wa(wa_msg);
        }
    }

    static std::vector<std::string> tokenize(std::string_view s) {
        std::vector<std::string> res;
        std::size_t i = 0;
        while (i < s.size()) {
            while (i < s.size() && static_cast<unsigned char>(s[i]) <= ' ') ++i;
            if (i >= s.size()) break;
            std::size_t st = i;
            while (i < s.size() && static_cast<unsigned char>(s[i]) > ' ') ++i;
            res.emplace_back(s.substr(st, i - st));
        }
        return res;
    }

    static bool equal_tokens(std::string_view a, std::string_view b, long double eps = get_default_eps()) {
        if (a == b) return true;
        try {
            std::size_t pa = 0, pb = 0;
            std::string sa(a), sb(b);
            long double va = std::stold(sa, &pa);
            long double vb = std::stold(sb, &pb);
            if (pa == sa.length() && pb == sb.length()) {
                return std::abs(va - vb) <= eps * std::max(1.0L, std::abs(vb));
            }
        } catch (...) {}
        return false;
    }

private:
    enum class mode_t { none, judge, checker };

    struct state_t {
        mode_t mode = mode_t::none;
        bool stdio_enabled = false;
        std::streambuf* orig_cin_buf = nullptr;
        std::streambuf* orig_cout_buf = nullptr;
        std::ostringstream input_buf;
        std::istringstream output_stream;
        std::istream* active_chk_stream = &out;
        std::string last_in;
        std::string last_out;
        bool has_last_out = false;
        double total_sol_time = 0.0;
    };

    static state_t& state() {
        static state_t s;
        return s;
    }

    static std::string get_env_str(const char* name) {
        const char* val = std::getenv(name);
        return (val && val[0] != '\0') ? std::string(val) : "";
    }

    static double get_default_timeout() {
        std::string s = get_env_str("CP_TIME_LIMIT");
        if (!s.empty()) {
            try {
                return std::stod(s);
            } catch (...) {}
        }
        return runner::config::time_limit;
    }

    static long double get_default_eps() {
        std::string s = get_env_str("CP_FLOAT_EPS");
        if (!s.empty()) {
            try {
                return std::stold(s);
            } catch (...) {}
        }
        return runner::config::float_eps;
    }

    static void save_to_env_file(const char* env_name, const std::string& data) {
        if (!runner::config::judge_save_last_io) return;
        std::string path = get_env_str(env_name);
        if (path.empty()) return;
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        if (f) {
            f.write(data.data(), static_cast<std::streamsize>(data.size()));
        }
    }

    static void append_judge_log_entry(const std::string& in_data, const std::string& out_data) {
        std::string path = get_env_str("CP_JUDGE_LOG");
        if (path.empty()) return;
        std::ofstream f(path, std::ios::binary | std::ios::app);
        if (!f) return;
        f << in_data.size() << ' ' << out_data.size() << '\n';
        if (!in_data.empty()) {
            f.write(in_data.data(), static_cast<std::streamsize>(in_data.size()));
        }
        if (!out_data.empty()) {
            f.write(out_data.data(), static_cast<std::streamsize>(out_data.size()));
        }
    }

    static void save_orig_stdio() {
        auto& s = state();
        if (!s.orig_cin_buf) s.orig_cin_buf = std::cin.rdbuf();
        if (!s.orig_cout_buf) s.orig_cout_buf = std::cout.rdbuf();
    }

    static void restore_stdio() {
        reset_stdio();
    }

    static void open_stream(std::ifstream& ifs, const std::string& path) {
        if (ifs.is_open()) ifs.close();
        if (!path.empty()) {
            ifs.open(path, std::ios::binary);
            ifs.clear();
        }
    }

    static void rewind_stream(std::ifstream& ifs) {
        if (ifs.is_open()) {
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }
    }

    static void switch_cin(std::ifstream& ifs) {
        auto& s = state();
        save_orig_stdio();
        s.active_chk_stream = &ifs;
        if (ifs.is_open()) {
            std::cin.rdbuf(ifs.rdbuf());
            std::cin.clear();
        }
    }

    static void apply_default_checker_stream() {
        const std::string& def = runner::config::checker_default_stream;
        if (def == "in") {
            use_in();
        } else if (def == "ans") {
            use_ans();
        } else {
            use_out();
        }
    }

    static std::istream& current_read_stream() {
        auto& s = state();
        if (s.mode == mode_t::checker && s.active_chk_stream) {
            return *s.active_chk_stream;
        }
        if (s.mode == mode_t::judge) {
            return s.output_stream;
        }
        return std::cin;
    }

    static void init_env() {
        auto& s = state();
        save_orig_stdio();

        std::string chk_in = get_env_str("CP_CHK_IN");
        std::string chk_out = get_env_str("CP_CHK_OUT");
        std::string chk_ans = get_env_str("CP_CHK_ANS");

        if (!chk_in.empty() || !chk_out.empty() || !chk_ans.empty()) {
            s.mode = mode_t::checker;
            s.stdio_enabled = runner::config::judge_auto_stdio;
            open_stream(in, chk_in);
            open_stream(out, chk_out);
            open_stream(ans, chk_ans);
            if (s.stdio_enabled) {
                apply_default_checker_stream();
            }
            return;
        }

        std::string sol_exe = get_env_str("CP_SOL_EXE");
        if (!sol_exe.empty()) {
            s.mode = mode_t::judge;
            s.stdio_enabled = runner::config::judge_auto_stdio;
            if (s.stdio_enabled) {
                std::cout.rdbuf(s.input_buf.rdbuf());
            }
        }
    }

    struct bootstrap {
        bootstrap() { init_env(); }
        ~bootstrap() { reset_stdio(); }
    };

    inline static bootstrap _bootstrap{};
};

} // namespace init
} // namespace cp

#endif // CP_INIT_JUDGE_HPP

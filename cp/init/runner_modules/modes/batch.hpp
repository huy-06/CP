#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include "../config.hpp"
#include "../platform.hpp"
#include "../style.hpp"
#include "../process.hpp"
#include "../diff.hpp"
#include "../tag_parser.hpp"
#include "../temp.hpp"

#ifndef CP_INIT_RUNNER_MODES_BATCH_HPP
#define CP_INIT_RUNNER_MODES_BATCH_HPP

namespace cp {
namespace init {
namespace runner {
namespace modes {

namespace fs = std::filesystem;

inline void save_failed_test(const fs::path& save_dir, const std::string& input, const std::string& actual, const std::string& expected, const std::string& error) {
    if (!config::save_failed) return;
    std::error_code ec;
    fs::create_directories(save_dir, ec);

    fs::path f_in = save_dir / "_failed.in";
    fs::path f_out = save_dir / "_failed.out";
    fs::path f_ans = save_dir / "_failed.ans";
    fs::path f_err = save_dir / "_failed.err";

    { std::ofstream f(f_in); f << input; }
    { std::ofstream f(f_out); f << actual; }
    if (!expected.empty()) { std::ofstream f(f_ans); f << expected; }
    if (!error.empty()) { std::ofstream f(f_err); f << error; }

    std::string prefix = save_dir.filename().string();
    std::cout << style::color_yellow << "saved failed test to: " << save_dir.string() << style::reset << "\n";
}

inline fs::path resolve_save_dir(const fs::path& src_dir) {
    if (!config::failed_save_dir.empty()) {
        fs::path p(config::failed_save_dir);
        if (p.is_absolute()) return p;
        return src_dir / p;
    }
    return src_dir;
}

inline fs::path get_save_dir(const fs::path& src_dir) {
    return resolve_save_dir(src_dir);
}

inline std::string format_eps(long double eps) {
    std::ostringstream oss;
    oss << std::setprecision(18) << eps;
    return oss.str();
}

inline run_result run_checker(const fs::path& checker_exe,
                              const std::string& input,
                              const std::string& actual,
                              const std::string& expected) {
    fs::path tmp_in = temp_session::instance().temp_file("chk_in", ".in");
    fs::path tmp_out = temp_session::instance().temp_file("chk_out", ".out");
    fs::path tmp_ans = temp_session::instance().temp_file("chk_ans", ".ans");

    { std::ofstream f(tmp_in, std::ios::binary); f.write(input.data(), static_cast<std::streamsize>(input.size())); }
    { std::ofstream f(tmp_out, std::ios::binary); f.write(actual.data(), static_cast<std::streamsize>(actual.size())); }
    { std::ofstream f(tmp_ans, std::ios::binary); f.write(expected.data(), static_cast<std::streamsize>(expected.size())); }

    platform::set_env_var("CP_CHK_IN", tmp_in.string());
    platform::set_env_var("CP_CHK_OUT", tmp_out.string());
    platform::set_env_var("CP_CHK_ANS", tmp_ans.string());
    platform::set_env_var("CP_FLOAT_EPS", format_eps(config::float_eps));

    std::vector<std::string> chk_args = {
        tmp_in.string(),
        tmp_out.string(),
        tmp_ans.string()
    };
    return run_with_timeout(checker_exe.string(), chk_args, "", config::time_limit);
}

inline int run_manual(const fs::path& sol_exe) {
    std::cout << style::color_white << "mode: " << style::color_green << "manual" << style::reset << "\n";
    std::string cmd = "\"" + sol_exe.string() + "\"";
    int code = std::system(cmd.c_str());
#ifndef _WIN32
    if (WIFEXITED(code)) code = WEXITSTATUS(code);
#endif
    return code;
}

inline int run_batch(const fs::path& sol_exe,
                     const fs::path& src_dir,
                     const std::vector<test_case>& tests,
                     const fs::path& checker_exe = "",
                     const std::string& checker_name = "",
                     bool force_run_only = false,
                     const fs::path& brute_exe = "",
                     const std::string& brute_name = "") {
    bool has_checker = !checker_exe.empty() && !force_run_only;
    bool has_brute = !brute_exe.empty() && !force_run_only;
    bool has_any_expected = false;
    if (!force_run_only) {
        if (has_brute) {
            has_any_expected = true;
        } else {
            for (const auto& tc : tests) {
                if (!tc.skipped && tc.has_expected) {
                    has_any_expected = true;
                    break;
                }
            }
        }
    }

    std::string mode_str = has_checker ? "checker" : (has_any_expected ? "evaluate" : "run only");
    if (has_brute) {
        mode_str += " [brute]";
    }
    std::cout << style::color_white << "mode: " << style::color_green << mode_str << style::reset << "\n";
    if (has_checker) {
        std::cout << style::color_white << "checker: " << style::color_cyan << checker_name << style::reset << "\n";
    }
    if (has_brute) {
        std::cout << style::color_white << "brute: " << style::color_cyan << brute_name << style::reset << "\n";
    }

    int passed = 0;
    int failed = 0;
    int total_run = 0;

    for (size_t i = 0; i < tests.size(); ++i) {
        const auto& tc = tests[i];
        int test_num = static_cast<int>(i + 1);

        std::string test_prefix = "test " + std::string(style::color_blue) + std::to_string(test_num) + style::color_white + ": ";

        if (tc.skipped) {
            std::cout << style::color_white << test_prefix
                      << style::color_yellow << "skipped" << style::reset << "\n";
            continue;
        }

        total_run++;

        run_result sol_res = run_with_timeout(sol_exe.string(), tc.input, config::time_limit);

        bool is_evaluate = !force_run_only && (has_checker || tc.has_expected || has_brute);

        if (!is_evaluate) {
            // Chế độ run only (chạy và in output toàn bộ các test)
            if (sol_res.is_timeout) {
                failed++;
                std::cout << style::color_white << test_prefix
                          << style::color_red << "tle " << style::color_white << "[" << style::color_yellow << "> " << std::fixed << std::setprecision(3) << config::time_limit << "s" << style::color_white << "]" << style::reset << "\n";
            } else if (sol_res.exit_code != 0) {
                failed++;
                std::cout << style::color_white << test_prefix
                          << style::color_red << "rte " << style::color_white << "[" << style::color_yellow << std::fixed << std::setprecision(3) << sol_res.time_taken << "s" << style::color_white << "]" << style::reset << "\n";
            } else {
                passed++;
                std::cout << style::color_white << test_prefix
                          << style::color_green << "ok" << style::reset << "\n";
            }

            if (tc.input_file.empty()) {
                std::cout << style::color_black << "input:" << style::reset << "\n";
            } else {
                std::cout << style::color_black << "input: " << style::color_cyan << tc.input_file << style::reset << "\n";
            }
            diff::print_preview(tc.input, style::color_white, config::get_in_tokens());

            if (config::show_debug && !sol_res.error_output.empty()) {
                std::cout << style::color_black << "debug:" << style::reset << "\n";
                diff::print_debug(sol_res.error_output);
            }

            if (!sol_res.output.empty()) {
                std::cout << style::color_black << "output:" << style::reset << "\n";
                diff::print_preview(sol_res.output, "\x1b[36m", config::get_out_tokens());
            }

            std::cout << style::color_black << "done: " << style::color_white << "[" << style::color_yellow << std::fixed << std::setprecision(3) << sol_res.time_taken << "s" << style::color_white << "]" << style::reset << "\n";
            continue;
        }

        // Chế độ evaluate hoặc checker (ưu tiên [OUT] có sẵn; nếu thiếu [OUT] và có [BRUTE] thì chạy brute)
        bool is_ac = false;
        std::string fail_msg = "";
        run_result chk_res;

        std::string expected_out = tc.expected;
        std::string expected_file = tc.expected_file;
        bool use_brute_for_test = !tc.has_expected && has_brute;
        bool ran_brute = false;
        run_result brute_res;

        if (use_brute_for_test && ((!sol_res.is_timeout && sol_res.exit_code == 0) || config::save_failed)) {
            brute_res = run_with_timeout(brute_exe.string(), tc.input, config::time_limit);
            if (brute_res.is_timeout || brute_res.exit_code != 0) {
                failed++;
                std::cout << style::color_white << test_prefix
                          << style::color_red << (brute_res.is_timeout ? "brute tle " : "brute rte ")
                          << style::color_white << "[" << style::color_yellow << std::fixed << std::setprecision(3) << brute_res.time_taken << "s" << style::color_white << "]" << style::reset << "\n";
                if (tc.input_file.empty()) {
                    std::cout << style::color_black << "input:" << style::reset << "\n";
                } else {
                    std::cout << style::color_black << "input: " << style::color_cyan << tc.input_file << style::reset << "\n";
                }
                diff::print_preview(tc.input, style::color_white, config::get_in_tokens());
                if (config::show_debug && !brute_res.error_output.empty()) {
                    std::cout << style::color_black << "brute debug:" << style::reset << "\n";
                    diff::print_debug(brute_res.error_output);
                }
                continue;
            }
            expected_out = brute_res.output;
            expected_file = brute_name;
            ran_brute = true;
        }

        auto print_time_badge = [&]() {
            if (sol_res.is_timeout) {
                std::cout << style::color_white << "[" << style::color_yellow << "> " << std::fixed << std::setprecision(3) << config::time_limit << "s" << style::color_white << "]" << style::reset;
            } else if (ran_brute) {
                std::cout << style::color_white << "[sol: " << style::color_yellow << std::fixed << std::setprecision(3) << sol_res.time_taken << "s"
                          << style::color_white << ", brute: " << style::color_yellow << brute_res.time_taken << "s" << style::color_white << "]" << style::reset;
            } else {
                std::cout << style::color_white << "[" << style::color_yellow << std::fixed << std::setprecision(3) << sol_res.time_taken << "s" << style::color_white << "]" << style::reset;
            }
        };

        if (sol_res.is_timeout) {
            std::cout << style::color_white << test_prefix << style::color_red << "tle ";
            print_time_badge();
            std::cout << "\n";
        } else if (sol_res.exit_code != 0) {
            std::cout << style::color_white << test_prefix << style::color_red << "rte ";
            print_time_badge();
            std::cout << "\n";
        } else if (has_checker) {
            // Chạy checker (hỗ trợ cả env vars CP_CHK_* lẫn argv[1..3])
            chk_res = run_checker(checker_exe, tc.input, sol_res.output, expected_out);

            if (chk_res.exit_code == 0 && !chk_res.is_timeout) {
                is_ac = true;
            } else {
                fail_msg = chk_res.error_output;
            }
        } else {
            // evaluate với token match + float epsilon
            if (diff::check_match(sol_res.output, expected_out)) {
                is_ac = true;
            }
        }

        if (is_ac) {
            std::cout << style::color_white << test_prefix << style::color_green << "ac ";
            print_time_badge();
            std::cout << "\n";
            passed++;
        } else {
            failed++;
            if (!sol_res.is_timeout && sol_res.exit_code == 0) {
                std::cout << style::color_white << test_prefix << style::color_red << "wa ";
                print_time_badge();
                std::cout << "\n";
            }

            if (tc.input_file.empty()) {
                std::cout << style::color_black << "input:" << style::reset << "\n";
            } else {
                std::cout << style::color_black << "input: " << style::color_cyan << tc.input_file << style::reset << "\n";
            }
            diff::print_preview(tc.input, style::color_white, config::get_in_tokens());

            if (config::show_debug && !sol_res.error_output.empty()) {
                std::cout << style::color_black << ((has_checker || ran_brute) ? "sol debug:" : "debug:") << style::reset << "\n";
                diff::print_debug(sol_res.error_output);
            }
            if (ran_brute && config::show_debug && !brute_res.error_output.empty()) {
                std::cout << style::color_black << "brute debug:" << style::reset << "\n";
                diff::print_debug(brute_res.error_output);
            }

            if (has_checker) {
                if (config::show_debug && !chk_res.error_output.empty()) {
                    std::cout << style::color_black << "checker debug:" << style::reset << "\n";
                    diff::print_debug(chk_res.error_output);
                }
                if (!chk_res.output.empty()) {
                    std::cout << style::color_black << "checker message:" << style::reset << "\n";
                    std::cout << style::color_yellow << chk_res.output << style::reset << (chk_res.output.back() == '\n' ? "" : "\n");
                }
                if (chk_res.is_timeout) {
                    std::cout << style::color_red << "checker timeout (> " << std::fixed << std::setprecision(3) << config::time_limit << "s)" << style::reset << "\n";
                } else if (chk_res.exit_code != 0 && chk_res.exit_code != 1) {
                    std::cout << style::color_red << "checker runtime error (exit code " << chk_res.exit_code << ")" << style::reset << "\n";
                }
            } else if (!fail_msg.empty()) {
                std::cout << style::color_yellow << fail_msg << style::reset << (fail_msg.back() == '\n' ? "" : "\n");
            }

            if (sol_res.is_timeout || sol_res.exit_code != 0) {
                if (!sol_res.output.empty()) {
                    std::cout << style::color_black << "actual:" << style::reset << "\n";
                    diff::print_preview(sol_res.output, nullptr, config::get_actual_tokens());
                }
            } else if (!has_checker) {
                diff::print_diff(sol_res.output, expected_out, expected_file);
            } else {
                if (!sol_res.output.empty()) {
                    std::cout << style::color_black << "actual:" << style::reset << "\n";
                    diff::print_preview(sol_res.output, nullptr, config::get_actual_tokens());
                }
            }

            // Lưu test lỗi nếu cấu hình bật
            if (config::save_failed) {
                save_failed_test(resolve_save_dir(src_dir), tc.input, sol_res.output, expected_out, sol_res.error_output);
            }
        }
    }

    if (total_run > 0) {
        if (passed == total_run) {
            if (total_run > 1) {
                std::cout << style::color_green << "all " << total_run << " tests passed!" << style::reset << "\n";
            } else {
                std::cout << style::color_green << "all tests passed!" << style::reset << "\n";
            }
            return 0;
        } else {
            std::cout << style::color_red << "failed " << failed << "/" << total_run << " tests!" << style::reset << "\n";
            return 1;
        }
    }
    return 0;
}

} // namespace modes
} // namespace runner
} // namespace init
} // namespace cp

#endif // CP_INIT_RUNNER_MODES_BATCH_HPP
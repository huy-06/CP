#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <iomanip>
#include "../config.hpp"
#include "../style.hpp"
#include "../platform.hpp"
#include "../process.hpp"
#include "../diff.hpp"
#include "../temp.hpp"
#include "batch.hpp"

#ifndef CP_INIT_RUNNER_MODES_JUDGE_MODE_HPP
#define CP_INIT_RUNNER_MODES_JUDGE_MODE_HPP

namespace cp {
namespace init {
namespace runner {
namespace modes {

namespace fs = std::filesystem;

struct judge_log_entry {
    std::string input;
    std::string output;
};

inline std::vector<judge_log_entry> read_judge_log_entries(const fs::path& p) {
    std::vector<judge_log_entry> entries;
    if (p.empty()) return entries;
    std::ifstream f(p, std::ios::binary);
    if (!f) return entries;

    std::size_t in_len = 0, out_len = 0;
    while (f >> in_len >> out_len) {
        if (f.get() != '\n') break;
        judge_log_entry e;
        e.input.resize(in_len);
        if (in_len > 0 && !f.read(e.input.data(), static_cast<std::streamsize>(in_len))) break;
        e.output.resize(out_len);
        if (out_len > 0 && !f.read(e.output.data(), static_cast<std::streamsize>(out_len))) break;
        entries.push_back(std::move(e));
    }
    return entries;
}

inline std::string read_judge_temp_file(const fs::path& p) {
    if (p.empty()) return "";
    std::ifstream f(p, std::ios::binary);
    if (!f) return "";
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

inline bool render_judge_log(const fs::path& judge_log_file) {
    auto entries = read_judge_log_entries(judge_log_file);
    if (entries.empty()) return false;

    std::cout << style::color_black << "judge log:" << style::reset << "\n";
    std::size_t max_toks = config::get_log_tokens();
    for (const auto& e : entries) {
        diff::print_prefixed_tokens(e.input, style::color_cyan, "< judge: ", max_toks);
        diff::print_prefixed_tokens(e.output, style::color_green, "> sol:   ", max_toks);
    }
    return true;
}

inline void print_judge_failure_details(const run_result& j_res,
                                        const fs::path& last_in_file,
                                        const fs::path& last_out_file,
                                        const fs::path& src_dir,
                                        bool log_printed) {
    std::string last_in = config::judge_save_last_io ? read_judge_temp_file(last_in_file) : "";
    std::string last_out = config::judge_save_last_io ? read_judge_temp_file(last_out_file) : "";

    if (!log_printed && !last_in.empty()) {
        std::cout << style::color_black << "input:" << style::reset << "\n";
        diff::print_preview(last_in, style::color_white, config::get_in_tokens());
    }
    if (config::show_debug && !j_res.error_output.empty()) {
        std::cout << style::color_black << "debug:" << style::reset << "\n";
        diff::print_debug(j_res.error_output);
    }
    if (!j_res.output.empty()) {
        std::cout << style::color_black << "judge message:" << style::reset << "\n";
        std::cout << style::color_yellow << j_res.output << style::reset << (j_res.output.back() == '\n' ? "" : "\n");
    }
    if (!log_printed && !last_out.empty()) {
        std::cout << style::color_black << "actual:" << style::reset << "\n";
        diff::print_preview(last_out, nullptr, config::get_actual_tokens());
    }
    if (config::save_failed && !src_dir.empty() && (!last_in.empty() || !last_out.empty())) {
        save_failed_test(get_save_dir(src_dir), last_in, last_out, "", j_res.error_output);
    }
}

inline int run_judge(const fs::path& sol_exe,
                     const fs::path& judge_exe,
                     const std::string& judge_name,
                     int iters = 1,
                     const fs::path& src_dir = "") {
    std::cout << style::color_white << "mode: " << style::color_green << "judge" << style::reset << "\n";
    std::cout << style::color_white << "judge: " << style::color_cyan << judge_name << style::reset << "\n";

    platform::unset_env_var("CP_CHK_IN");
    platform::unset_env_var("CP_CHK_OUT");
    platform::unset_env_var("CP_CHK_ANS");
    platform::set_env_var("CP_SOL_EXE", sol_exe.string());
    platform::set_env_var("CP_TIME_LIMIT", std::to_string(config::time_limit));
    platform::set_env_var("CP_FLOAT_EPS", format_eps(config::float_eps));

    bool effective_show_log = config::should_show_log(iters);

    fs::path last_in_file;
    fs::path last_out_file;
    if (config::judge_save_last_io) {
        last_in_file = temp_session::instance().temp_file("judge_last_in", ".in");
        last_out_file = temp_session::instance().temp_file("judge_last_out", ".out");
        platform::set_env_var("CP_JUDGE_LAST_IN", last_in_file.string());
        platform::set_env_var("CP_JUDGE_LAST_OUT", last_out_file.string());
    } else {
        platform::unset_env_var("CP_JUDGE_LAST_IN");
        platform::unset_env_var("CP_JUDGE_LAST_OUT");
    }

    fs::path judge_log_file;
    if (effective_show_log) {
        judge_log_file = temp_session::instance().temp_file("judge_log", ".log");
        platform::set_env_var("CP_JUDGE_LOG", judge_log_file.string());
    } else {
        platform::unset_env_var("CP_JUDGE_LOG");
    }

    int passed = 0;
    for (int iter = 1; iter <= iters; ++iter) {
        platform::set_env_var("CP_TEST_NUM", std::to_string(iter));

        if (config::judge_save_last_io) {
            { std::ofstream f(last_in_file, std::ios::binary | std::ios::trunc); }
            { std::ofstream f(last_out_file, std::ios::binary | std::ios::trunc); }
        }
        if (effective_show_log) {
            { std::ofstream f(judge_log_file, std::ios::binary | std::ios::trunc); }
        }

        double judge_timeout = config::time_limit * config::judge_timeout_multiplier;
        run_result j_res = run_with_timeout(judge_exe.string(), std::to_string(iter) + "\n", judge_timeout);

        bool log_printed = effective_show_log ? render_judge_log(judge_log_file) : false;

        if (j_res.is_timeout || j_res.exit_code == 3) {
            std::cout << style::color_white << "test " << style::color_blue << iter << style::color_white << ": "
                      << style::color_red << "tle " << style::color_white << "[" << style::color_yellow << "> " << std::fixed << std::setprecision(3) << config::time_limit << "s" << style::color_white << "]" << style::reset << "\n";
            print_judge_failure_details(j_res, last_in_file, last_out_file, src_dir, log_printed);
            return 1;
        }

        if (j_res.exit_code == 0) {
            std::cout << style::color_white << "test " << style::color_blue << iter << style::color_white << ": "
                      << style::color_green << "ac " << style::color_white << "[" << style::color_yellow << std::fixed << std::setprecision(3) << j_res.time_taken << "s" << style::color_white << "]" << style::reset << "\n";
            if (!j_res.output.empty()) {
                diff::print_preview(j_res.output, nullptr, config::get_out_tokens());
            }
            passed++;
        } else if (j_res.exit_code == 1) {
            std::cout << style::color_white << "test " << style::color_blue << iter << style::color_white << ": "
                      << style::color_red << "wa " << style::color_white << "[" << style::color_yellow << std::fixed << std::setprecision(3) << j_res.time_taken << "s" << style::color_white << "]" << style::reset << "\n";
            print_judge_failure_details(j_res, last_in_file, last_out_file, src_dir, log_printed);
            return 1;
        } else {
            std::cout << style::color_white << "test " << style::color_blue << iter << style::color_white << ": "
                      << style::color_red << "rte " << style::color_white << "[" << style::color_yellow << std::fixed << std::setprecision(3) << j_res.time_taken << "s" << style::color_white << "]" << style::reset << "\n";
            print_judge_failure_details(j_res, last_in_file, last_out_file, src_dir, log_printed);
            return 1;
        }
    }

    if (iters > 1 && passed == iters) {
        std::cout << style::color_green << "all " << iters << " tests passed!" << style::reset << "\n";
    }
    return 0;
}

} // namespace modes
} // namespace runner
} // namespace init
} // namespace cp

#endif // CP_INIT_RUNNER_MODES_JUDGE_MODE_HPP

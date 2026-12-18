#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "config.hpp"
#include "style.hpp"
#include "tag_parser.hpp"

#ifndef CP_INIT_RUNNER_UNBUNDLER_HPP
#define CP_INIT_RUNNER_UNBUNDLER_HPP

namespace cp {
namespace init {
namespace runner {

namespace fs = std::filesystem;

class unbundler {
public:
    struct result {
        bool ok = false;
        fs::path out_file;
        std::size_t restored_count = 0;
        std::string error_msg;
    };

    static fs::path resolve_cp_dir(const fs::path& src_file, const fs::path& runner_dir) {
        std::error_code ec;
        fs::path cur = src_file.parent_path();
        for (int depth = 0; depth < 8; ++depth) {
            if (cur.empty()) break;
            if (cur.filename() == "cp" && fs::exists(cur / "init" / "library.hpp", ec)) {
                return cur.lexically_normal();
            }
            fs::path cand = cur / "cp";
            if (fs::is_directory(cand, ec) && fs::exists(cand / "init" / "library.hpp", ec)) {
                return cand.lexically_normal();
            }
            if (!cur.has_parent_path() || cur == cur.parent_path()) break;
            cur = cur.parent_path();
        }
        if (runner_dir.has_parent_path()) {
            fs::path cand = runner_dir.parent_path();
            if (fs::exists(cand / "init" / "library.hpp", ec)) {
                return cand.lexically_normal();
            }
        }
        return {};
    }

    static result run(const fs::path& src_file,
                      const fs::path& runner_dir,
                      const std::string& target_arg = "") {
        result res;
        fs::path cp_dir = resolve_cp_dir(src_file, runner_dir);
        if (cp_dir.empty()) {
            res.error_msg = "could not locate cp library directory";
            return res;
        }

        fs::path out_file = target_arg.empty()
            ? src_file
            : resolve_relative_path(src_file.parent_path(), target_arg);
        res.out_file = out_file;

        std::string src_content = read_file_content(src_file);
        if (src_content.empty()) {
            std::error_code ec;
            if (!fs::exists(src_file, ec)) {
                res.error_msg = "could not open source file: " + src_file.string();
                return res;
            }
        }

        library_index idx = scan_library(cp_dir);
        std::string cleaned = strip_unbundle_tags(src_content);
        std::string unbundled = transform(cleaned, idx, res.restored_count);

        std::error_code ec;
        if (out_file.has_parent_path()) {
            fs::create_directories(out_file.parent_path(), ec);
        }
        std::ofstream fout(out_file, std::ios::binary | std::ios::trunc);
        if (!fout) {
            res.error_msg = "failed to write output file: " + out_file.string();
            return res;
        }
        fout.write(unbundled.data(), static_cast<std::streamsize>(unbundled.size()));
        res.ok = true;
        return res;
    }

private:
    struct library_index {
        fs::path base_dir;
        std::unordered_map<std::string, std::string> macro_to_path;
        std::unordered_map<std::string, std::vector<std::string>> dependencies;
        std::unordered_map<std::string, std::unordered_set<std::string>> sys_includes;
    };

    static constexpr std::string_view trim_view(std::string_view s) noexcept {
        size_t start = 0;
        while (start < s.size() && static_cast<unsigned char>(s[start]) <= ' ') ++start;
        size_t end = s.size();
        while (end > start && static_cast<unsigned char>(s[end - 1]) <= ' ') --end;
        return s.substr(start, end - start);
    }

    static std::string to_forward_slashes(const fs::path& p) {
        std::string s = p.lexically_normal().string();
        std::replace(s.begin(), s.end(), '\\', '/');
        return s;
    }

    static bool is_library_header(const fs::path& file_path, const fs::path& cp_dir) {
        std::string ext = file_path.extension().string();
        if (ext != ".hpp" && ext != ".h") return false;

        std::string fname = file_path.filename().string();
        for (const auto& skip : config::bundle_skip) {
            if (fname == skip) return false;
        }

        std::error_code ec;
        fs::path rel = fs::relative(file_path, cp_dir, ec);
        if (ec) return false;
        std::string rel_s = to_forward_slashes(rel);
        if (rel_s.rfind("init/runner_modules/", 0) == 0) return false;

        for (const auto& dir : config::bundle_dirs) {
            if (rel_s.rfind(dir + "/", 0) == 0) return true;
        }
        return false;
    }

    static bool parse_directive_include(std::string_view line, bool& is_system, std::string& header_out) {
        std::string_view t = trim_view(line);
        if (!t.starts_with("#")) return false;
        t = trim_view(t.substr(1));
        if (!t.starts_with("include")) return false;
        t = t.substr(7);
        if (t.empty() || (t.front() != ' ' && t.front() != '\t' && t.front() != '<' && t.front() != '"')) {
            return false;
        }
        t = trim_view(t);
        if (t.size() >= 2 && t.front() == '<') {
            size_t close = t.find('>');
            if (close == std::string_view::npos) return false;
            is_system = true;
            header_out = std::string(trim_view(t.substr(1, close - 1)));
            return true;
        }
        if (t.size() >= 2 && t.front() == '"') {
            size_t close = t.find('"', 1);
            if (close == std::string_view::npos) return false;
            is_system = false;
            header_out = std::string(t.substr(1, close - 1));
            return true;
        }
        return false;
    }

    static bool parse_ifndef_macro(std::string_view line, std::string& macro_out) {
        std::string_view t = trim_view(line);
        if (!t.starts_with("#")) return false;
        t = trim_view(t.substr(1));
        if (!t.starts_with("ifndef")) return false;
        t = t.substr(6);
        if (t.empty() || (t.front() != ' ' && t.front() != '\t')) return false;
        t = trim_view(t);
        size_t i = 0;
        while (i < t.size() && (std::isalnum(static_cast<unsigned char>(t[i])) || t[i] == '_')) {
            ++i;
        }
        if (i == 0) return false;
        macro_out = std::string(t.substr(0, i));
        return true;
    }

    static bool is_if_directive(std::string_view line) {
        std::string_view t = trim_view(line);
        if (!t.starts_with("#")) return false;
        t = trim_view(t.substr(1));
        if (!t.starts_with("if")) return false;
        if (t.size() == 2) return true;
        char c = t[2];
        return c == ' ' || c == '\t' || c == '(' ||
               t.starts_with("ifdef") || t.starts_with("ifndef");
    }

    static bool is_endif_directive(std::string_view line) {
        std::string_view t = trim_view(line);
        if (!t.starts_with("#")) return false;
        t = trim_view(t.substr(1));
        if (!t.starts_with("endif")) return false;
        return t.size() == 5 || std::isspace(static_cast<unsigned char>(t[5])) || t[5] == '/';
    }

    static std::string resolve_cp_relative(const fs::path& file_dir,
                                           const fs::path& base_dir,
                                           const fs::path& cp_dir,
                                           const std::string& inc_raw) {
        std::error_code ec;
        std::vector<fs::path> candidates = {
            (file_dir / inc_raw).lexically_normal(),
            (base_dir / inc_raw).lexically_normal(),
            (cp_dir / inc_raw).lexically_normal()
        };
        for (const auto& cand : candidates) {
            if (fs::is_regular_file(cand, ec)) {
                fs::path rel = fs::relative(cand, base_dir, ec);
                if (!ec) {
                    return to_forward_slashes(rel);
                }
            }
        }
        return "";
    }

    static library_index scan_library(const fs::path& cp_dir) {
        library_index idx;
        idx.base_dir = cp_dir.parent_path();

        std::error_code ec;
        for (fs::recursive_directory_iterator it(cp_dir, ec), end; it != end && !ec; it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            const fs::path& p = it->path();
            if (!is_library_header(p, cp_dir)) continue;

            fs::path rel = fs::relative(p, idx.base_dir, ec);
            if (ec) continue;
            std::string rel_path = to_forward_slashes(rel);
            idx.dependencies[rel_path];
            idx.sys_includes[rel_path];

            std::ifstream fin(p, std::ios::binary);
            if (!fin) continue;
            std::string line;
            bool guard_mapped = false;
            while (std::getline(fin, line)) {
                if (!guard_mapped) {
                    std::string macro;
                    if (parse_ifndef_macro(line, macro) && macro.rfind("CP_", 0) == 0) {
                        idx.macro_to_path[macro] = rel_path;
                        guard_mapped = true;
                        continue;
                    }
                }
                bool is_sys = false;
                std::string hdr;
                if (parse_directive_include(line, is_sys, hdr)) {
                    if (is_sys) {
                        idx.sys_includes[rel_path].insert(hdr);
                    } else {
                        std::string dep = resolve_cp_relative(p.parent_path(), idx.base_dir, cp_dir, hdr);
                        if (!dep.empty()) {
                            idx.dependencies[rel_path].push_back(dep);
                        }
                    }
                }
            }
        }
        return idx;
    }

    static void collect_deep_deps(const std::string& target,
                                  const std::unordered_map<std::string, std::vector<std::string>>& deps,
                                  std::unordered_set<std::string>& out,
                                  std::unordered_set<std::string>& visiting) {
        auto it = deps.find(target);
        if (it == deps.end()) return;
        for (const auto& dep : it->second) {
            if (!visiting.count(dep) && !out.count(dep)) {
                out.insert(dep);
                visiting.insert(dep);
                collect_deep_deps(dep, deps, out, visiting);
            }
        }
    }

    static std::unordered_set<std::string> get_deep_deps(
        const std::string& target,
        const std::unordered_map<std::string, std::vector<std::string>>& deps) {
        std::unordered_set<std::string> out;
        std::unordered_set<std::string> visiting{target};
        collect_deep_deps(target, deps, out, visiting);
        return out;
    }

    static bool is_std_header(std::string_view h) {
        static const std::unordered_set<std::string_view> std_headers = {
            "bits/stdc++.h", "bits/extc++.h",
            "algorithm", "any", "array", "atomic", "barrier", "bit", "bitset",
            "cassert", "cctype", "cerrno", "cfenv", "cfloat", "charconv", "chrono",
            "cinttypes", "climits", "clocale", "cmath", "codecvt", "compare", "complex",
            "concepts", "condition_variable", "coroutine", "csetjmp", "csignal",
            "cstdarg", "cstddef", "cstdint", "cstdio", "cstdlib", "cstring", "ctime",
            "cuchar", "cwchar", "cwctype", "deque", "exception", "execution", "expected",
            "filesystem", "flat_map", "flat_set", "format", "forward_list", "fstream",
            "functional", "future", "generator", "initializer_list", "iomanip", "ios",
            "iosfwd", "iostream", "istream", "iterator", "latch", "limits", "list",
            "locale", "map", "mdspan", "memory", "memory_resource", "mutex", "new",
            "numbers", "numeric", "optional", "ostream", "print", "queue", "random",
            "ranges", "ratio", "regex", "scoped_allocator", "semaphore", "set",
            "shared_mutex", "source_location", "span", "spanstream", "sstream", "stack",
            "stacktrace", "stdexcept", "stdfloat", "stop_token", "streambuf", "string",
            "string_view", "strstream", "syncstream", "system_error", "thread", "tuple",
            "type_traits", "typeindex", "typeinfo", "unordered_map", "unordered_set",
            "utility", "valarray", "variant", "vector", "version",
            // C headers
            "assert.h", "ctype.h", "errno.h", "fenv.h", "float.h", "inttypes.h",
            "limits.h", "locale.h", "math.h", "setjmp.h", "signal.h", "stdarg.h",
            "stdbool.h", "stddef.h", "stdint.h", "stdio.h", "stdlib.h", "string.h",
            "time.h", "wchar.h", "wctype.h"
        };
        return std_headers.count(h) > 0;
    }

    static bool is_active_unbundle_tag(std::string_view tag_inner) {
        std::string_view trimmed = trim_view(tag_inner);
        if (!trimmed.empty() && trimmed.front() == '-') return false;
        size_t colon = trimmed.find(':');
        std::string_view raw_name = (colon != std::string_view::npos) ? trimmed.substr(0, colon) : trimmed;
        std::string norm = detail::normalize_tag_name(raw_name);
        return norm == "UNBUNDLE" || norm == "RESTORE";
    }

    static std::string comment_fast_io_if_needed(const std::string& line) {
        if (!config::unbundle_comment_fast_io) return line;
        std::string_view t = trim_view(line);
        if (t.empty() || t.starts_with("//")) return line;

        auto strip_std_prefix = [](std::string_view s) -> std::string_view {
            if (s.starts_with("std::")) return trim_view(s.substr(5));
            return s;
        };

        std::string_view body = strip_std_prefix(t);
        bool is_fast_io = false;
        if (body.starts_with("ios::sync_with_stdio") || body.starts_with("ios_base::sync_with_stdio")) {
            std::string_view rest = trim_view(body.substr(body.find("sync_with_stdio") + 15));
            if (rest.starts_with("(") && body.ends_with(";")) is_fast_io = true;
        } else if (body.starts_with("cin.tie") || body.starts_with("cout.tie")) {
            std::string_view rest = trim_view(body.substr(7));
            if (rest.starts_with("(") && body.ends_with(";")) is_fast_io = true;
        }

        if (!is_fast_io) return line;

        size_t indent_len = 0;
        while (indent_len < line.size() && (line[indent_len] == ' ' || line[indent_len] == '\t')) {
            ++indent_len;
        }
        return line.substr(0, indent_len) + "//! " + std::string(t);
    }

    static std::string strip_unbundle_tags(const std::string& src) {
        std::vector<std::pair<size_t, size_t>> remove_ranges;
        bool in_line_comment = false;
        bool in_block_comment = false;
        bool in_string = false;
        bool in_char = false;
        bool escaped = false;

        for (size_t i = 0; i < src.size(); ) {
            char c = src[i];
            if (in_line_comment) {
                if (c == '\n') {
                    in_line_comment = false;
                    ++i;
                    continue;
                }
                if (c == '[') {
                    size_t close = src.find(']', i + 1);
                    size_t nl = src.find('\n', i + 1);
                    if (close != std::string::npos && (nl == std::string::npos || close < nl)) {
                        if (is_active_unbundle_tag(std::string_view(src).substr(i + 1, close - i - 1))) {
                            remove_ranges.emplace_back(i, close + 1);
                            i = close + 1;
                            continue;
                        }
                    }
                }
                ++i;
                continue;
            }

            if (in_block_comment) {
                if (c == '*' && i + 1 < src.size() && src[i + 1] == '/') {
                    in_block_comment = false;
                    i += 2;
                    continue;
                }
                if (c == '[') {
                    size_t close = src.find(']', i + 1);
                    size_t end_blk = src.find("*/", i + 1);
                    if (close != std::string::npos && (end_blk == std::string::npos || close < end_blk)) {
                        if (is_active_unbundle_tag(std::string_view(src).substr(i + 1, close - i - 1))) {
                            remove_ranges.emplace_back(i, close + 1);
                            i = close + 1;
                            continue;
                        }
                    }
                }
                ++i;
                continue;
            }

            if (in_string) {
                if (escaped) escaped = false;
                else if (c == '\\') escaped = true;
                else if (c == '"') in_string = false;
                ++i;
                continue;
            }

            if (in_char) {
                if (escaped) escaped = false;
                else if (c == '\\') escaped = true;
                else if (c == '\'') in_char = false;
                ++i;
                continue;
            }

            if (c == '"') { in_string = true; ++i; continue; }
            if (c == '\'') { in_char = true; ++i; continue; }
            if (c == '/' && i + 1 < src.size() && src[i + 1] == '/') {
                in_line_comment = true;
                i += 2;
                continue;
            }
            if (c == '/' && i + 1 < src.size() && src[i + 1] == '*') {
                in_block_comment = true;
                i += 2;
                continue;
            }
            ++i;
        }

        if (remove_ranges.empty()) return src;

        // Expand line removal when a tag is alone inside its line comment (e.g. "// [UNBUNDLE]" or "/* [UNBUNDLE] */")
        std::string out;
        out.reserve(src.size());
        size_t cursor = 0;
        for (const auto& [rs, re] : remove_ranges) {
            size_t line_start = rs;
            while (line_start > cursor && src[line_start - 1] != '\n') --line_start;
            size_t line_end = re;
            while (line_end < src.size() && src[line_end] != '\n') ++line_end;
            if (line_end < src.size() && src[line_end] == '\n') ++line_end;

            std::string_view before_tag = trim_view(std::string_view(src).substr(line_start, rs - line_start));
            size_t raw_after_end = (line_end > 0 && src[line_end - 1] == '\n') ? (line_end - 1) : line_end;
            std::string_view after_tag = trim_view(std::string_view(src).substr(re, raw_after_end - re));

            bool drop_whole_line =
                (before_tag == "//" && after_tag.empty()) ||
                (before_tag == "/*" && after_tag == "*/") ||
                (before_tag.empty() && after_tag.empty());

            if (drop_whole_line) {
                out.append(src, cursor, line_start - cursor);
                cursor = line_end;
            } else {
                out.append(src, cursor, rs - cursor);
                cursor = re;
            }
        }
        out.append(src, cursor, src.size() - cursor);

        // Collapse empty block comments "/* ... */" left behind by stripping [UNBUNDLE]
        std::string collapsed;
        collapsed.reserve(out.size());
        bool c_in_str = false, c_in_char = false, c_in_line = false, c_esc = false;
        for (size_t pos = 0; pos < out.size(); ) {
            char ch = out[pos];
            if (c_in_line) {
                if (ch == '\n') c_in_line = false;
                collapsed.push_back(out[pos++]);
                continue;
            }
            if (c_in_str) {
                if (c_esc) c_esc = false;
                else if (ch == '\\') c_esc = true;
                else if (ch == '"') c_in_str = false;
                collapsed.push_back(out[pos++]);
                continue;
            }
            if (c_in_char) {
                if (c_esc) c_esc = false;
                else if (ch == '\\') c_esc = true;
                else if (ch == '\'') c_in_char = false;
                collapsed.push_back(out[pos++]);
                continue;
            }
            if (ch == '"') { c_in_str = true; collapsed.push_back(out[pos++]); continue; }
            if (ch == '\'') { c_in_char = true; collapsed.push_back(out[pos++]); continue; }
            if (ch == '/' && pos + 1 < out.size() && out[pos + 1] == '/') {
                c_in_line = true;
                collapsed.push_back(out[pos++]);
                collapsed.push_back(out[pos++]);
                continue;
            }
            if (ch == '/' && pos + 1 < out.size() && out[pos + 1] == '*') {
                size_t end_blk = out.find("*/", pos + 2);
                if (end_blk != std::string::npos) {
                    std::string_view inner = trim_view(std::string_view(out).substr(pos + 2, end_blk - (pos + 2)));
                    if (inner.empty()) {
                        size_t line_start = pos;
                        while (line_start > 0 && out[line_start - 1] != '\n') --line_start;
                        size_t line_end = end_blk + 2;
                        while (line_end < out.size() && out[line_end] != '\n') ++line_end;
                        if (line_end < out.size() && out[line_end] == '\n') ++line_end;
                        size_t raw_end = (line_end > 0 && out[line_end - 1] == '\n') ? (line_end - 1) : line_end;
                        if (trim_view(std::string_view(out).substr(line_start, pos - line_start)).empty() &&
                            trim_view(std::string_view(out).substr(end_blk + 2, raw_end - (end_blk + 2))).empty()) {
                            while (!collapsed.empty() && collapsed.back() != '\n') collapsed.pop_back();
                            pos = line_end;
                            continue;
                        }
                    }
                    collapsed.append(out, pos, (end_blk + 2) - pos);
                    pos = end_blk + 2;
                    continue;
                }
            }
            collapsed.push_back(out[pos++]);
        }
        return collapsed;
    }

    static std::string transform(const std::string& content,
                                 const library_index& idx,
                                 std::size_t& restored_count_out) {
        std::vector<std::string> lines;
        {
            std::istringstream iss(content);
            std::string ln;
            while (std::getline(iss, ln)) {
                if (!ln.empty() && ln.back() == '\r') ln.pop_back();
                lines.push_back(std::move(ln));
            }
        }

        std::vector<std::string> header_comments;
        std::vector<std::string> found_paths_in_order;
        std::unordered_set<std::string> seen_paths;
        std::vector<std::string> extra_sys_includes;
        std::unordered_set<std::string> seen_extra_sys;
        std::vector<std::string> code_lines;

        auto record_path = [&](const std::string& p) {
            if (!seen_paths.count(p)) {
                seen_paths.insert(p);
                found_paths_in_order.push_back(p);
            }
        };

        bool in_header = true;
        const size_t n = lines.size();
        for (size_t i = 0; i < n; ) {
            const std::string& line = lines[i];
            std::string_view t = trim_view(line);

            if ((in_header && t.starts_with("///")) ||
                (t.starts_with("///") && (t.find("@author") != std::string_view::npos || t.find("@since") != std::string_view::npos))) {
                header_comments.push_back(line);
                ++i;
                continue;
            } else if (!t.empty()) {
                in_header = false;
            } else if (in_header) {
                ++i;
                continue;
            }

            bool is_sys = false;
            std::string hdr;
            if (parse_directive_include(line, is_sys, hdr)) {
                if (is_sys) {
                    if (!is_std_header(hdr) && !seen_extra_sys.count(hdr)) {
                        seen_extra_sys.insert(hdr);
                        extra_sys_includes.push_back(hdr);
                    }
                    ++i;
                    continue;
                }
                if (hdr.rfind("cp/", 0) == 0 && idx.dependencies.count(hdr)) {
                    record_path(hdr);
                    ++i;
                    continue;
                }
            }

            std::string macro;
            if (parse_ifndef_macro(line, macro)) {
                auto mit = idx.macro_to_path.find(macro);
                if (mit != idx.macro_to_path.end()) {
                    record_path(mit->second);
                    int depth = 1;
                    ++i;
                    while (i < n && depth > 0) {
                        if (is_if_directive(lines[i])) {
                            ++depth;
                        } else if (is_endif_directive(lines[i])) {
                            --depth;
                        }
                        ++i;
                    }
                    continue;
                }
            }

            code_lines.push_back(comment_fast_io_if_needed(line));
            ++i;
        }

        // Compute minimal include set
        const std::string& base_hdr = config::unbundle_base_header;
        std::unordered_set<std::string> minimal_paths(found_paths_in_order.begin(), found_paths_in_order.end());
        minimal_paths.erase(base_hdr);

        if (idx.dependencies.count(base_hdr)) {
            for (const auto& dep : get_deep_deps(base_hdr, idx.dependencies)) {
                minimal_paths.erase(dep);
            }
        }

        for (const auto& p : found_paths_in_order) {
            if (minimal_paths.count(p)) {
                for (const auto& dep : get_deep_deps(p, idx.dependencies)) {
                    minimal_paths.erase(dep);
                }
            }
        }

        // Collect all system includes already covered by selected cp headers + base header
        std::unordered_set<std::string> covered_sys;
        auto add_sys_deps = [&](const std::string& p) {
            if (auto it = idx.sys_includes.find(p); it != idx.sys_includes.end()) {
                covered_sys.insert(it->second.begin(), it->second.end());
            }
            for (const auto& dep : get_deep_deps(p, idx.dependencies)) {
                if (auto it = idx.sys_includes.find(dep); it != idx.sys_includes.end()) {
                    covered_sys.insert(it->second.begin(), it->second.end());
                }
            }
        };
        add_sys_deps(base_hdr);
        for (const auto& p : found_paths_in_order) {
            if (minimal_paths.count(p)) {
                add_sys_deps(p);
            }
        }

        std::ostringstream out;
        for (const auto& hc : header_comments) {
            out << hc << '\n';
        }

        out << "#include \"" << base_hdr << "\"\n";
        std::size_t restored = 0;
        for (const auto& p : found_paths_in_order) {
            if (minimal_paths.count(p)) {
                out << "#include \"" << p << "\"\n";
                ++restored;
            }
        }
        for (const auto& sys_h : extra_sys_includes) {
            if (!covered_sys.count(sys_h)) {
                out << "#include <" << sys_h << ">\n";
            }
        }
        restored_count_out = restored;

        // Trim leading/trailing blank lines and collapse consecutive blank lines in code_lines
        size_t first_code = 0;
        while (first_code < code_lines.size() && trim_view(code_lines[first_code]).empty()) {
            ++first_code;
        }
        size_t last_code = code_lines.size();
        while (last_code > first_code && trim_view(code_lines[last_code - 1]).empty()) {
            --last_code;
        }

        if (first_code < last_code) {
            out << '\n';
            bool prev_blank = false;
            for (size_t k = first_code; k < last_code; ++k) {
                bool blank = trim_view(code_lines[k]).empty();
                if (blank) {
                    if (!prev_blank) {
                        out << '\n';
                        prev_blank = true;
                    }
                } else {
                    out << code_lines[k] << '\n';
                    prev_blank = false;
                }
            }
        }

        return out.str();
    }
};

} // namespace runner
} // namespace init
} // namespace cp

#endif // CP_INIT_RUNNER_UNBUNDLER_HPP

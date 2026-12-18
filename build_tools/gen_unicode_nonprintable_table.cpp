/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2026 Gothel Software e.K.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
 * LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 * OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 * WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

//
// gen_unicode_nonprintable_table.cpp — generates the is_printable() non-printable range table from the UCD.
//
// Build: g++ -std=c++23 -O2 -o gen_table gen_table.cpp
// Usage: ./gen_table <ucd-dir> [--no-cn] [--categories=Cc,Cs,Co,Cf,...]
//
// Input files (pin a UCD version, e.g. Public/16.0.0/ucd/):
//   <ucd>/extracted/DerivedGeneralCategory.txt   line format: CP[..CP] ; <GC> ; <name>
//   <ucd>/DerivedCoreProperties.txt              line format: CP[..CP] ; <Property> ; [Value]
//
// UCD Version: https://www.unicode.org/versions/
//
// Latest
// - https://www.unicode.org/Public/UCD/latest/ucd/extracted/DerivedGeneralCategory.txt
// - https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt
// Specific
// - https://www.unicode.org/Public/16.0.0/ucd/extracted/DerivedGeneralCategory.txt
// - https://www.unicode.org/Public/16.0.0/ucd/PropList.txt

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Range {
    std::uint32_t lo;
    std::uint32_t hi;
};

/// Return lower capital string
[[nodiscard]] std::string to_lower(std::string_view s) {
    std::string r;
    r.reserve(s.size());
    std::transform(s.begin(), s.end(), std::back_inserter(r), // NOLINT(modernize-use-ranges)
                   [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                  } );
    return r;
}

[[nodiscard]] std::string_view trim(std::string_view s) {
    const auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
    while (!s.empty() && ws(s.front())) s.remove_prefix(1);
    while (!s.empty() && ws(s.back()))  s.remove_suffix(1);
    return s;
}

[[nodiscard]] std::vector<std::string_view> split_fields(std::string_view line) {
    std::vector<std::string_view> out;
    while (!line.empty()) {
        const auto semi = line.find(';');
        out.push_back(trim(line.substr(0, semi)));
        if (semi == std::string_view::npos) break;
        line = line.substr(semi + 1);
    }
    return out;
}

// Parses "0041" or "0041..005A" (bare hex, no 0x prefix — that's the UCD format).
[[nodiscard]] std::optional<Range> parse_cp_range(std::string_view field) {
    field = trim(field);
    std::print(stderr, "- cp-range: field {}\n", field);
    std::string_view lo_s = field, hi_s = field;
    if (const auto dots = field.find(".."); dots != std::string_view::npos) {
        lo_s = field.substr(0, dots);
        hi_s = field.substr(dots + 2);
    }
    std::uint32_t lo{}, hi{};
    const auto conv = [](std::string_view s, std::uint32_t& v) {
        std::string lower = to_lower(s);
        const auto* b = lower.data();
        const auto* e = b + lower.size();
        const auto [p, ec] = std::from_chars(b, e, v, 16);
        bool ok = p == e && ec == std::errc{};
        std::print(stderr, "  - cp: ok {}: {} -> {} -> {}\n", ok, s, lower, v);
        return ok;
    };
    if (!conv(lo_s, lo) || !conv(hi_s, hi)) return std::nullopt;
    if (lo > hi || hi > 0x10FFFF) return std::nullopt;   // sanity: valid scalar space
    return Range{.lo=lo, .hi=hi};
}

// Invokes fn(fields) for each data line of a UCD file.
// Skips blanks, comments ('#'), and '@missing links' sections.
template <typename Fn>
void for_each_data_line(const std::filesystem::path& path, Fn&& fn) {
    std::ifstream in(path);
    if (!in) {
        std::print(stderr, "error: cannot open {}\n", path.string());
        std::exit(2);
    }
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line.starts_with('#') || line.starts_with('@'))
            continue;
        // std::print(stderr, "DBG: IN: {}\n", line);
        fn(split_fields(line));
    }
}

} // namespace

int main(int argc, char* argv[]) {
    namespace fs = std::filesystem;

    if (argc < 2) {
        std::print(stderr, "usage: gen_table <ucd-dir> [--no-cn] [--categories=Cc,Cs,...]\n");
        return 2;
    }
    const fs::path ucd{argv[1]};

    // Policy knobs. Defaults implement our agreed policy:
    // suppress Cc/Cs/Co/Cf + unassigned; leave Zl/Zp (LS/PS) printable.
    std::vector<std::string_view> categories{"Cc", "Cs", "Co", "Cf"};
    bool include_unassigned = true;

    for (int i = 2; i < argc; ++i) {
        const std::string_view arg{argv[i]};
        if (arg == "--no-cn") {
            include_unassigned = false;
        } else if (arg.starts_with("--categories=")) {
            categories.clear();
            auto list = arg.substr(std::string_view("--categories=").size());
            while (!list.empty()) {
                const auto comma = list.find(',');
                categories.push_back(trim(list.substr(0, comma)));
                if (comma == std::string_view::npos) break;
                list = list.substr(comma + 1);
            }
        } else {
            std::print(stderr, "error: unknown argument '{}'\n", arg);
            return 2;
        }
    }

    std::vector<Range> ranges;

    // 1) General categories.
    for_each_data_line(ucd / "extracted" / "DerivedGeneralCategory.txt",
        [&](std::span<const std::string_view> fields) {
            std::print(stderr, "DBG: 1: fields {}\n", fields.size());
            if (fields.size() < 2) return;
            const auto r = parse_cp_range(fields[0]);
            if (!r) return;
            const auto gc = fields[1];                       // field #2 = category
            if (std::ranges::find(categories, gc) != categories.end() ||
                (include_unassigned && gc == "Cn")) {
                ranges.push_back(*r);
            }
        });

    // 2) Non-characters — from DerivedCoreProperties.txt, NOT PropList.txt.
    for_each_data_line(ucd / "DerivedCoreProperties.txt",
        [&](std::span<const std::string_view> fields) {
            std::print(stderr, "DBG: 2: fields {}\n", fields.size());
            if (fields.size() < 2) return;
            if (fields[1] != "Noncharacter_Code_Point") return;
            // Value field is optional; absence means "Yes". Reject explicit "No".
            if (fields.size() >= 3 && fields[2] == "No") return;
            if (const auto r = parse_cp_range(fields[0])) ranges.push_back(*r);
        });

    // 3) Sort + merge (adjacent ranges collapse: lo <= prev.hi + 1).
    std::ranges::sort(ranges, {}, &Range::lo);
    std::vector<Range> merged;
    for (const auto& r : ranges) {
        if (!merged.empty() && r.lo <= merged.back().hi + 1) {
            merged.back().hi = std::max(merged.back().hi, r.hi);
        } else {
            merged.push_back(r);
        }
    }

    // 4) Emit. Doubled braces are std::print's escape for literal '{'.
    std::print("constexpr std::array not_printable = std::to_array<Range>({{\n");
    for (const auto& r : merged) {
        std::print("    {{ 0x{:06X}, 0x{:06X} }},\n", r.lo, r.hi);
    }
    std::print("}}}});\n");
    std::print(stderr, "// {} ranges generated from '{}'\n", merged.size(), ucd.string());
    return 0;
}

//
// Created by Dan on 12/4/2026.
//

#include <numeric>

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>

#include "utilities.h"
#include "ranges.h"

namespace {

    using namespace aoc;
    
    /*
     See https://adventofcode.com/2026/day/4
     */

    std::vector<std::string> get_input(const std::vector<std::string>& lines) {
        return lines;
    }

    std::optional<std::string> try_create_instruction(const std::string_view code, const int length) {
        std::string instr {code.substr(0, length)};
        const auto num_iters = static_cast<int>(std::ceil(static_cast<float>(code.size()) / static_cast<float>(length)));
        for (int i = 1; i < num_iters; ++i) {
            for (int j = 0; j < length && j + i * length < code.size(); ++j) {
                const int c = j + i * length;
                if (instr[j] == '?' && code[c] != '?') {
                    instr[j] = code[c];
                }
                else if (instr[j] != '?' && code[c] != instr[j] && code[c] != '?') {
                    return std::nullopt;
                }
                //else if instr[j] == '?' && code[c] == '?', no new info
                //else if instr[j] != '?' && (code[c] == instr[j] || code[c] == '?'), matches
            }
        }
        return instr;
    }

    int min_instr_length(const std::string_view code) {
        if (std::all_of(code.cbegin(), code.cend(), [](const char c) { return c == '?'; })) { return 1; }
        for (int i = 1; i < code.size(); ++i) {
            const auto instr = try_create_instruction(code, i);
            if (instr) {
                return i;
            }
        }
        return static_cast<int>(code.size());
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto total_length = std::accumulate(input.begin(), input.end(), 0,
            [](int tot, const std::string_view code) { return tot + min_instr_length(code); });
        return std::to_string(total_length);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        using namespace std::string_literals;
        const auto input = get_input(lines);
        const auto all_codes = std::accumulate(input.begin(), input.end(), ""s,
            [](std::string tot, const std::string_view code) { return tot.append(code); });
        const auto length = min_instr_length(all_codes);
        return std::to_string(length);
    }

    aoc::registration r {2026, 4, part_1, part_2};

    TEST_SUITE("2026_day04") {
        TEST_CASE("2026_day04:example") {
            const std::vector<std::string> lines {
                "rgbrgbrgbr",
                "?rv",
                "o??v???y",
                "??bg?v??",
                "??b?????",
                "???"
            };
            const auto input = get_input(lines);
            const auto lengths = input |
                std::views::transform(&min_instr_length) |
                std::ranges::to<std::vector>();
            // CHECK_EQ(lengths[0], 3);
            // CHECK_EQ(lengths[1], 2);
            CHECK_EQ(lengths[2], 5);
            CHECK_EQ(lengths[3], 4);
            CHECK_EQ(lengths[4], 1);
            CHECK_EQ(lengths[5], 1);
        }
    }

} /* namespace <anon> */
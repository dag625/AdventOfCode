//
// Created by Dan on 12/1/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <flat_map>

#include "utilities.h"
#include "parse.h"
#include "ranges.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/1
     */

    std::vector<int> get_input(const std::vector<std::string>& lines) {
        return lines | std::ranges::views::transform([](const auto& line) { return parse<int>(line); }) | std::ranges::to<std::vector>();
    }

    struct id_info {
        int id;
        int count = 1;
        id_info(int id) : id{id} {}

        bool operator==(const int other_id) const noexcept { return other_id == id; }
        auto operator<=>(const id_info& rhs) const noexcept { return count <=> rhs.count; }
    };

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        std::vector<id_info> counts;
        for (const int v : input) {
            const auto found = std::find(counts.begin(), counts.end(), v);
            if (found == counts.end()) {
                counts.emplace_back(v);
            }
            else {
                ++found->count;
            }
        }
        std::sort(counts.begin(), counts.end());
        std::reverse(counts.begin(), counts.end());
        const auto retval = counts[0].id * counts[1].id * counts[2].id;
        return std::to_string(retval);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        std::vector<id_info> counts;
        for (const int v : input) {
            const auto found = std::find(counts.begin(), counts.end(), v);
            if (found == counts.end()) {
                counts.emplace_back(v);
            }
            else {
                ++found->count;
            }
        }
        std::sort(counts.begin(), counts.end());
        const auto retval = counts[0].id * counts[1].id * counts[2].id;
        return std::to_string(retval);
    }

    aoc::registration r{2026, 1, part_1, part_2};

    //    TEST_SUITE("2026_day01") {
    //        TEST_CASE("2026_day01:example") {
    //            const std::vector<std::string> lines {
    //
    //            };
    //            const auto input = get_input(lines);
    //
    //        }
    //    }

} /* namespace <anon> */

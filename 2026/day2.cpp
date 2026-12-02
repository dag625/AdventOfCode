//
// Created by Dan on 12/2/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <string_view>
#include <array>

#include "utilities.h"

namespace {

    using namespace aoc;

    constexpr std::string_view WAYPOINTS = "roygbv";

    /*
     See https://adventofcode.com/2026/day/2
     */

    std::string get_input(const std::vector<std::string>& lines) {
        return lines.front();
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        int64_t current = 0;
        size_t travelled = 0;
        for (const char next : input) {
            const auto idx = static_cast<int64_t>(WAYPOINTS.find(next));
            const auto diff = idx - current;
            if (diff > 0) {
                travelled += diff;
            }
            else {
                travelled += diff + WAYPOINTS.size();
            }
            current = idx;
        }
        return std::to_string(travelled);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        std::array<int, WAYPOINTS.size()> counts{};
        for (const char next : input) {
            ++counts[WAYPOINTS.find(next)];
        }
        size_t max_travelled = 0;
        for (const auto c : counts) {
            max_travelled += c * 6;
        }
        max_travelled -= std::count_if(counts.begin(), counts.end(), [](int v){ return v > 0;});
        return std::to_string(max_travelled);
    }

    aoc::registration r{2026, 2, part_1, part_2};

    //    TEST_SUITE("2026_day02") {
    //        TEST_CASE("2026_day02:example") {
    //            const std::vector<std::string> lines {
    //
    //            };
    //            const auto input = get_input(lines);
    //
    //        }
    //    }

} /* namespace <anon> */

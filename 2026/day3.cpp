//
// Created by Dan on 12/3/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <print>

#include "utilities.h"
#include "grid.h"
#include "ranges.h"
#include "point_fmt.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/3
     */

    grid<char> get_input(const std::vector<std::string>& lines) {
        return to_grid(lines);
    }

    int count_rects(const grid<char>& g, bool require_square) {
        auto trees = g.list_positions() |
            std::views::filter([&g](position p){ return g[p] == '#'; }) |
            std::ranges::to<std::vector>();
        std::sort(trees.begin(), trees.end());

        int num_rects = 0;
        for (int i = 0; i < trees.size(); ++i) {
            for (int j = i + 1; j < trees.size() && trees[i].x == trees[j].x; ++j) {
                const int y1 = trees[i].y;
                const int y2 = trees[j].y;
                for (int k = j + 1; k < trees.size(); ++k) {
                    if (trees[k].y == y1) {
                        position last {trees[k].x, y2};
                        for (int l = k + 1; l < trees.size(); ++l) {
                            if (trees[l] == last) {
                                bool is_square = y2 - y1 == trees[k].x - trees[i].x;
                                //std::println("{}:  ({})  ({})  ({})  ({})", (is_square ? "Square" : "Rect  "), trees[i], trees[j], trees[k], trees[l]);
                                num_rects += !require_square || is_square;
                                break;
                            }
                        }
                    }
                }
            }
        }
        return num_rects;
    }

    using square = std::array<position, 4>;

    std::optional<square> check_for_square(const std::vector<position>& trees, int idx1, int idx2, velocity perp) {
        const auto t3 = trees[idx1] + perp;
        const auto t4 = trees[idx2] + perp;
        const auto found3 = std::find(trees.begin() + idx2 + 1, trees.end(), t3);
        const auto found4 = std::find(trees.begin() + idx2 + 1, trees.end(), t4);
        if (found3 != trees.end() && found4 != trees.end()) {
            //std::println("Square:  ({})  ({})  ({})  ({}) with delta ({})", trees[idx1], trees[idx2], *found3, *found4, perp);
            square ret {trees[idx1], trees[idx2], *found3, *found4};
            std::sort(ret.begin(), ret.end());
            return ret;
        }
        else {
            return std::nullopt;
        }
    }

    int count_rotated_squares(const grid<char>& g) {
        auto trees = g.list_positions() |
            std::views::filter([&g](position p){ return g[p] == '#'; }) |
            std::ranges::to<std::vector>();
        std::sort(trees.begin(), trees.end());

        std::vector<square> squares;
        squares.reserve(trees.size());
        for (int i = 0; i < trees.size(); ++i) {
            for (int j = i + 1; j < trees.size(); ++j) {
                const auto vel = to_vel(trees[j] - trees[i]);
                const auto s1 = check_for_square(trees, i, j, vel.rot_l());
                const auto s2 = check_for_square(trees, i, j, vel.rot_r());
                if (s1) {
                    const auto found = std::lower_bound(squares.begin(), squares.end(), *s1);
                    if (found == squares.end() || *found != *s1) {
                        squares.emplace(found, *s1);
                    }
                }
                if (s2) {
                    const auto found = std::lower_bound(squares.begin(), squares.end(), *s2);
                    if (found == squares.end() || *found != *s2) {
                        squares.emplace(found, *s2);
                    }
                }
            }
        }
        return static_cast<int>(squares.size());
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        int num_squares = count_rects(input, true);
        return std::to_string(num_squares);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        int num_squares = count_rotated_squares(input);
        return std::to_string(num_squares);
        //489 too low
    }

    aoc::registration r{2026, 3, part_1, part_2};

    TEST_SUITE("2026_day03") {
        TEST_CASE("2026_day03:example01") {
            const std::vector<std::string> lines {
                "#...#",
                ".....",
                ".....",
                ".....",
                "#...#",
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rects(input, true), 1);
        }
        TEST_CASE("2026_day03:example02") {
            const std::vector<std::string> lines {
                "#.###",
                ".##.#",
                "##.##",
                ".#.#.",
                ".##.#"
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rects(input, true), 1);
        }
        TEST_CASE("2026_day03:example03") {
            const std::vector<std::string> lines {
                "#...#",
                ".....",
                ".....",
                ".....",
                "#...#"
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 1);
        }
        TEST_CASE("2026_day03:example04") {
            const std::vector<std::string> lines {
                ".#...",
                "....#",
                ".....",
                "#....",
                "...#."
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 1);
        }
        TEST_CASE("2026_day03:example05") {
            const std::vector<std::string> lines {
                "#..#..#",
                ".......",
                ".......",
                "#..#..#",
                ".......",
                ".......",
                "#..#..#"
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 6);
        }
        TEST_CASE("2026_day03:example06") {
            const std::vector<std::string> lines {
                "..#....",
                "....#..",
                ".#....#",
                "...#...",
                "#....#.",
                "..#....",
                "....#.."
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 6);
        }
        TEST_CASE("2026_day03:example07") {
            const std::vector<std::string> lines {
                "#.###",
                ".##.#",
                "##.##",
                ".#.#.",
                ".##.#"
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 5);
        }
        TEST_CASE("2026_day03:example08") {
            const std::vector<std::string> lines {
                "#######",
                "#######",
                "#######",
                "#######",
                "#######",
                "#######",
                "#######"
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 196);
        }
        TEST_CASE("2026_day03:example09") {
            const std::vector<std::string> lines {
                "..#..",
                ".....",
                "#...#",
                ".....",
                "..#.."
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 1);
        }
        TEST_CASE("2026_day03:example10") {
            const std::vector<std::string> lines {
                "....#..",
                ".......",
                "#......",
                ".......",
                "......#",
                ".......",
                "..#...."
            };
            const auto input = get_input(lines);
            CHECK_EQ(count_rotated_squares(input), 1);
        }
    }

} /* namespace <anon> */

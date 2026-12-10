//
// Created by Dan on 12/10/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <iostream>
#include <map>
#include <numeric>
#include <print>

#include "utilities.h"
#include "grid.h"
#include "point_fmt.h"
#include "hash_functions.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/10
     */

    std::vector<grid<char>> get_input(const std::vector<std::string>& lines) {
        std::vector<grid<char>> retval;
        for (auto current = lines.begin(); current != lines.end();) {
            const auto end = std::find(current, lines.end(), "");
            const auto s = std::distance(lines.begin(), current);
            const auto e = std::distance(lines.begin(), end);
            retval.push_back(to_grid(current, end));
            current = end != lines.end() ? end + 1 : end;
        }
        return retval;
    }

    std::vector<position> find_robots(const grid<char>& g) {
        return g.list_positions() |
            std::views::filter([&g](const position& p){ return g[p] == '@'; }) |
            std::ranges::to<std::vector>();
    }

    std::vector<position> find_shelters(const grid<char>& g) {
        return g.list_positions() |
            std::views::filter([&g](const position& p){ return g[p] == 'S'; }) |
            std::ranges::to<std::vector>();
    }

    struct robot {
        position pos;
        position prev;
        int traveled = 0;

        robot() = default;
        robot(const position& p) : pos{p}, prev{p} {}
        robot(const position& p, const robot& current) : pos{p}, prev{current.pos}, traveled{current.traveled+1} {}

        auto operator<=>(const robot& other) const noexcept { return traveled <=> other.traveled; };
    };

    std::pair<int, position> distance_to_shelter(const grid<char>& g, const position& start) {
        std::vector<robot> to_check;
        to_check.emplace_back(start);
        while (!to_check.empty()) {
            const auto r = to_check.front();
            to_check.erase(to_check.begin());

            if (g[r.pos] == 'S') {
                return {r.traveled, r.pos};
            }

            const auto ns = g.cardinal_neighbors(r.pos);
            for (const auto& n : ns) {
                if (n != r.prev && g[n] != '#') {
                    to_check.emplace_back(n, r);
                }
            }
            std::sort(to_check.begin(), to_check.end());
        }
        throw std::logic_error{std::format("Failed to find path to shelter for robot starting at {:p}.", start)};
    }

    struct mapping {
        position pos;
        int dist;

        bool operator==(const mapping& rhs) const noexcept { return pos == rhs.pos; }
        auto operator<=>(const mapping& rhs) const noexcept { return pos <=> rhs.pos; }
        bool operator==(const position& rhs) const noexcept { return pos == rhs; }
        auto operator<=>(const position& rhs) const noexcept { return pos <=> rhs; }
    };

    position calculate_all_shelter_distances(const grid<char>& g, const position& shelter, std::vector<mapping>& distances) {
        position retval;

        std::vector<robot> to_check;
        to_check.emplace_back(shelter);
        while (!to_check.empty()) {
            const auto r = to_check.front();
            to_check.erase(to_check.begin());

            distances.emplace_back(r.pos, r.traveled);
            if (g[r.pos] == '@') {
                retval = r.pos;
            }

            const auto ns = g.cardinal_neighbors(r.pos);
            for (const auto& n : ns) {
                if (n != r.prev && g[n] != '#') {
                    to_check.emplace_back(n, r);
                }
            }
        }
        std::sort(distances.begin(), distances.end());
        return retval;
    }

    int find_distance(const std::vector<mapping>& distances, const position& p) {
        return std::lower_bound(distances.begin(), distances.end(), p)->dist;
    }

    int distance_to_shelters(const grid<char>& g) {
        const auto shelters = find_shelters(g);
        std::vector<mapping> distances;
        const auto robots = shelters |
            std::views::transform([&g, &distances](const position& p){ return calculate_all_shelter_distances(g, p, distances); }) |
            std::ranges::to<std::vector>();
        return std::accumulate(robots.begin(), robots.end(), 0,
            [&distances](int tot, const position& p){ return tot + find_distance(distances, p); });
    }

    constexpr std::array<char, 4> DIRS {'D', 'L', 'R', 'U'};

    struct all_robots {
        std::string key;
        //std::string instr;
        int instr_len = 0;
        int worst_remaining = std::numeric_limits<int>::max();
        std::vector<position> robots;

        all_robots() = default;
        all_robots(std::vector<position> rs, const std::vector<mapping>& distances) : robots{std::move(rs)} { regenerate_key(); recalulate_distance(distances); }
        all_robots(const grid<char>& g, const all_robots& prev, const velocity& v, const std::vector<mapping>& distances, ptrdiff_t dir_idx) :
            robots{prev.robots}, instr_len{prev.instr_len+1}//, instr{prev.instr}
        {
            for (auto& p : robots) {
                const auto n = p + v;
                if (g[n] != '#') {
                    p = n;
                }
            }
            //instr += DIRS[dir_idx];
            regenerate_key();
            recalulate_distance(distances);
        }

        void regenerate_key() { key = join(robots, ";", [](const position& p){ return std::format("{:,}", p); }); }
        void recalulate_distance(const std::vector<mapping>& distances) {
            worst_remaining = std::ranges::max(robots | std::views::transform([&distances](const position& p){ return find_distance(distances, p); }));
        }

        [[nodiscard]] bool all_in(const grid<char>& g) const noexcept {
            return std::all_of(robots.begin(), robots.end(),
                [&g](const position& p){ return g[p] == 'S'; });
        }

        [[nodiscard]] int best_possible() const { return instr_len + worst_remaining; }

        auto operator<=>(const all_robots& other) const noexcept {
            if (const auto cmp = best_possible() <=> other.best_possible(); cmp != 0) {
                return cmp;
            }
            else {
                return worst_remaining <=> other.worst_remaining;
            }
        };
    };

    struct heuristic {
        std::vector<position> robots;
        std::vector<position> shelters;
        std::vector<mapping> distances;
        heuristic(const grid<char>& g) {
            shelters = find_shelters(g);
            robots.reserve(shelters.size());
            for (const auto& s : shelters) {
                auto r = calculate_all_shelter_distances(g, s, distances);
                robots.push_back(r);
            }
        }
        heuristic(const heuristic&) = delete;

        [[nodiscard]] all_robots get_init_state() const {
            return {robots, distances};
        }
    };

    struct state {
        std::string key;
        int instr_len;

        state(const all_robots& r) : key{r.key}, instr_len{r.instr_len} {}

        auto operator<=>(const state& other) const noexcept { return key <=> other.key; }
        bool operator==(const all_robots& other) const noexcept { return key == other.key; }
        auto operator<=>(const all_robots& other) const noexcept { return key <=> other.key; }
    };

    int distance_to_all_shelters(const grid<char>& g) {
        const heuristic helper{g};
        std::vector<all_robots> to_check;
        std::vector<state> seen_states;
        to_check.emplace_back(helper.get_init_state());
        seen_states.emplace_back(to_check.front());
        int checks = 0;
        std::optional<int> best;
        while (!to_check.empty()) {
            if constexpr (false) {
                if (checks % 100 == 0) {
                    std::println("At {} checks ({} seen, {} to check):", checks, seen_states.size(), to_check.size());
                    for (const auto& c: to_check | std::views::take(10)) {
                        //std::println("\t{:32} - {:5} = {:5} + {:5} -> {}", c.key, c.best_possible(), c.worst_remaining, c.instr_len, c.instr);
                        std::println("\t{:32} - {:5} = {:5} + {:5}", c.key, c.best_possible(), c.worst_remaining, c.instr_len);
                    }
                    std::cout.flush();
                }
            }

            const auto r = to_check.front();
            to_check.erase(to_check.begin());

            if (r.all_in(g) && (!best || r.instr_len < *best)) {
                best = r.instr_len;
            }

            for (const auto& [idx, dir] : CARDINAL_DIRECTIONS | std::views::enumerate) {
                all_robots new_r {g, r, dir, helper.distances, idx};
                if (!best || *best > new_r.best_possible()) {
                    const auto seen = std::lower_bound(seen_states.begin(), seen_states.end(), new_r);
                    if (seen == seen_states.end() || *seen != new_r) {
                        seen_states.emplace(seen, new_r);
                        const auto pos = std::lower_bound(to_check.begin(), to_check.end(), new_r);
                        to_check.insert(pos, new_r);
                    }
                    else if (seen != seen_states.end() && *seen == new_r && new_r.instr_len < seen->instr_len) {
                        seen->instr_len = new_r.instr_len;
                        const auto pos = std::lower_bound(to_check.begin(), to_check.end(), new_r);
                        to_check.insert(pos, new_r);
                    }
                }
            }
            ++checks;
        }
        if (!best) {
            throw std::logic_error{"Failed to find path to shelter for all robots."};
        }
        return *best;
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto res = std::accumulate(input.begin(), input.end(), 1ll,
            [](int64_t tot, const grid<char>& g) { return tot * distance_to_shelters(g); });
        return std::to_string(res);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto res = std::accumulate(input.begin(), input.end(), 1ll,
            [](int64_t tot, const grid<char>& g) { return tot * distance_to_all_shelters(g); });
        return std::to_string(res);
    }

    aoc::registration r{2026, 10, part_1, part_2};

    TEST_SUITE("2026_day10") {
        TEST_CASE("2026_day10:example1_p2") {
            const std::vector<std::string> lines {
                "###################",
                "#@#...#@....#@....#",
                "#.#.#.#.###.#.#####",
                "#...#.#.#.#.#.#...#",
                "#.#####.#.#.#.#.#.#",
                "#....S#...#S#...#S#",
                "###################"
            };
            const auto input = get_input(lines);
            const auto dist = distance_to_all_shelters(input[0]);
            CHECK_EQ(dist, 21);
        }
        TEST_CASE("2026_day10:example2_p2") {
            const std::vector<std::string> lines {
                "#########################",
                "#@..#.#@....#@..#.#@....#",
                "#.###.#.#####.#.#.#####.#",
                "#.....#.#...#.#.#.#.#...#",
                "#####.#.#.###.###.#.#.###",
                "#....S#....S#....S#....S#",
                "#########################"
            };
            const auto input = get_input(lines);
            const auto dist = distance_to_all_shelters(input[0]);
            CHECK_EQ(dist, 16);
        }
        TEST_CASE("2026_day10:example3_p2") {
            const std::vector<std::string> lines {
                "#########################",
                "#@..#...#@....#.#@......#",
                "#.#.#.#.#.#####.#.#.#####",
                "#.#...#.#.#.....#.#.....#",
                "#.#######.#.###.#.#####.#",
                "#...#...#.#...#.#.#...#.#",
                "#.#.#.###.###.#.#.###.#.#",
                "#.#....S#.....#S#...#..S#",
                "#########################"
            };
            const auto input = get_input(lines);
            const auto dist = distance_to_all_shelters(input[0]);
            CHECK_EQ(dist, 34);
        }
    }

} /* namespace <anon> */

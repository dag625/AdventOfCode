//
// Created by Dan on 12/9/2026.
//

#include <iostream>

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <iostream>
#include <print>
#include <numeric>
#include <unordered_map>
#include <array>
#include <deque>
#include <functional>

#include "utilities.h"
#include "grid.h"
#include "ranges.h"

template <>
struct std::hash<aoc::position> {
    size_t operator()(const aoc::position &p) const noexcept {
        //This will work for this problem.
        return p.x * 1000 + p.y;
    }
};

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/9
     */

    grid<char> get_input(const std::vector<std::string>& lines) {
        return to_grid(lines);
    }

    uint64_t print_time(const char c) {
        switch (c) {
        case '|': return 2;
        case '-': return 3;
        case 'F': return 5;
        case '7': return 7;
        case 'L': return 11;
        case 'J': return 13;
        default: return 0;
        }
    }

    uint64_t print_time(const grid<char>& g) {
        return std::accumulate(g.list_positions().begin(), g.list_positions().end(), 0ull,
            [&g](uint64_t tot, const position& p){ return tot + print_time(g[p]) * (1 + p.x + 1000 * p.y); });
    }

    std::unordered_map<char, std::vector<velocity>> init_trace_dirs() {
        std::unordered_map<char, std::vector<velocity>> retval;
        retval['|'] = {velocity{-1, 0}, velocity{1, 0}};
        retval['-'] = {velocity{0, -1}, velocity{0, 1}};
        retval['F'] = {velocity{0, 1}, velocity{1, 0}};
        retval['7'] = {velocity{0, -1}, velocity{1, 0}};
        retval['L'] = {velocity{-1, 0}, velocity{0, 1}};
        retval['J'] = {velocity{-1, 0}, velocity{0, -1}};
        return retval;
    }

    char get_trace(velocity a, velocity b) {
        using std::swap;
        if (a >= b) { std::swap(a, b); }
        if (a.dx == -1 && a.dy == 0) {
            if (b.dx == 0 && b.dy == -1) {
                return 'F';
            }
            else if (b.dx == 0 && b.dy == 1) {
                return '7';
            }
            else if (b.dx == 1 && b.dy == 0) {
                return '|';
            }
        }
        else if (a.dx == 0 && a.dy == -1) {
            if (b.dx == 0 && b.dy == 1) {
                return '-';
            }
            else if (b.dx == 1 && b.dy == 0) {
                return 'L';
            }
        }
        else if (a.dx == 0 && a.dy == 1) {
            if (b.dx == 1 && b.dy == 0) {
                return 'J';
            }
        }
        return '.';
    }

    const std::vector<velocity>& trace_dirs(const char c) {
        static std::vector<velocity> empty{};
        static std::unordered_map<char, std::vector<velocity>> map = init_trace_dirs();
        if (map.contains(c)) { return map[c]; }
        else return empty;
    }

    constexpr velocity UP {-1, 0};
    constexpr velocity DOWN {1, 0};
    constexpr velocity LEFT {0, -1};
    constexpr velocity RIGHT {0, 1};

    std::optional<std::array<position, 2>> get_trace_neighbors(const grid<char>& g, const position& p) {
        const char trace = g[p];
        if (trace == '-') {
            return std::array{p + LEFT, p + RIGHT};
        }
        else if (trace == '|') {
            return std::array{p + UP, p + DOWN};
        }
        else if (trace == '7') {
            return std::array{p + LEFT, p + DOWN};
        }
        else if (trace == 'F') {
            return std::array{p + RIGHT, p + DOWN};
        }
        else if (trace == 'L') {
            return std::array{p + UP, p + RIGHT};
        }
        else if (trace == 'J') {
            return std::array{p + UP, p + LEFT};
        }
        else {
            return std::nullopt;
        }
    }

    bool find_next_to_fix(grid<char>& g) {
        //Always start from the beginning because we might need to backtrack...
        auto current = g.list_positions().begin();
        bool any_changed = false;
        while (current != g.list_positions().end()) {
            const auto res = g.next_where([](const char c){ return c == '.'; }, current);
            if (res) {
                current = res->first;
                const auto pos = *current;
                const auto to_here = [&g, &pos](const position& p) {
                    const auto& dirs = trace_dirs(g[p]);
                    return std::any_of(dirs.begin(), dirs.end(),
                        [&p, &pos](const velocity& v){ return pos == p + v;});
                };
                const auto n = g.cardinal_neighbors(pos);
                //Find the number of neighbors that can already have traces into this position.
                const auto num_to_here = std::count_if(n.begin(), n.end(), to_here);
                if (num_to_here == 2) {
                    const auto a = std::find_if(n.begin(), n.end(), to_here);
                    const auto b = std::find_if(a + 1, n.end(), to_here);
                    const auto new_val = get_trace(to_vel(pos - *a), to_vel(pos - *b));
                    g[pos] = new_val;
                    any_changed = true;
                }
                else if (num_to_here == 1) {
                    const auto num_traceable = std::count_if(n.begin(), n.end(),
                        [&g](const position& p) { return g[p] == '.'; });
                    if (num_traceable == 1) {
                        //Only one way in and only one way out...
                        const auto out = std::find_if(n.begin(), n.end(),
                            [&g](const position& p) { return g[p] == '.'; });
                        const auto in = std::find_if(n.begin(), n.end(), to_here);
                        const auto new_val = get_trace(to_vel(pos - *in), to_vel(pos - *out));
                        g[pos] = new_val;
                        any_changed = true;
                    }
                }
                else {
                    //Corner cases, literally
                    const auto num_traceable = std::count_if(n.begin(), n.end(),
                        [&g](const position& p) { return g[p] == '.'; });
                    if (num_traceable == 2) {
                        //Only one way in and only one way out...
                        const auto t = n | std::views::filter([&g](const position& p){ return g[p] == '.'; }) | std::ranges::to<std::vector>();
                        const auto new_val = get_trace(to_vel(pos - t[0]), to_vel(pos - t[1]));
                        g[pos] = new_val;
                        any_changed = true;
                    }
                }
                ++current;
            }
            else {
                break;
            }
        }
        return any_changed;
    }

    void fix_damaged(grid<char>& g) {
        while (find_next_to_fix(g)) {}
    }

    struct space {
        std::vector<position> positions;
        int num_ends = 0;
    };

    std::vector<space> find_spaces(const grid<char>& g) {
        std::vector<position> all;
        std::vector<space> retval;
        for (const auto pos : g.list_positions()) {
            if (g[pos] == '.' && !std::ranges::contains(all, pos)) {
                space new_space;
                new_space.positions.push_back(pos);
                all.push_back(pos);
                auto to_check = CARDINAL_DIRECTIONS |
                    std::views::transform([pos](const velocity& v){ return pos + v; }) |
                    std::views::filter([&all, &g](const position& x){ return !std::ranges::contains(all, x) && g.in(x); }) |
                    std::ranges::to<std::deque>();
                while (!to_check.empty()) {
                    const auto c = to_check.front();
                    to_check.pop_front();
                    if (g.in(c) && g[c] == '.' && !std::ranges::contains(new_space.positions, c)) {
                        new_space.positions.push_back(c);
                        all.push_back(c);
                        to_check.append_range(CARDINAL_DIRECTIONS |
                            std::views::transform([c](const velocity& v){ return c + v; }) |
                            std::views::filter([&new_space](const position& x){ return !std::ranges::contains(new_space.positions, x); }));
                    }
                }
                retval.emplace_back(std::move(new_space));
            }
        }
        return retval;
    }

    std::pair<int, bool> get_segment_size(const grid<char>& g, position current) {
        const auto start = current;
        const auto start_n = *get_trace_neighbors(g, current);
        auto prev = g[start_n[0]] != '.' ? start_n[0] : start_n[1];
        bool first = true;
        int size = 0;
        while ((first || start != current) && g[current] != '.') {
            first = false;
            ++size;
            const auto opts = *get_trace_neighbors(g, current);
            // const auto cv = g[current];
            // const auto pv = g[prev];
            // const auto o0v = g[opts[0]];
            // const auto o1v = g[opts[1]];
            auto tmp = current;
            current = opts[0] == prev ? opts[1] : opts[0];
            prev = tmp;
        }
        return {size, start == current};
    }

    bool created_small_loop(const grid<char>& g, position current, const int expected_loop_len) {
        const auto [len, loop] = get_segment_size(g, current);
        return loop && len < expected_loop_len;
    }

    char get_v(const grid<char>& g, const position& p) {
        return g.in(p) ? g[p] : '#';
    }

    template <typename... Chars>
    bool is(const char val, Chars... opts) {
        return ((val == opts) || ...) || (val == '.');
    }

    template <typename... Chars>
    bool is_not(const char val, Chars... opts) {
        return ((val != opts) && ...);
    }

    std::vector<char> possible_traces(grid<char>& g, const position& p) {
        std::vector<char> retval;
        const auto up = p + UP, down = p + DOWN, left = p + LEFT, right = p + RIGHT;
        const char up_v = get_v(g, up), down_v = get_v(g, down), left_v = get_v(g, left), right_v = get_v(g, right);
        if (is_not(up_v, '7', 'F', '|') && is_not(down_v, 'J', 'L', '|') && is(left_v, 'L', 'F', '-') && is(right_v, '7', 'J', '-')) {
            retval.push_back('-');
        }
        if (is(up_v, '7', 'F', '|') && is(down_v, 'J', 'L', '|') && is_not(left_v, 'L', 'F', '-') && is_not(right_v, '7', 'J', '-')) {
            retval.push_back('|');
        }
        if (is_not(up_v, '7', 'F', '|') && is(down_v, 'J', 'L', '|') && is_not(left_v, 'L', 'F', '-') && is(right_v, '7', 'J', '-')) {
            retval.push_back('F');
        }
        if (is_not(up_v, '7', 'F', '|') && is(down_v, 'J', 'L', '|') && is(left_v, 'L', 'F', '-') && is_not(right_v, '7', 'J', '-')) {
            retval.push_back('7');
        }
        if (is(up_v, '7', 'F', '|') && is_not(down_v, 'J', 'L', '|') && is(left_v, 'L', 'F', '-') && is_not(right_v, '7', 'J', '-')) {
            retval.push_back('J');
        }
        if (is(up_v, '7', 'F', '|') && is_not(down_v, 'J', 'L', '|') && is_not(left_v, 'L', 'F', '-') && is(right_v, '7', 'J', '-')) {
            retval.push_back('L');
        }
        return retval;
    }

    using Iter = std::vector<position>::const_iterator;

    bool try_fill(grid<char>& g, const Iter& current, const Iter& end, std::vector<grid<char>>& good_grids, const int expected_loop_len, const size_t id) {
        if (current == end) {
            return true;
        }

        const auto possibilities = possible_traces(g, *current);
        if (!possibilities.empty()) {
            for (const auto& pos : possibilities) {
                g[*current] = pos;
                if (!created_small_loop(g, *current, expected_loop_len)) {
                    bool res = try_fill(g, current+1, end, good_grids, expected_loop_len, id);
                    if (res) {
                        good_grids.push_back(g);
                    }
                }
            }
        }

        g[*current] = '.';
        return false;
    }

    void fill_space(grid<char>& g, const space& s, std::vector<grid<char>>& good_grids, const int expected_loop_len, const size_t id) {
        try_fill(g, s.positions.begin(), s.positions.end(), good_grids, expected_loop_len, id);
    }

    grid<char> fill_spaces(const grid<char>& g, const std::vector<space>& spaces) {
        const int expected_loop_len = static_cast<int>(g.size() - std::count(g.begin(), g.end(), '#'));
        std::vector<grid<char>> grids;
        grids.push_back(g);
        for (const auto& [id, s] : spaces | std::views::enumerate) {
            std::vector<grid<char>> good;
            for (auto& gg : grids) {
                fill_space(gg, s, good, expected_loop_len, id);
            }
            grids.swap(good);
        }

        if (grids.empty()) {
            throw std::logic_error{"No valid grids found."};
        }
        else if (grids.size() > 1) {
            std::println("\nFound {} matching traces!", grids.size());
        }
        //std::println("Trace after filling remaining spaces:");
        //grids.front().display(std::cout, std::nullopt, 1);
        const auto [trace_len, loop] = get_segment_size(grids.front(), {0, 0});
        if (!loop || trace_len != expected_loop_len) {
            throw std::logic_error{std::format(
                "Resulting grid {} a loop and had a trace length of {} versus the expected {}.",
                (loop ? "was" : "wasn't"), trace_len, expected_loop_len)};
        }
        return grids.front();
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        auto input = get_input(lines);
        //input.display(std::cout, std::nullopt, 1);
        fix_damaged(input);
        const auto res = print_time(input);
        //input.display(std::cout, std::nullopt, 1);
        return std::to_string(res);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        auto input = get_input(lines);
        fix_damaged(input);
        const auto spaces = find_spaces(input);
        input = fill_spaces(input, spaces);
        const auto res = print_time(input);
        return std::to_string(res);
    }

    aoc::registration r{2026, 9, part_1, part_2};

    TEST_SUITE("2026_day09") {
        TEST_CASE("2026_day09:example_print_time") {
            const std::vector<std::string> lines {
                "F-7",
                "|#|",
                "L-J"
            };
            const auto input = get_input(lines);
            const auto t = print_time(input);
            CHECK_EQ(t, 50104);
        }
        TEST_CASE("2026_day09:example") {
            const std::vector<std::string> lines {
                "..........",
                ".|.F..|...",
                "..|....-..",
                "...L.F-..J",
                "L...#...-.",
                ".....-...|",
                "..7#L..|..",
                "|.........",
                "..||..-.-.",
                ".........."
            };
            const auto orig = get_input(lines);
            auto final = orig;
            fix_damaged(final);

            const std::vector<std::string> expected_lines {
                "F7F-.....7",
                "|||F..|L..",
                "..||FJL-..",
                "...LJF-..J",
                "L..7#L..-7",
                "F..JF-.F7|",
                "|F7#L..|||",
                "|||F...JLJ",
                "||||..---7",
                "LJLJL----J"
            };
            const auto expected = get_input(expected_lines);
            std::cout << "Generated traces:" << std::endl;
            final.display(std::cout, std::nullopt, 1);
            std::cout << "Expected traces:" << std::endl;
            expected.display(std::cout, std::nullopt, 1);
            std::cout << std::endl;
            CHECK(std::ranges::equal(final.data(), expected.data()));
            CHECK_EQ(print_time(expected), 1853455);
            CHECK_EQ(print_time(final), 1853455);

            const std::vector<std::string> expected_p2_lines {
                "F7F-7F7F-7",
                "|||FJ||L7|",
                "||||FJL-J|",
                "|LJLJF---J",
                "L--7#L---7",
                "F--JF-7F7|",
                "|F7#L7||||",
                "|||F7|LJLJ",
                "|||||L---7",
                "LJLJL----J"
            };
            const auto expected_p2 = get_input(expected_p2_lines);
            const auto spaces = find_spaces(final);
            final = fill_spaces(final, spaces);
            CHECK(std::ranges::equal(final.data(), expected_p2.data()));
            std::println("Expected:  {}", std::string{expected_p2.begin(), expected_p2.end()});
            std::println("Actual:    {}", std::string{final.begin(), final.end()});
            CHECK_EQ(print_time(final), 2663193);
        }
    }

} /* namespace <anon> */

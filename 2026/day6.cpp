//
// Created by Dan on 12/6/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <array>

#include "utilities.h"
#include "parse.h"
#include "ranges.h"
#include "point.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/6
     */

    struct cell {
        int size = 0;
        int id = 0;
        std::array<int, 4> neighbours{};

        bool operator==(const cell& other) const noexcept { return id == other.id; }
        auto operator<=>(const cell& other) const noexcept { return id <=> other.id; }

        bool operator==(const int other_id) const noexcept { return id == other_id; }
        auto operator<=>(const int other_id) const noexcept { return id <=> other_id; }

        void add(int neighbour_id) {
            if (neighbour_id != 0 && std::find(neighbours.begin(), neighbours.end(), neighbour_id) == neighbours.end()) {
                if (size == neighbours.size()) {
                    throw std::out_of_range{"List of neighbors is already full."};
                }
                neighbours[size++] = neighbour_id;
            }
        }

        auto neighbor_range() {
            return neighbours | std::views::take(size);
        }
        [[nodiscard]] auto neighbor_range() const {
            return neighbours | std::views::take(size);
        }
    };

    cell parse_cell(std::string_view line) {
        const auto parts1 = split_no_empty(line, '-');
        const auto parts2 = split_no_empty(parts1[1], ',');
        cell retval{static_cast<int>(parts2.size()), parse<int>(parts1[0]), {}};
        for (const auto& [idx, part] : parts2 | std::views::enumerate) {
            retval.neighbours[idx] = parse<int>(part);
        }
        return retval;
    }

    std::vector<cell> get_input(const std::vector<std::string>& lines) {
        return lines |
            std::views::transform(&parse_cell) |
            std::ranges::to<std::vector>();
    }

    void complete_grid(std::vector<cell>& cells) {
        for (int i = 0; i < cells.size(); ++i) {
            auto& c = cells[i];
            std::vector<cell> to_add;
            to_add.reserve(c.neighbours.size());
            for (const int n : c.neighbours | std::views::take(c.size)) {
                //Can't assume sorted because we are modifying 'cells' in the parent loop.
                const auto found = std::find(cells.begin(), cells.end(), n);
                if (found != cells.end()) {
                    found->add(c.id);
                }
                else { //Not in map
                    to_add.emplace_back(1, n, std::array{c.id, 0, 0, 0});
                }
            }
            cells.insert(cells.end(), to_add.begin(), to_add.end());
        }
        std::sort(cells.begin(), cells.end());
    }

    int remove_edges(std::vector<cell>& cells) {
        cells.erase(std::remove_if(cells.begin(), cells.end(),
            [](const cell& c) { return c.size < 4; }),
            cells.end());
        for (auto& c : cells) {
            auto new_end = std::remove_if(c.neighbours.begin(), c.neighbours.end(),
                [&cells](const int n) {
                    const auto found = std::lower_bound(cells.begin(), cells.end(), n);
                    return found == cells.end() || *found != n;
                });
            c.size = static_cast<int>(std::distance(c.neighbours.begin(), new_end));
            std::for_each(new_end, c.neighbours.end(), [](int& n) { n = 0; });
        }
        return static_cast<int>(cells.size());
    }

    struct vcell {
        int id;
        int distance;

        bool operator==(const int other_id) const noexcept { return id == other_id; }
        auto operator<=>(const vcell& other) const noexcept { return distance <=> other.distance; }
    };

    int calculate_manhattan_dist(const std::vector<cell>& cells, int from, int to) {
        std::vector<vcell> visited, to_visit;
        to_visit.emplace_back(from, 0);
        while (!to_visit.empty()) {
            const auto cid = to_visit.front();
            to_visit.erase(to_visit.begin());
            visited.emplace_back(cid);
            const auto current = std::lower_bound(cells.begin(), cells.end(), cid.id);
            for (const int n : current->neighbours | std::views::take(current->size)) {
                to_visit.emplace_back(from, cid.distance + 1);
            }
            std::sort(to_visit.begin(), to_visit.end());
        }
        return std::find(visited.begin(), visited.end(), to)->distance;
    }

    int find_next(const std::vector<cell>& cells, const int current, const int prev) {
        const auto c = std::lower_bound(cells.begin(), cells.end(), current);
        const auto p = std::lower_bound(cells.begin(), cells.end(), prev);
        if (c == cells.end()) { return 0; }
        const auto c_n = c->neighbor_range();
        const auto next_n = std::ranges::find_if(c_n,
            [&cells, &c, &p, prev](const int id) {
                if (id == prev || id == 0) { return false; } //Don't go backwards
                const auto i = std::lower_bound(cells.begin(), cells.end(), id);
                if (i == cells.end()) { return false; }//Don't go off the grid
                //If any neighbor of the candidate i is a neighbor of the previous node p, then we have turned.
                //We need to filter out the current ID from one of the neighbors list first, otherwise the any_of
                //will always return true;
                return !std::ranges::any_of(i->neighbor_range() | std::views::filter([&c](const int in){ return in != c->id;}),
                    [&p](const int id) { return std::ranges::contains(p->neighbor_range(), id); });
            });
        if (next_n == c_n.end()) { return 0; }
        return *next_n;
    }

    using cell_lines = std::array<std::vector<int>, 4>;

    //Find the cells you reach without turning when starting from 'center'
    cell_lines find_lines(const std::vector<cell>& cells, const int center) {
        cell_lines retval;
        const auto c = std::lower_bound(cells.begin(), cells.end(), center);
        for (const auto& [idx, n] : c->neighbor_range() | std::views::enumerate) {
            int current = n, prev = center, next = 0;
            retval[idx].push_back(n);
            while ((next = find_next(cells, current, prev)) != 0) {
                prev = current;
                current = next;
                retval[idx].push_back(next);
            }
        }
        return retval;
    }

    cell_lines normalize_lines(cell_lines lines, const int size) {
        const int sum = size - 1;
        if (lines[0].size() + lines[2].size() == sum) { std::swap(lines[1], lines[2]); }
        else if (lines[0].size() + lines[3].size() == sum) { std::swap(lines[1], lines[3]); }
        return lines;
    }

    struct intersection {
        int id = 0;
        int idx1 = -1;
        int idx2 = -1;
        int line1 = -1;
        int line2 = -1;
    };

    std::optional<intersection> intersect(const std::vector<int>& a, const std::vector<int>& b) {
        const auto found_a = std::ranges::find_if(a, [&b](const int ai){ return std::ranges::contains(b, ai); });
        if (found_a != a.end()) {
            const auto found_b = std::ranges::find_if(b, [&a](const int bi){ return std::ranges::contains(a, bi); });
            return intersection{*found_a,
                static_cast<int>(std::distance(a.begin(), found_a)),
                static_cast<int>(std::distance(b.begin(), found_b)) };
        }
        else {
            return std::nullopt;
        }
    }

    std::pair<intersection, intersection> find_intersections(const cell_lines& a, const cell_lines& b) {
        std::pair<intersection, intersection> retval{};
        bool found_any = false;
        for (const auto& [ai, a_line] : a | std::views::enumerate) {
            for (const auto& [bi, b_line] : b | std::views::enumerate) {
                const auto met = intersect(a_line, b_line);
                if (met) {
                    if (found_any) {
                        retval.second = *met;
                        retval.second.line1 = static_cast<int>(ai);
                        retval.second.line2 = static_cast<int>(bi);
                        return retval;
                    }
                    else {
                        retval.first = *met;
                        retval.first.line1 = static_cast<int>(ai);
                        retval.first.line2 = static_cast<int>(bi);
                        found_any = true;
                    }
                }
            }
        }
        return retval;
    }

    std::pair<int, int> find_axis(const intersection& i, const int expected_idx, const bool is_pos) {
        //Because of normalize_lines(), if one intersection is at index 0, the other can't be
        //on index 1 as they are the same axis.  Same with the 2/3 pair.
        if (i.line1 == 0 && i.idx1 == expected_idx) {
            return is_pos ? std::pair{0, 1} : std::pair{1, 0};
        }
        else if (i.line1 == 1 && i.idx1 == expected_idx) {
            return is_pos ? std::pair{1, 0} : std::pair{0, 1};
        }
        else if (i.line1 == 2 && i.idx1 == expected_idx) {
            return is_pos ? std::pair{2, 3} : std::pair{3, 2};
        }
        else if (i.line1 == 3 && i.idx1 == expected_idx) {
            return is_pos ? std::pair{3, 2} : std::pair{2, 3};
        }
        throw std::logic_error{"Failed to find reference axis."};
    }

    int get_dist_along_axis(const intersection& a, const intersection& b, const int pos_axis_idx, const int neg_axis_idx) {
        if (a.line1 == pos_axis_idx) {
            return a.idx1 + 1;
        }
        else if (a.line1 == neg_axis_idx) {
            return -(a.idx1 + 1);
        }
        else if (b.line1 == pos_axis_idx) {
            return b.idx1 + 1;
        }
        else if (b.line1 == neg_axis_idx) {
            return -(b.idx1 + 1);
        }
        throw std::logic_error{"Failed to find destination axis."};
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        auto input = get_input(lines);
        complete_grid(input);
        while (remove_edges(input) > 1) {}
        return std::to_string(input[0].id);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        auto input = get_input(lines);
        complete_grid(input);
        const int grid_size = static_cast<int>(std::sqrt(input.size()));
        const auto lines1 = normalize_lines(find_lines(input, 1), grid_size);
        const auto lines2 = normalize_lines(find_lines(input, 2), grid_size);
        const auto lines3 = normalize_lines(find_lines(input, 3), grid_size);
        const auto lines2026 = normalize_lines(find_lines(input, 2026), grid_size);

        constexpr position p1{47,30};
        constexpr position p2{29,59};
        //constexpr position p3{56,35};

        const auto [int12a, int12b] = find_intersections(lines1, lines2);
        //const auto [int23a, int23b] = find_intersections(lines2, lines3);
        //const auto [int13a, int13b] = find_intersections(lines1, lines3);

        const auto [int1Aa, int1Ab] = find_intersections(lines1, lines2026);
        //const auto [int2Aa, int2Ab] = find_intersections(lines2, lines2026);
        //const auto [int3Aa, int3Ab] = find_intersections(lines3, lines2026);

        const auto dx12 = std::abs(p1.x - p2.x) - 1;//-1 corrects for comparing index into lines (which is size/distance - 1) to the actual coordinate distance which is p1.x - p2.x
        const auto dy12 = std::abs(p1.y - p2.y) - 1;//-1 corrects for comparing index into lines (which is size/distance - 1) to the actual coordinate distance which is p1.y - p2.y

        const bool is_x1_pos = p1.x <= p2.x;
        const bool is_y1_pos = p1.y <= p2.y;
        const auto [x1_pos, x1_neg] = find_axis(int12a, dx12, is_x1_pos);
        const auto [y1_pos, y1_neg] = find_axis(int12b, dy12, is_y1_pos);

        position pA = p1;
        pA.x += get_dist_along_axis(int1Aa, int1Ab, x1_pos, x1_neg);
        pA.y += get_dist_along_axis(int1Aa, int1Ab, y1_pos, y1_neg);

        return std::format("{},{}", pA.x, pA.y);
    }

    aoc::registration r{2026, 6, part_1, part_2};

    //    TEST_SUITE("2026_day06") {
    //        TEST_CASE("2026_day06:example") {
    //            const std::vector<std::string> lines {
    //
    //            };
    //            const auto input = get_input(lines);
    //
    //        }
    //    }

} /* namespace <anon> */

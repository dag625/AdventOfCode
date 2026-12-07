//
// Created by Dan on 12/7/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <variant>
#include <array>
#include <print>
#include <iostream>

#include "utilities.h"
#include "parse.h"
#include "point_fmt.h"
#include "ranges.h"
#include "matrix.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/7
     */

    struct delta {
        std::string from;
        velocity offset;
    };

    using between = std::array<std::string, 2>;

    struct instruction {
        std::string name;
        std::variant<position, delta, between> location;

        bool operator==(const std::string& n) const noexcept { return name == n; }
        bool operator==(std::string_view n) const noexcept { return name == n; }
        auto operator<=>(const std::string& n) const noexcept { return name <=> n; }
        auto operator<=>(std::string_view n) const noexcept { return name <=> n; }
        auto operator<=>(const instruction& rhs) const noexcept { return name <=> rhs.name; }
    };

    std::string_view strip_plus(std::string_view str) {
        if (!str.empty() && str.front() == '+') {
            str.remove_prefix(1);
        }
        return str;
    }

    instruction parse_instr(std::string_view input) {
        using namespace std::string_view_literals;
        const auto parts = split_no_empty(input, ' ');
        if (parts[2] == "at"sv) {
            const auto coords = split_no_empty(parts[3], ',');
            return {std::string{parts[0]},
                position{parse<int>(coords[0]), parse<int>(coords[1])}};
        }
        else if (parts[2] == "between"sv) {
            return {
                std::string{parts[0]},
            between{std::string{parts[3]}, std::string{parts[5]}}
            };
        }
        else {
            const auto coords = split_no_empty(parts[2], ',');

            return {
                std::string{parts[0]},
                delta{std::string{parts[4]},
                    {parse<int>(strip_plus(coords[0])), parse<int>(strip_plus(coords[1]))}}
            };
        }
    }

    std::vector<instruction> get_input(const std::vector<std::string>& lines) {
        return lines | std::views::transform(&parse_instr) | std::ranges::to<std::vector>();
    }

    struct location {
        std::string name;
        position pos;

        bool operator==(const std::string& n) const noexcept { return name == n; }
        bool operator==(std::string_view n) const noexcept { return name == n; }
        auto operator<=>(const std::string& n) const noexcept { return name <=> n; }
        auto operator<=>(std::string_view n) const noexcept { return name <=> n; }
        auto operator<=>(const location& rhs) const noexcept { return name <=> rhs.name; }
    };

    class locator {
        std::vector<location> locations;
        const std::vector<instruction>& instructions;
    public:
        locator(const std::vector<instruction>& instrs) : instructions{instrs} {}

        position find(std::string_view name) {
            const auto found = std::lower_bound(locations.begin(), locations.end(), name);
            if (found != locations.end() && *found == name) {
                return found->pos;
            }
            else {
                const auto instr = std::lower_bound(instructions.begin(), instructions.end(), name);
                if (instr != instructions.end()) {
                    const auto pos = std::visit(*this, instr->location);
                    const auto loc = std::lower_bound(locations.begin(), locations.end(), name);
                    if (loc == locations.end() || loc->name != name) {
                        locations.insert(loc, {std::string{name}, pos});
                    }
                    return pos;
                }
                else {
                    throw std::runtime_error{fmt::format("No instruction for '{}'.", name)};
                }
            }
        }

        position operator()(const position& pos) {
            return pos;
        }
        position operator()(const delta& del) {
            const auto from = find(del.from);
            const auto pos = from + del.offset;
            return pos;
        }
        position operator()(const between& bet) {
            const auto from = find(bet[0]);
            const auto to = find(bet[1]);
            auto pos = from + to;
            pos = pos / 2;
            return pos;
        }
    };

    class name_adder {
        std::vector<std::string>& names;
    public:
        name_adder(std::vector<std::string>& names) : names{names} {}
        void operator()(const position& pos) {}
        void operator()(const delta& del) {
            names.push_back(del.from);
        }
        void operator()(const between& bet) {
            names.push_back(bet[0]);
            names.push_back(bet[1]);
        }
    };

    std::vector<std::string> get_names(const std::vector<instruction>& instrs) {
        std::vector<std::string> retval;
        name_adder adder{retval};
        for (const auto& instr : instrs) {
            retval.push_back(instr.name);
            std::visit(adder, instr.location);
        }
        std::sort(retval.begin(), retval.end());
        retval.erase(std::unique(retval.begin(), retval.end()), retval.end());
        return retval;
    }

    class row_adder {
        matrix::row_t x_row;
        matrix::row_t y_row;
        const instruction& instr;
        const std::vector<std::string>& names;

        size_t index_of(const std::string& n) {
            const auto found = std::lower_bound(names.begin(), names.end(), n);
            return std::distance(names.begin(), found);//Assume n is in names here!
        }
    public:
        row_adder(matrix::row_t x, matrix::row_t y, const instruction& i, const std::vector<std::string>& n) : x_row{x}, y_row{y}, instr{i}, names{n} {}
        void operator()() {
            std::visit(*this, instr.location);
        }
        void operator()(const position& pos) {
            const auto self_idx = index_of(instr.name);
            x_row[self_idx] = 1.0;
            x_row[x_row.size() - 1] = pos.x;
            y_row[self_idx] = 1.0;
            y_row[y_row.size() - 1] = pos.y;
        }
        void operator()(const delta& del) {
            const auto self_idx = index_of(instr.name);
            const auto from_idx = index_of(del.from);
            x_row[self_idx] = 1.0;
            x_row[from_idx] = -1.0;
            x_row[x_row.size() - 1] = del.offset.dx;
            y_row[self_idx] = 1.0;
            y_row[from_idx] = -1.0;
            y_row[y_row.size() - 1] = del.offset.dy;
        }
        void operator()(const between& bet) {
            const auto self_idx = index_of(instr.name);
            const auto a_idx = index_of(bet[0]);
            const auto b_idx = index_of(bet[1]);
            x_row[self_idx] = 1.0;
            x_row[a_idx] = -0.5;
            x_row[b_idx] = -0.5;
            y_row[self_idx] = 1.0;
            y_row[a_idx] = -0.5;
            y_row[b_idx] = -0.5;
        }
    };

    std::pair<double, double> find_values_for_name(const matrix& m1, const matrix& m2, const std::string& name, const std::vector<std::string>& names) {
        const auto it = std::lower_bound(names.begin(), names.end(), name);
        const auto col = std::distance(names.begin(), it);
        const auto col1 = m1.col_span(col);
        size_t row = 0;
        for (; row < col1.size(); ++row) {
            if (col1[row] == 1.0) {
                break;
            }
        }
        return {m1[row, m1.num_cols() - 1], m2[row, m2.num_cols() - 1]};
    }

    position to_pos(std::pair<double, double> p) {
        return {static_cast<int>(p.first), static_cast<int>(p.second)};
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        auto input = get_input(lines);
        std::sort(input.begin(), input.end());
        locator loc{input};
        const auto pos = loc.find("SHOVEL");
        return std::format("{:,}", pos);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto names = get_names(input);
        matrix x_eqs {input.size(), names.size() + 1};
        matrix y_eqs {input.size(), names.size() + 1};
        for (int i = 0; i < input.size(); ++i) {
            row_adder{x_eqs.row_span(i), y_eqs.row_span(i), input[i], names}();
        }

        to_reduced_row_echelon(x_eqs);
        to_reduced_row_echelon(y_eqs);

        const auto shovel = to_pos(find_values_for_name(x_eqs, y_eqs, "SHOVEL", names));
        const auto x      = to_pos(find_values_for_name(x_eqs, y_eqs, "X", names));

        return std::format("{:,}", x);
    }

    aoc::registration r{2026, 7, part_1, part_2};

    TEST_SUITE("2026_day07") {
        TEST_CASE("2026_day07:example") {
            const std::vector<std::string> lines {
                "A is at 10606,13707",
                "B is +17,-161 from A",
                "C is -91,+60 from D",
                "E is at 10379,13888",
                "G is +0,-0 from H",
                "SHOVEL is between F and C",
                "F is at 9960,13817",
                "D is between E and B"
            };
            auto input = get_input(lines);
            std::sort(input.begin(), input.end());
            locator loc{input};
            const auto pos = loc.find("SHOVEL");
            CHECK_EQ(pos.x, 10185);
            CHECK_EQ(pos.y, 13797);
        }
    }

} /* namespace <anon> */

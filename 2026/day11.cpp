//
// Created by Dan on 12/11/2026.
//

#include <numeric>

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <optional>
#include <format>
#include <print>
#include <iostream>

#include "utilities.h"
#include "ranges.h"
#include "parse.h"
#include "val_range.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/11
     */

    struct condition {
        bool is_less = true;
        int64_t val = 0;

        [[nodiscard]] bool check(const int64_t acc) const {
            return is_less ? acc < val : acc > val;
        }
        [[nodiscard]] range::list<2> check(const range& r, bool keep_if_good) const {
            const auto good = r.split(val, is_less);
            if (keep_if_good) {
                return good.has_value() ?
                    range::list<2>{*good} :
                    range::list<2>{};
            }
            else {
                return r.remove(good);
            }
        }
    };

    struct instruction {
        bool add = false;
        int64_t val = 0;
        std::optional<condition> cond;

        [[nodiscard]] int64_t invoke(int64_t acc) const {
            if (!cond || cond->check(acc)) {
                return add ? acc + val : val - acc;
            }
            else {
                return acc;
            }
        }
        [[nodiscard]] range::list<4> reverse(const range& acc) const {
            const auto prev = add ? acc.shift(-val) : acc.shift(-val).negate();
            /*
             * If there's a condition, we want to return:
             *      acc  - If acc doesn't satisfy the condition, then it could have been passed through.
             *      prev - If prev does satisfy the condition, then it could have been produced.
             * Note that potentially neither case could be true!
             */
            range::list<4> retval;
            if (!cond) {
                retval.push_back(prev);
            }
            else {
                retval.append_range(cond->check(acc, false));
                retval.append_range(cond->check(prev, true));
                std::sort(retval.begin(), retval.end());
                retval.erase(merge_ranges(retval.begin(), retval.end()), retval.end());
            }
            return retval;
        }
    };

    std::optional<condition> parse_cond(const std::vector<std::string_view>& parts) {
        if (parts.size() == 9) {
            using namespace std::string_view_literals;
            return condition{
                parts[7] == "<"sv,
                parse<int64_t>(parts[8])
            };
        }
        else {
            return std::nullopt;
        }
    }

    instruction parse_instr(std::string_view line) {
        const auto parts = split_no_empty(line, ' ');
        using namespace std::string_view_literals;
        bool add = parts[3] == "+"sv;
        return {
            add,
            parse<int64_t>(add ? parts[4] : parts[2]),
            parse_cond(parts)
        };
    }

    std::vector<instruction> get_input(const std::vector<std::string>& lines) {
        return lines | std::views::transform(&parse_instr) | std::ranges::to<std::vector>();
    }

    using instr_ptr = std::vector<instruction>::const_iterator;

    int64_t run(int64_t acc, const instr_ptr& begin, const instr_ptr& end) {
        for (auto current = begin; current != end; ++current) {
            acc = current->invoke(acc);
        }
        return acc;
    }

    std::vector<range> run_backwards(int64_t acc, const instr_ptr& begin, const instr_ptr& end) {
        const auto rbegin = std::reverse_iterator(end);
        const auto rend = std::reverse_iterator(begin);
        std::vector<range> retval;
        retval.emplace_back(acc);
        for (auto current = rbegin; current != rend; ++current) {
            std::vector<range> next;
            for (const auto v : retval) {
                const auto ns = current->reverse(v);
                const auto pos = next.insert(next.end(), ns.begin(), ns.end());
                std::inplace_merge(next.begin(), pos, next.end());
                next.erase(merge_ranges(next.begin(), next.end()), next.end());
                //This line is faster in debug, but not release:
                //next.erase(next.begin() + std::distance(next.data(), merge_ranges(next.data(), next.data() + next.size())), next.end());
            }
            //std::println("{:6} ranges at instruction with value {}", next.size(), current->val); std::cout.flush();
            retval.swap(next);
        }
        return retval;
    }

    size_t count_in_ranges(const std::vector<range>& rs) {
        return std::accumulate(rs.begin(), rs.end(), size_t{0},
            [](size_t tot, const range& r){ return tot + r.size(); });
    }

    constexpr int64_t START = 2026;

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto res = run(START, input.begin(), input.end());
        return std::to_string(res);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto res = run_backwards(START, input.begin(), input.end());
        return std::to_string(count_in_ranges(res));
    }

    aoc::registration r{2026, 11, part_1, part_2};

    range::list<2> test_merge_ranges(const range& a, const range& b) {
        range::list<2> retval {a, b};
        std::sort(retval.begin(), retval.end());
        retval.erase(merge_ranges(retval.begin(), retval.end()), retval.end());
        return retval;
    }

    void test_instr_reverse(std::string_view name, bool add, int64_t val, std::optional<condition> cond, const range& in, std::optional<range> er1 = std::nullopt, std::optional<range> er2 = std::nullopt) {
        instruction i{add, val, cond};
        const size_t expected_size = static_cast<size_t>(er1.has_value()) + er2.has_value();
        const auto ir = i.reverse(in);
        CHECK_MESSAGE(ir.size() == expected_size, std::format("Reverse Instruction Test {}:  Size {} was not the expected value {}", name, ir.size(), expected_size));
        if (er1 && !ir.empty()) {
            CHECK_MESSAGE(ir[0] == *er1, std::format("Reverse Instruction Test {}:  1st range {} was not the expected range {}", name, ir[0], *er1));
            //CHECK_EQ(ir[0], *er1);
            if (er2 && ir.size() > 1) {
                CHECK_MESSAGE(ir[1] == *er2, std::format("Reverse Instruction Test {}:  2nd range {} was not the expected range {}", name, ir[1], *er2));
            }
        }
    }

    TEST_SUITE("2026_day11") {
        TEST_CASE("2026_day11:example") {
            const std::vector<std::string> lines {
                "acc = acc + 48 if acc < 460",
                "acc = 1538 - acc",
                "acc = 2109 - acc if acc > 1055",
                "acc = acc + 513",
                "acc = acc + -8 if acc > 1554",
                "acc = 3937 - acc",
                "acc = 4773 - acc if acc > 2385",
                "acc = acc + 1 if acc > 2380",
                "acc = 4765 - acc if acc < 2382",
                "acc = acc + -1 if acc < 2384",
                "acc = 4769 - acc if acc < 2385",
                "acc = acc + -359"
            };
            const auto input = get_input(lines);
            const auto res = run_backwards(START, input.begin(), input.end());
            const auto count = count_in_ranges(res);
            CHECK_EQ(count, 40);
        }

        TEST_CASE("2026_day11:test_merge_ranges_1") {
            const auto t1 = test_merge_ranges({1, 10}, {20, 30});
            CHECK_EQ(t1.size(), 2);
            CHECK_EQ(t1[0], range{1, 10});
            CHECK_EQ(t1[1], range{20, 30});
        }

        TEST_CASE("2026_day11:test_merge_ranges_2") {
            const auto t2 = test_merge_ranges({1, 10}, {11, 20});
            CHECK_EQ(t2.size(), 1);
            CHECK_EQ(t2[0], range{1, 20});
        }

        TEST_CASE("2026_day11:test_merge_ranges_3") {
            const auto t3 = test_merge_ranges({1, 10}, {10, 20});
            CHECK_EQ(t3.size(), 1);
            CHECK_EQ(t3[0], range{1, 20});
        }

        TEST_CASE("2026_day11:test_merge_ranges_4") {
            const auto t4 = test_merge_ranges({1, 10}, {5, 20});
            CHECK_EQ(t4.size(), 1);
            CHECK_EQ(t4[0], range{1, 20});
        }

        TEST_CASE("2026_day11:test_merge_ranges_5") {
            const auto t5 = test_merge_ranges({1, 20}, {5, 15});
            CHECK_EQ(t5.size(), 1);
            CHECK_EQ(t5[0], range{1, 20});
        }

        TEST_CASE("2026_day11:test_merge_ranges_6") {
            const auto t6 = test_merge_ranges({1, 10}, {-10, 5});
            CHECK_EQ(t6.size(), 1);
            CHECK_EQ(t6[0], range{-10, 10});
        }

        TEST_CASE("2026_day11:test_merge_ranges_7") {
            const auto t7 = test_merge_ranges({1, 10}, {-10, 1});
            CHECK_EQ(t7.size(), 1);
            CHECK_EQ(t7[0], range{-10, 10});
        }

        TEST_CASE("2026_day11:test_merge_ranges_8") {
            const auto t8 = test_merge_ranges({1, 10}, {-10, 0});
            CHECK_EQ(t8.size(), 1);
            CHECK_EQ(t8[0], range{-10, 10});
        }

        TEST_CASE("2026_day11:test_merge_ranges_9") {
            const auto t9 = test_merge_ranges({1, 10}, {-10, -1});
            CHECK_EQ(t9.size(), 2);
            CHECK_EQ(t9[0], range{-10, -1});
            CHECK_EQ(t9[1], range{1, 10});
        }

        TEST_CASE("2026_day11:instr_rev_1") {
            test_instr_reverse("Add 5 None", true, 5, std::nullopt, {1, 10}, range{-4, 5});
        }

        TEST_CASE("2026_day11:instr_rev_2") {
            test_instr_reverse("Min 5 None", false, 5, std::nullopt, {-5, 4}, range{1, 10});
        }

        TEST_CASE("2026_day11:instr_rev_3") {
            test_instr_reverse("Add 5 No-op", true, 5, condition{true, 100}, {1, 10}, range{-4, 5});
        }

        TEST_CASE("2026_day11:instr_rev_4") {
            test_instr_reverse("Add 5 <0", true, 5, condition{true, 0}, {1, 10}, range{-4, -1}, range{1, 10});
        }

        TEST_CASE("2026_day11:instr_rev_5") {
            test_instr_reverse("Add 5 <6", true, 5, condition{true, 6}, {1, 10}, range{-4, 10});
        }

        TEST_CASE("2026_day11:instr_rev_6") {
            test_instr_reverse("Add 20 <0", true, 20, condition{true, 6}, {1, 10}, range{-14, -11}, range{1, 10});
        }
    }

} /* namespace <anon> */


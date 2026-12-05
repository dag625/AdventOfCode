//
// Created by Dan on 12/5/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <memory>
#include <format>
#include <numeric>
#include <print>
#include <deque>

#include "utilities.h"
#include "parse.h"
#include "ranges.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/5
     */

    constexpr std::string_view EMPTY_INPUT = "0";

    struct instruction {
        instruction(std::string desc) : description{std::move(desc)} {}
        std::string description;

        virtual ~instruction() = default;
        [[nodiscard]] virtual std::string invoke(std::string_view input) const = 0;
    };

    using instr_ptr = std::unique_ptr<instruction>;
    using instr_list = std::vector<instr_ptr>;

    class append_instruction : public instruction {
        char m_char;
    public:
        append_instruction(char c) : instruction{std::format("Append '{}'", c)}, m_char{c} {}
        [[nodiscard]] std::string invoke(std::string_view input) const override {
            if (input == EMPTY_INPUT) {
                return std::string{m_char};
            }
            else {
                std::string retval {input};
                retval += m_char;
                return retval;
            }
        }
    };

    class multiply_instruction : public instruction {
        char m_char;
    public:
        multiply_instruction(char c) : instruction{std::format("Multiply by '{}'", c)}, m_char{c} {}
        [[nodiscard]] std::string invoke(std::string_view input) const override {
            if (input == EMPTY_INPUT) {
                return std::string{input};
            }
            else {
                auto val = parse<uint64_t>(input);
                val *= m_char - '0';
                return std::to_string(val);
            }
        }
    };

    class divide_instruction : public instruction {
        char m_char;
    public:
        divide_instruction(char c) : instruction{std::format("Divide by '{}'", c)}, m_char{c} {}
        [[nodiscard]] std::string invoke(std::string_view input) const override {
            if (input == EMPTY_INPUT) {
                return std::string{input};
            }
            else {
                auto val = parse<uint64_t>(input);
                val /= m_char - '0';
                return std::to_string(val);
            }
        }
    };

    class replace_instruction : public instruction {
        char m_from;
        char m_to;
    public:
        replace_instruction(char from, char to) : instruction{std::format("Replace '{}' with '{}'", from, to)}, m_from{from}, m_to {to} {}
        [[nodiscard]] std::string invoke(std::string_view input) const override {
            std::string retval {input};
            std::replace(retval.begin(), retval.end(), m_from, m_to);
            return retval;
        }
    };

    struct octal_instruction : public instruction {
        octal_instruction() : instruction{"Octal"} {}
        [[nodiscard]] std::string invoke(std::string_view input) const override {
            if (input == EMPTY_INPUT) {
                return std::string{input};
            }
            else {
                auto val = parse<uint64_t>(input);
                std::string retval;
                retval.resize(std::numeric_limits<uint64_t>::digits10);
                const auto res = std::to_chars(retval.data(), retval.data() + retval.size(), val, 8);
                retval.resize(std::distance(retval.data(), res.ptr));
                return retval;
            }
        }
    };

    struct backscpare_instruction : public instruction {
        backscpare_instruction() : instruction{"Backspace"} {}
        [[nodiscard]] std::string invoke(std::string_view input) const override {
            std::string retval {input};
            retval.resize(retval.size() - 1);
            if (retval.empty()) { retval += '0'; }
            return retval;
        }
    };

    instr_ptr parse_instr(std::string_view input) {
        input = input.substr(1, input.size() - 2);//Remove brackets
        using namespace std::string_view_literals;
        if (input == "oct"sv) {
            return std::make_unique<octal_instruction>();
        }
        else if (input == "bksp"sv) {
            return std::make_unique<backscpare_instruction>();
        }
        else if (input.front() == '*') {
            return std::make_unique<multiply_instruction>(input.back());
        }
        else if (input.front() == '/') {
            return std::make_unique<divide_instruction>(input.back());
        }
        else if (input.size() > 1) {
            return std::make_unique<replace_instruction>(input.front(), input.back());
        }
        else {
            return std::make_unique<append_instruction>(input.front());
        }
    }

    instr_list get_input(const std::vector<std::string>& lines) {
        const auto instr_strs = split_no_empty(lines.front(), ' ');
        return instr_strs | std::views::transform(&parse_instr) | std::ranges::to<std::vector>();
    }

    struct step {
        std::string display;
        int num_steps = 0;

        bool operator==(const step& rhs) const noexcept = default;
        auto operator<=>(const step& rhs) const noexcept= default;
    };

    void calculate_sum_of_possible(const std::string& input, const int step_num, const int max_num_steps, const instr_list& instrs, std::vector<step>& memo) {
        step current {input, step_num};
        const auto found = std::lower_bound(memo.cbegin(), memo.cend(), current);
        if (found != memo.cend() && *found == current) { return; }

        auto val = parse<uint64_t>(input);
        if (step_num < max_num_steps) {
            for (const auto& instr : instrs) {
                const auto next = instr->invoke(input);
                //std::println("Got {} from {} after {} in {} steps.", next, input, instr->description, step_num + 1);
                calculate_sum_of_possible(next, step_num + 1, max_num_steps, instrs, memo);
            }
        }
        const auto pos = std::lower_bound(memo.cbegin(), memo.cend(), current);
        if (pos == memo.cend() || *pos != current) {
            memo.insert(pos, current);
        }
    }

    uint64_t calculate_sum_of_possible(const std::string& input, const int max_num_steps, const instr_list& instrs) {
        std::vector<step> memo;
        calculate_sum_of_possible(input, 0, max_num_steps, instrs, memo);
        auto values = memo |
            std::views::transform([](const step& s){ return parse<uint64_t>(s.display); }) |
            std::ranges::to<std::vector>();
        std::sort(values.begin(), values.end());
        values.erase(std::unique(values.begin(), values.end()), values.end());
        const auto retval = std::accumulate(values.cbegin(), values.cend(), uint64_t{});
        return retval;
    }

    void calculate_sum_of_possible_no_limit(const std::string& input, const int step_num, const int max_length, const instr_list& instrs, std::vector<step>& memo) {
        step current {input};
        const auto found = std::lower_bound(memo.cbegin(), memo.cend(), current);
        if (found != memo.cend() && *found == current) { return; }

        for (const auto& instr : instrs) {
            const auto next = instr->invoke(input);
            if (next.size() <= max_length && next != input) {
                std::println("Got {} from {} after {} in {} steps.", next, input, instr->description, step_num + 1);
                calculate_sum_of_possible_no_limit(next, step_num + 1, max_length, instrs, memo);
            }
        }
        const auto pos = std::lower_bound(memo.cbegin(), memo.cend(), current);
        if (pos == memo.cend() || *pos != current) {
            memo.insert(pos, current);
        }
    }

    uint64_t calculate_sum_of_possible_no_limit(const std::string& input, const int max_length, const instr_list& instrs) {
        std::vector<std::string> found;
        std::deque<std::string> to_check;
        to_check.push_back(input);
        while (!to_check.empty()) {
            for (const auto& instr : instrs) {
                const auto next = instr->invoke(to_check.front());
                if (next.size() <= max_length && next != to_check.front()) {
                    const auto pos = std::lower_bound(found.begin(), found.end(), next);
                    if (pos == found.end() || *pos != next) {
                        found.insert(pos, next);
                        to_check.push_back(next);
                    }
                }
            }
            to_check.erase(to_check.begin());
        }
        const auto nums = found |
            std::views::transform(&parseu64) |
            std::ranges::to<std::vector>();
        const auto retval = std::accumulate(nums.cbegin(), nums.cend(), uint64_t{});
        return retval;
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto sum = calculate_sum_of_possible(std::string{EMPTY_INPUT}, 3, input);
        return std::to_string(sum);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto sum = calculate_sum_of_possible_no_limit(std::string{EMPTY_INPUT}, 4, input);
        return std::to_string(sum);
    }

    aoc::registration r{2026, 5, part_1, part_2};

    TEST_SUITE("2026_day05") {
        TEST_CASE("2026_day05:example") {
            const std::vector<std::string> lines {
                "[9] [*9] [/2] [1->9] [oct] [bksp]"
            };
            const auto input = get_input(lines);
            const auto sum = calculate_sum_of_possible(std::string{EMPTY_INPUT}, 3, input);
            CHECK_EQ(sum, 4268);
        }
    }

} /* namespace <anon> */

//
// Created by Dan on 12/8/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <iostream>
#include <print>

#include "utilities.h"
#include "parse.h"

namespace {

    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/8
     */

    struct seed_info {
        std::string seed;
        size_t start;
        size_t length;
    };

    std::string_view last_part(std::string_view input) {
        const auto parts = split_by_all_no_empty(input, ": ");
        return parts.back();
    }

    seed_info get_input(const std::vector<std::string>& lines) {
        return {
            std::string{last_part(lines[0])},
            parse<size_t>(last_part(lines[1])),
            parse<size_t>(last_part(lines[2]))
        };
    }

    std::string iterate(std::string_view input, int step) {
        std::string retval {input};
        const auto orig_size = static_cast<ptrdiff_t>(retval.size());
        retval.append(retval.begin() + step, retval.begin() + step + step + 1);
        std::reverse(retval.begin() + orig_size, retval.end());
        return retval;
    }

    /*
    Define N as the 1-based "row" number
    Define Offset(N) = (N * (N - 1)) / 2
    Define S = the length of the seed

    The string is composed of the seed and then "rows", with the offset to row N given by Offset(N).  So the index
    to the start of row N is (SeedLen + Offset(N)).

    If you're in row N (1-based), then the last element (because of the reversal step in the construction algorithm)
    of that row is the Nth element of the generated string.  The Nth element of the generated string is in the Mth row,
    where M<N.  Using this we can go back until we hit the seed.

    What is N given the index into the string I (0-based, adjusted for seed length S so that 0 is the first element in
    row 1)?  Because I is in row N, it also has to be before the first element of row N+1, so:
        (N * (N - 1)) / 2 <= I < (N * (N + 1)) / 2

    This gives us two equations:
        N^2 - N - 2 * I <= 0
        N^2 + N - 2 * I > 0

    Solving the quadratic equations (setting the inequality aside for the moment) respectively gives:
        N = (1 +/- sqrt(1 + 8 * I)) / 2
        N = (-1 +/- sqrt(1 + 8 * I)) / 2

    The square roots above are real since we only want to consider I>=0 (as we defined it as adjusting for the seed
    length).  The sqrt() will also always be >=1, and the - in the +/- isn't useful (and will mostly result in N
    being negative which is irrelevant since N>0).  By inspection, taking the floor() of the first equation gives
    the N as we have defined it, e.g. the row N any index I is in is:
        N = floor((sqrt(1 + 8 * I) + 1) / 2)

    If I is the Kth element of row N, what is K?  It is (with N a function of I from above):
        K = I - Offset(N) = I - (N * (N - 1)) / 2

    Because the password algorithm adds a row by reversing the string appended to the end, the non-adjusted index
    int the password of the *last* element of row N is N.  So the Kth element of row N will be (N - 1 - K) elements
    after the last element in the row.  As each row has N elements, the first element in the row (K=0) will be drawn
    (N-1) elements after the last element in the row, and the last element in the row has K=N-1.
    */
    char find_index(const seed_info& info, size_t index) {
        const auto size = info.seed.size();
        while (index >= size) {
            const auto I = index - size;
            const auto N = static_cast<size_t>(std::floor((std::sqrt(1.0 + 8.0 * static_cast<double>(I)) + 1.0) / 2.0));
            const auto K = I - (N * (N - 1)) / 2;
            const auto from_last = N - 1 - K;
            index = N + from_last - 1;
        }
        return info.seed[index];
    }

    std::string find_password(const seed_info& info, const size_t offset = 0) {
        std::string pass;
        const auto actual_start = info.start + offset - 1;//Seed info is 1-based!
        for (auto i = actual_start; i < actual_start + info.length; ++i) {
            pass += find_index(info, i);
        }
        return pass;
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        std::string buffer = input.seed;
        for (int step = 0; buffer.size() < input.start + input.length; ++step) {
            buffer = iterate(buffer, step);
        }
        const auto pass = buffer.substr(input.start - 1, input.length);
        // const auto alt = find_password(input);
        // std::println("Buffered  {}", pass);
        // std::println("Iterative {}", alt);
        return pass;
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        constexpr auto OFFSET = 100000000000000ull;
        const auto pass = find_password(input, OFFSET);
        return pass;
    }

    aoc::registration r{2026, 8, part_1, part_2};

    TEST_SUITE("2026_day08") {
        TEST_CASE("2026_day08:example") {
            const std::vector<std::string> lines {
                "Seed: abcde",
                "Password start: 60",
                "Password length: 8"
            };
            const auto input = get_input(lines);
            std::string pass = input.seed;
            for (int step = 0; pass.size() < input.start + input.length; ++step) {
                pass = iterate(pass, step);
                std::cout << "Step " << (step + 1) << ":  Length = " << pass.size() << std::endl;
            }
            std::cout << pass << std::endl;
            const auto answer = pass.substr(input.start - 1, input.length);
            std::cout << std::string(input.start - 1, ' ') << answer << std::endl;
            CHECK_EQ(answer, "dceacbed");

            std::string alt = find_password(input);
            CHECK_EQ(alt, "dceacbed");
        }
    }

} /* namespace <anon> */

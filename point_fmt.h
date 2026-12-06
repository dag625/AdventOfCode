//
// Created by Daniel Garcia on 12/3/2026.
//

#ifndef ADVENTOFCODE_POINT_FMT_H
#define ADVENTOFCODE_POINT_FMT_H

#include "point.h"

#include <format>

template <>
struct std::formatter<aoc::position> {
    constexpr auto parse(std::format_parse_context& ctx) {
        auto it = ctx.begin();
        if (it != ctx.end() && *it != '}') {
            throw std::format_error{"Invalid format specifier for Point"};
        }
        return it;
    }

    // Format the object (runtime)
    auto format(const aoc::position& p, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}, {}", p.x, p.y);
    }
};

template <>
struct std::formatter<aoc::velocity> {
    constexpr auto parse(std::format_parse_context& ctx) {
        auto it = ctx.begin();
        if (it != ctx.end() && *it != '}') {
            throw std::format_error{"Invalid format specifier for Point"};
        }
        return it;
    }

    // Format the object (runtime)
    auto format(const aoc::velocity& p, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "{}, {}", p.dx, p.dy);
    }
};

#endif //ADVENTOFCODE_POINT_FMT_H

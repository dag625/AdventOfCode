//
// Created by Daniel Garcia on 12/3/2026.
//

#ifndef ADVENTOFCODE_POINT_FMT_H
#define ADVENTOFCODE_POINT_FMT_H

#include "point.h"

#include <format>

class point_formatter_base {
    char open_paren = '\0';
    char close_paren = '\0';
    bool space_between = true;
public:
    constexpr auto parse(std::format_parse_context& ctx, std::string_view type_name) {
        auto it = ctx.begin();
        for (; it != ctx.end() && *it != '}'; ++it) {
            if (*it == ',') {
                space_between = false;
            }
            else if (*it == 'p') {
                open_paren = '(';
                close_paren = ')';
            }
            else if (*it == 's') {
                open_paren = '[';
                close_paren = ']';
            }
            else if (*it == 'a') {
                open_paren = '<';
                close_paren = '>';
            }
            else if (*it == 'b') {
                open_paren = '{';
                close_paren = '}';
            }
            else {
                throw std::format_error{std::format("Invalid format specifier character '{}' for {}.", *it, type_name)};
            }
        }
        return it;
    }

    // Format the object (runtime)
    auto format(const int x, const int y, std::format_context& ctx) const {
        if (open_paren != '\0') {
            if (space_between) {
                return std::format_to(ctx.out(), "{}{}, {}{}", open_paren, x, y, close_paren);
            }
            else {
                return std::format_to(ctx.out(), "{}{},{}{}", open_paren, x, y, close_paren);
            }
        }
        else {
            if (space_between) {
                return std::format_to(ctx.out(), "{}, {}", x, y);
            }
            else {
                return std::format_to(ctx.out(), "{},{}", x, y);
            }
        }
    }
};

template <>
struct std::formatter<aoc::position> : public point_formatter_base {
    constexpr auto parse(std::format_parse_context& ctx) {
        return point_formatter_base::parse(ctx, "position");
    }

    auto format(const aoc::position& p, std::format_context& ctx) const {
        return point_formatter_base::format(p.x, p.y, ctx);
    }
};

template <>
struct std::formatter<aoc::velocity> : public point_formatter_base {
    constexpr auto parse(std::format_parse_context& ctx) {
        return point_formatter_base::parse(ctx, "velocity");
    }

    auto format(const aoc::velocity& p, std::format_context& ctx) const {
        return point_formatter_base::format(p.dx, p.dy, ctx);
    }
};

#endif //ADVENTOFCODE_POINT_FMT_H

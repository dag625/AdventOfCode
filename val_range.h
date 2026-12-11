//
// Created by Daniel Garcia on 12/11/2026.
//

#ifndef ADVENTOFCODE_VAL_RANGE_H
#define ADVENTOFCODE_VAL_RANGE_H

#include "inplace_vector.h"

#include <vector>
#include <format>

namespace aoc {

    struct range {
        int64_t first;
        int64_t last;

        template <size_t Cap>
        //using list = inplace_vector<range, Cap>;
        using list = std::vector<range>;

        range() = default;
        range(int64_t value) : first{value}, last{value} {}
        range(int64_t first, int64_t last) : first{first}, last{last} {}

        [[nodiscard]] size_t size() const noexcept { return last - first + 1; }

        bool merge(const range& other) {
            //Given range contains this range
            if (other.first <= first && other.last >= last) {
                first = other.first;
                last = other.last;
                return true;
            }
            //Given range is contained by this range
            else if (other.first > first && other.last < last) {
                return true;
            }
            //Given range starts before and ends in this range (or the given range immediately precedes this range)
            else if (other.first < first && other.last >= first - 1 && other.last <= last) {
                first = other.first;
                return true;
            }
            //Given range starts in and ends after this range (or the given range immediately follows this range)
            else if (other.first >= first && other.first <= last + 1 && other.last > last) {
                last = other.last;
                return true;
            }
            return false;
        }

        [[nodiscard]] range shift(const int64_t offset) const {
            return {first + offset, last + offset};
        }

        range& negate() { const auto tmp = -first; first = -last; last = tmp; return *this; }
        [[nodiscard]] range negate() const { return {-last, -first}; }

        [[nodiscard]] std::optional<range> split(const int64_t val, bool keep_less) const {
            if (keep_less) {
                if (last < val) {
                    return *this;
                }
                else if (first < val) {
                    return range{first, val - 1};
                }
            }
            else { // == keep_greater; no equality
                if (first > val) {
                    return *this;
                }
                else if (last > val) {
                    return range{val + 1, last};
                }
            }
            return std::nullopt;
        }

        [[nodiscard]] list<2> remove(const std::optional<range>& to_remove) const {
            if (to_remove.has_value()) {
                //Given range contains this range
                if (to_remove->first <= first && to_remove->last >= last) {
                    return {};
                }
                //Given range is contained by this range
                else if (to_remove->first > first && to_remove->last < last) {
                    return {{first, to_remove->first - 1}, {to_remove->last + 1, last}};
                }
                //Given range starts before (or at the same place as) and ends in this range
                else if (to_remove->first <= first && to_remove->last > first && to_remove->last < last) {
                    return {{to_remove->last + 1, last}};
                }
                //Given range starts in and ends after (or at the same place as) this range
                else if (to_remove->first > first && to_remove->first <= last && to_remove->last >= last) {
                    return {{first, to_remove->first - 1}};
                }
            }
            return {*this};
        }

        bool operator==(const range &rhs) const noexcept = default;
        auto operator<=>(const range &rhs) const noexcept = default;
    };

    template <typename Iter> requires requires (Iter i) { { *i } -> std::convertible_to<range>; }
    Iter merge_ranges(Iter begin, const Iter& end) {
        //Assume [begin, end) is sorted.
        if (begin == end) { return begin; } //Empty list!
        auto last = end;
        for (auto current = begin; current != last - 1;) {
            if (current->merge(*(current + 1))) {
                std::rotate(current + 1, current + 2, last);
                --last;
            }
            else {
                ++current;
            }
        }
        return last;
    }

} /* namespace aoc */

template <>
struct std::formatter<aoc::range> {
    constexpr auto parse(std::format_parse_context& ctx) {
        auto it = ctx.begin();
        if (it != ctx.end() && *it != '}') {
            throw std::format_error("Invalid format specifier for range.");
        }
        return it;
    }

    auto format(const aoc::range& r, std::format_context& ctx) const {
        return std::format_to(ctx.out(), "[{}, {}]", r.first, r.last);
    }
};

namespace aoc {

    inline std::ostream& operator<<(std::ostream& os, const range& r) {
        os << std::format("{}", r);
        return os;
    }

} /* namespace aoc */

#endif //ADVENTOFCODE_VAL_RANGE_H

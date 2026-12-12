//
// Created by Dan on 12/12/2026.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>
#include <array>
#include <numbers>
#include <print>

#include "utilities.h"
#include "grid.h"
#include "grid_dijkstra.h"
#include "node_dijkstra.h"
#include "point_fmt.h"

namespace {
    using namespace aoc;

    /*
     See https://adventofcode.com/2026/day/12
     */

    struct room {
        char name;
        grid<char> recursive;
        grid<char> mundane;
    };

    using line_iter = std::vector<std::string>::const_iterator;

    room parse_room(line_iter& begin, const line_iter& end) {
        using namespace std::string_view_literals;
        const char name = begin->at(6);

        begin += 2;
        auto rec_end = std::find(begin, end, ""sv);
        auto recursive = to_grid(begin, rec_end);

        begin = rec_end + 1;
        auto mun_end = std::find(begin, end, ""sv);
        auto mundane = to_grid(begin, mun_end);

        if (mun_end != end) {
            begin = mun_end + 2;
        }
        else {
            begin = end;
        }
        return {.name = name, .recursive = std::move(recursive), .mundane = std::move(mundane)};
    }

    std::vector<room> get_input(const std::vector<std::string>& lines) {
        std::vector<room> retval;
        auto current = lines.begin();
        while (current != lines.end()) {
            retval.push_back(parse_room(current, lines.end()));
        }
        return retval;
    }

    enum class side : int8_t {
        //Allow inverting by negation with these values:
        left = -2,
        right = 2,
        up = -1,
        down = 1
    };

    constexpr std::array SIDES {side::left, side::right, side::up, side::down};

    position get_entrance(const grid<char>& g, const side s) {
        switch (s) {
        case side::left: return {static_cast<int>(g.num_rows() / 2), 0};
        case side::right: return {static_cast<int>(g.num_rows() / 2), static_cast<int>(g.num_cols() - 1)};
        case side::up: return {0, static_cast<int>(g.num_cols() / 2)};
        case side::down: return {static_cast<int>(g.num_rows() - 1), static_cast<int>(g.num_cols() / 2)};
        default:
            throw std::logic_error{std::format("Unknown side {}.", static_cast<int>(s))};
        }
    }

    side get_side(const position& from, const position& to) {
        const auto delta = to - from;
        if (delta == position{0, 1}) {
            return side::left;
        }
        else if (delta == position{0, -1}) {
            return side::right;
        }
        else if (delta == position{1, 0}) {
            return side::down;
        }
        else if (delta == position{-1, 0}) {
            return side::up;
        }
        else {
            throw std::logic_error{std::format("Unknown side for direction {:p} ({:p} -> {:p}).", delta, from, to)};
        }
    }

    position get_neighbor(const position& p, side s) {
        //Left, Up, None, Down, Right
        constexpr std::array<velocity, 5> DIRS {velocity{0, -1}, {-1, 0}, {}, {1, 0}, {0, 1}};
        return p + DIRS[static_cast<int8_t>(s) + 2];
    }

    side invert(side s) {
        return static_cast<side>(-static_cast<int8_t>(s));
    }

    struct entrance {
        side s;
        position pos;

        [[nodiscard]] entrance alias() const { return {invert(s), get_neighbor(pos, s)}; }

        bool operator==(const entrance& rhs) const noexcept = default;
        auto operator<=>(const entrance& rhs) const noexcept = default;
        auto operator<=>(const position& rhs) const noexcept { return pos <=> rhs; }
    };

    struct dist {
        entrance from;
        entrance to;
        size_t len;

        dist(entrance f, entrance t, size_t l) noexcept : from(f), to(t), len(l) { if (from > to) { std::swap(from, to); } }

        [[nodiscard]] bool has(side s) const noexcept { return from.s == s || to.s == s; }

        bool operator==(const dist& rhs) const noexcept { return std::tie(from, to) == std::tie(rhs.from, rhs.to); }
        auto operator<=>(const dist& rhs) const noexcept { return std::tie(from, to) <=> std::tie(rhs.from, rhs.to); }
    };

    std::optional<int64_t> cost_f(const grid<char>& g, position a, position b) {
        const char av = g[a], bv = g[b];
        if (av == '#' || bv == '#') { return std::nullopt; }
        else { return 1; }
    }

    void find_connections(const grid<char>& g, const side src, std::vector<dist>& found) {
        const auto start = get_entrance(g, src);
        const auto all = grid_dijkstra(g, start, &cost_f);
        for (const auto& dst : SIDES) {
            const auto pos = get_entrance(g, dst);
            if (dst != src && all[pos].cost < std::numeric_limits<int64_t>::max()) {
                found.emplace_back(
                    entrance{src, {}},
                    entrance{dst, {}},
                    static_cast<size_t>(all[pos].cost + 1));//Add 1 for the starting position.
            }
        }
    }

    std::vector<dist> find_connections(const grid<char>& g) {
        std::vector<dist> retval;
        for (const auto s : SIDES) {
            find_connections(g, s, retval);
        }
        std::sort(retval.begin(), retval.end());
        retval.erase(std::unique(retval.begin(), retval.end()), retval.end());
        return retval;
    }

    struct compacted {
        char name;
        grid<char> recursive;
        std::vector<dist> connections;

        [[nodiscard]] std::vector<entrance> get_entrances(const std::vector<compacted>& all) const {
            std::vector<entrance> retval;
            retval.reserve(recursive.size() * 6);
            for (const auto pos : recursive.list_positions()) {
                const auto& room = *std::find(all.begin(), all.end(), recursive[pos]);
                std::vector<side> room_sides;
                room_sides.reserve(12);
                for (const auto& conn : room.connections) {
                    room_sides.emplace_back(conn.from.s);
                    room_sides.emplace_back(conn.to.s);
                }
                std::sort(room_sides.begin(), room_sides.end());
                room_sides.erase(std::unique(room_sides.begin(), room_sides.end()), room_sides.end());
                for (const side s : room_sides) {
                    retval.emplace_back(s, pos);
                }
            }
            std::sort(retval.begin(), retval.end());
            return retval;
        }

        bool operator==(const char rhs) const noexcept { return name == rhs; }
    };

    compacted to_compacted(const room& r) {
        return compacted{r.name, r.recursive, find_connections(r.mundane)};
    }

    std::vector<compacted> to_compacted_list(const std::vector<room>& rooms) {
        return rooms |
                std::views::transform(&to_compacted) |
                std::ranges::to<std::vector>();
    }

    bool same_pos_but_diff_side(const entrance& a, const entrance& b) {
        return a.pos == b.pos && a.s != b.s;
    }

    bool on_edge(const compacted& r, const entrance& e) {
        return (e.pos.x == 0 && e.s == side::up) ||
            (e.pos.y == 0 && e.s == side::left) ||
            (e.pos.x == r.recursive.num_rows() - 1 && e.s == side::down) ||
            (e.pos.y == r.recursive.num_cols() - 1 && e.s == side::right);
    }

    side get_side(const compacted& r, const entrance& e) {
        if (e.pos.y == 0) {
            return side::left;
        }
        else if (e.pos.y == r.recursive.num_cols() - 1) {
            return side::right;
        }
        else if (e.pos.x == r.recursive.num_rows() - 1) {
            return side::down;
        }
        else if (e.pos.x == 0) {
            return side::up;
        }
        else {
            throw std::logic_error{std::format("Unknown side for position {:p} ({} x {}).",
                e.pos, r.recursive.num_rows(), r.recursive.num_cols())};
        }
    }

    std::optional<size_t> find_connection_dist(const std::vector<compacted>& rooms, const size_t current_room_idx, const entrance& a, const entrance& b) {
        if (a.pos != b.pos || a.s == b.s) { return std::nullopt; }
        const char conn_room_name = rooms[current_room_idx].recursive[a.pos];
        const auto& room = *std::find(rooms.begin(), rooms.end(), conn_room_name);
        const auto found = std::find_if(room.connections.begin(), room.connections.end(),
            [&a, &b](const dist& d){ return d.has(a.s) && d.has(b.s); });
        if (found != room.connections.end()) { return found->len; }
        else { return std::nullopt; }
    }

    void iterate_connections(const std::vector<entrance>& conns, const size_t start_idx, const side start_side,
        const std::vector<compacted>& rooms, const size_t room_idx, std::vector<dist>& iterated)
    {
        const auto get_dist = [&rooms, room_idx](const std::vector<entrance>& all, const size_t from_idx, const size_t to_idx) -> std::optional<size_t> {
            const auto& from_e = all[from_idx];
            const auto& to_e = all[to_idx];
            if (from_e == to_e.alias()) { return 0; } //Actually same point, just on a different room.
            else if (from_e.pos != to_e.pos) { return std::nullopt; }
            else { return find_connection_dist(rooms, room_idx, from_e, to_e); }
        };
        const auto get_edges = [](const std::vector<entrance>& all, const size_t n) -> std::vector<size_t> {
            const auto& current = all[n];
            return all |
                std::views::enumerate |
                std::views::filter([&current](const auto& tup) {
                    const auto& [idx, e] = tup;
                    return e == current.alias() ||
                        same_pos_but_diff_side(current, e);
                }) |
                std::views::transform([](const auto& tup) {
                    const auto& [idx, e] = tup; return static_cast<size_t>(idx);
                }) |
                std::ranges::to<std::vector>();
        };

        const auto res = dijkstra::distances(conns, start_idx, get_edges, get_dist);
        for (const auto& [idx, d] : res | std::views::enumerate) {
            if (d && on_edge(rooms[room_idx], conns[idx])) {
                iterated.emplace_back(
                    entrance{start_side, conns[start_idx].pos},
                    entrance{ get_side(rooms[room_idx], conns[idx]), conns[idx].pos},
                    d->distance);
            }
        }
    }

    void iterate_connections(const std::vector<entrance>& conns, const entrance& start,
        const std::vector<compacted>& rooms, const size_t room_idx, std::vector<dist>& iterated)
    {
        const auto found = std::find(conns.begin(), conns.end(), start);
        const auto idx = static_cast<size_t>(std::distance(conns.begin(), found));
        iterate_connections(conns, idx, start.s, rooms, room_idx, iterated);
    }

    compacted iterate(const std::vector<compacted>& rooms, const size_t idx) {
        const compacted& orig = rooms[idx];
        compacted room = orig;
        room.connections.clear();

        const auto all = orig.get_entrances(rooms);
        for (const auto& e : all) {
            if (on_edge(orig, e)) {
                iterate_connections(all, e, rooms, idx, room.connections);
            }
        }
        room.connections.erase(
            std::remove_if(room.connections.begin(), room.connections.end(),
                [](const dist& d){ return d.len == 0; }),
            room.connections.end());
        std::sort(room.connections.begin(), room.connections.end());
        room.connections.erase(
            std::unique(room.connections.begin(), room.connections.end()),
            room.connections.end());

        return room;
    }

    std::vector<compacted> iterate_list(const std::vector<compacted>& rooms) {
        return rooms | std::views::enumerate |
                    std::views::transform([&rooms](const auto& tup) {
                        const auto& [idx, c] = tup; return iterate(rooms, idx);
                    }) |
                    std::ranges::to<std::vector>();
    }

    std::vector<compacted> expand_and_deploy(const std::vector<room>& initial_state, const int expansions) {
        auto rooms = to_compacted_list(initial_state);
        for (int i = 0; i < expansions + 1; ++i) {// +1 for the deploy
            auto next = iterate_list(rooms);
            rooms.swap(next);
        }
        return rooms;
    }

    size_t get_left_to_right_length(const compacted& room) {
        const auto found = std::find_if(room.connections.begin(), room.connections.end(),
            [](const dist& d){ return d.has(side::left) && d.has(side::right); });
        if (found != room.connections.end()) {
            return found->len - 1;//-1 because this value counts the starting square, which is actually where we start.
        }
        else {
            throw std::logic_error{"No left to right connection found."};
        }
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);
        const auto expanded = expand_and_deploy(input, 8);
        const auto& T = *std::find(expanded.begin(), expanded.end(), 'T');
        const auto res = get_left_to_right_length(T);
        return std::to_string(res);
    }

    ::aoc::registration r{2026, 12, part_1};

    TEST_SUITE("2026_day12") {
        TEST_CASE("2026_day12:example") {
            const std::vector<std::string> lines {
                "Room \"T\":",
                "",
                "92tt9",
                "2929t",
                "TTt2T",
                "ttt29",
                "99t9t",
                "",
                "##.##",
                "##..#",
                "..#..",
                "#...#",
                "##.##",
                "",
                "",
                "Room \"t\":",
                "",
                "t9tt9",
                "9t2tt",
                "t9t9t",
                "tt22t",
                "9tt29",
                "",
                "##.##",
                "##..#",
                "..#..",
                "#..##",
                "##.##",
                "",
                "",
                "Room \"9\":",
                "",
                "92229",
                "ttt9t",
                "t2ttt",
                "t9t29",
                "9tt9t",
                "",
                "##.##",
                "###.#",
                "..#..",
                "#.###",
                "##.##",
                "",
                "",
                "Room \"2\":",
                "",
                "92299",
                "222t2",
                "222t2",
                "9t222",
                "29229",
                "",
                "##.##",
                "#..##",
                "..#..",
                "##..#",
                "##.##"
            };
            const auto input = get_input(lines);
            const auto expanded = expand_and_deploy(input, 8);
            const auto& T = *std::find(expanded.begin(), expanded.end(), 'T');
            const auto dist = get_left_to_right_length(T);
            CHECK_EQ(dist, 19472200ull);
        }
    }

} /* namespace <anon> */

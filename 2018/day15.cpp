//
// Created by Dan on 12/14/2025.
//

#include "registration.h"

#include <doctest/doctest.h>
#include <fmt/core.h>

#include <vector>

#include "utilities.h"
#include "grid.h"
#include "grid_dijkstra.h"

namespace {

    using namespace aoc;
    
    /*
     See https://adventofcode.com/2018/day/15
     */

    struct warrior {
        char type = '\0';
        position pos;
        int attack = 3;
        int hp = 200;

        warrior() = default;
        warrior(position p, char t) : pos{p}, type{t} {}

        //This will enable sorting in turn order.
        auto operator<=>(const warrior& rhs) const noexcept { return pos <=> rhs.pos; }

        [[nodiscard]] bool alive() const noexcept { return hp > 0; }
    };

    std::vector<warrior> find_warriors(const grid<char>& g) {
        std::vector<warrior> retval;
        //This will find them in the order they should go to start.
        for (const auto p : g.list_positions()) {
            const auto c = g[p];
            if (c == 'G' || c == 'E') {
                retval.emplace_back(p, c);
            }
        }
        return retval;
    }

    std::pair<bool, bool> life_status(const std::vector<warrior>& warriors) {
        return {
            std::any_of(warriors.begin(), warriors.end(), [](const warrior& w) { return w.type == 'E' && w.alive(); }),
            std::any_of(warriors.begin(), warriors.end(), [](const warrior& w) { return w.type == 'G' && w.alive(); })
        };
    }

    bool can_continue(const std::vector<warrior>& warriors) { const auto [elf, gob] = life_status(warriors); return elf && gob; }
    bool is_warrior(const char v) { return v == 'G' || v == 'E'; }
    bool is_enemy(const char v, const warrior& w) { return (v == 'G' || v == 'E') && v != w.type; }

    std::optional<int64_t> move_cost(const grid<char>& g, position current, position next) {
        const char v = g[next];
        if (v == '.') {
            return 1;
        }
        else {
            return std::nullopt;
        }
    }

    void do_move(warrior& current, grid<char>& map) {
        //Check for neighboring target
        for (const auto p : map.cardinal_neighbors(current.pos)) {
            if (map.in(p) && is_enemy(map[p], current)) {
                return; //Already next to a target
            }
        }

        const auto dist = grid_dijkstra(map, current.pos, &move_cost);

        std::vector<position> targets;
        for (const auto p : map.list_positions()) {
            if (is_enemy(map[p], current) && dist[p].cost < std::numeric_limits<int64_t>::max()) {
                targets.emplace_back(p);
            }
        }
    }

    void try_attack(warrior& current, grid<char>& map, std::vector<warrior>& warriors) {

    }

    void play_turn(warrior& current, grid<char>& map, std::vector<warrior>& warriors) {
        if (!current.alive()) { return; }
        do_move(current, map);
        try_attack(current, map, warriors);
    }

    /**
     * Plays a round and returns true if the battle ended in this round.
     */
    bool play_round(grid<char>& map, std::vector<warrior>& warriors) {
        for (auto& w : warriors) {
            play_turn(w, map, warriors);
        }
        //Set them in order for the next round.
        std::sort(warriors.begin(), warriors.end());
        return !can_continue(warriors);
    }

    grid<char> get_input(const std::vector<std::string>& lines) {
        return to_grid(lines);
    }

    /************************* Part 1 *************************/
    std::string part_1(const std::vector<std::string>& lines) {
        auto input = get_input(lines);
        auto warriors = find_warriors(input);
        int round = 0;
        while (!play_round(input, warriors)) { ++round; }
        return std::to_string(round);
    }

    /************************* Part 2 *************************/
    std::string part_2(const std::vector<std::string>& lines) {
        const auto input = get_input(lines);

        return std::to_string(-1);
    }

    aoc::registration r {2018, 15, part_1, part_2};

//    TEST_SUITE("2018_day15") {
//        TEST_CASE("2018_day15:example") {
//            const std::vector<std::string> lines {
//            
//            };
//            const auto input = get_input(lines);
//
//        }
//    }

} /* namespace <anon> */
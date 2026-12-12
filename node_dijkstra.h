//
// Created by Daniel Garcia on 12/12/2026.
//

#ifndef ADVENTOFCODE_NODE_DIJKSTRA_H
#define ADVENTOFCODE_NODE_DIJKSTRA_H

#include <algorithm>
#include <numeric>
#include <vector>
#include <optional>
#include <ranges>

namespace aoc::dijkstra {

    template <typename N>
    std::optional<int64_t> distance(const std::vector<N>& nodes, const size_t from, const size_t to) {
        return std::abs(static_cast<int64_t>(to) - static_cast<int64_t>(from));
    }

    template <typename T>
    struct is_optional : std::false_type {};

    template <typename T>
    struct is_optional<std::optional<T>> : std::true_type {};

    template <typename T>
    constexpr bool is_optional_v = is_optional<T>::value;

    template <typename T>
    using optional_t = typename std::optional<T>::value_type;

    template <typename T>
    struct is_vector : std::false_type {};

    template <typename T>
    struct is_vector<std::vector<T>> : std::true_type {};

    template <typename T>
    constexpr bool is_vector_v = is_vector<T>::value;

    template <typename T>
    concept Distance = is_optional_v<T> && std::integral<typename T::value_type>;

    template <typename N>
    std::vector<size_t> edges(const std::vector<N>& nodes, const size_t idx) {
        return std::views::iota(size_t{0}, nodes.size()) |
            std::views::filter([idx](size_t i){ return i != idx; }) |
            std::ranges::to<std::vector>();;
    }

    template <typename F, typename N>
    concept EdgesFunction =
        std::invocable<F, const std::vector<N>&, size_t> &&
        is_vector_v<std::invoke_result_t<F, const std::vector<N>&, size_t>> &&
        std::convertible_to<decltype(std::declval<std::invoke_result_t<F, const std::vector<N>&, size_t>>().front()), size_t>;

    template <typename F, typename N>
    concept DistFunction = std::invocable<F, const std::vector<N>&, size_t, size_t> && Distance<std::invoke_result_t<F, const std::vector<N>&, size_t, size_t>>;

    template <std::integral T>
    struct distance_info {
        T distance = 0;
        size_t prev = 0;

        auto operator<=>(const distance_info<T>& rhs) const noexcept { return distance <=> rhs.distance; };
    };

    template <typename N, EdgesFunction<N> EF = decltype(&edges<N>), DistFunction<N> DF = decltype(&distance<N>)>
    auto distances(const std::vector<N>& nodes, const size_t start_idx, EF get_edges = &edges<N>, DF get_dist = &distance<N>)
    {
        using res_t = distance_info<typename std::invoke_result_t<DF, const std::vector<N>&, size_t, size_t>::value_type>;
        std::vector<std::optional<res_t>> retval;
        retval.resize(nodes.size());
        retval[start_idx] = res_t{0, start_idx};

        std::vector<res_t> queue;
        queue.emplace_back(0, start_idx);
        while (!queue.empty()) {
            const auto next = queue.front();
            std::pop_heap(queue.begin(), queue.end());
            queue.erase(queue.end() - 1);

            const auto edges = get_edges(nodes, next.prev);
            for (const size_t n : edges) {
                const auto step_dist = get_dist(nodes, next.prev, n);
                if (!step_dist) {
                    continue;
                }
                const auto total_dist = next.distance + *step_dist;
                if (!retval[n]) {
                    retval[n] = res_t{total_dist, next.prev};

                    queue.emplace_back(total_dist, n);
                    std::push_heap(queue.begin(), queue.end());
                }
                else if (total_dist < retval[n]->distance) {
                    retval[n]->distance = total_dist;
                    retval[n]->prev = next.prev;

                    auto found = std::find_if(queue.begin(), queue.end(), [&n](const res_t& q){ return q.prev == n; });
                    if (found != queue.end()) {
                        found->distance = total_dist;
                        std::make_heap(queue.begin(), queue.end());
                    }
                    else {
                        queue.emplace_back(total_dist, n);
                        std::push_heap(queue.begin(), queue.end());
                    }
                }
            }
        }
        return retval;
    }

} /* namespace aoc::dijkstra */

#endif //ADVENTOFCODE_NODE_DIJKSTRA_H

#pragma once

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// The pinned runtime's own merge from this length is not ported, so a textbook merge sort stands in.
inline constexpr std::size_t shortest_merged_count = 64;

// No library search stands in: the probes are part of the result under an inconsistent predicate.
template <typename Element, typename Precedes>
[[nodiscard]] std::size_t find_place(std::span<Element> placed, Element const& item, Precedes const& precedes)
{
    std::size_t low = 0;
    std::size_t high = placed.size();
    while (low < high)
    {
        std::size_t const middle = low + (high - low) / 2;
        if (precedes(item, placed[middle]))
        {
            high = middle;
        }
        else
        {
            low = middle + 1;
        }
    }
    return low;
}

// The run of at least two that opens `items`, reversed where it descends; gives its length.
template <typename Element, typename Precedes>
[[nodiscard]] std::size_t order_leading_run(std::span<Element> items, Precedes const& precedes)
{
    bool const is_descending = precedes(items[1], items[0]);
    std::size_t run_length = 2;
    while (run_length < items.size() && precedes(items[run_length], items[run_length - 1]) == is_descending)
    {
        ++run_length;
    }
    if (is_descending)
    {
        std::ranges::reverse(items.first(run_length));
    }
    return run_length;
}

template <typename Element, typename Precedes>
void sort_by_insertion(std::span<Element> items, Precedes const& precedes)
{
    if (items.size() < 2)
    {
        return;
    }
    for (std::size_t next = order_leading_run(items, precedes); next < items.size(); ++next)
    {
        std::size_t const low = find_place(items.first(next), items[next], precedes);
        std::span<Element> const moved = items.subspan(low, next - low + 1);
        std::ranges::rotate(moved, moved.end() - 1);
    }
}

// std::merge is no stand-in: it requires ranges ordered by its comparator, which an inconsistent predicate never gives.
template <typename Element, typename Precedes>
void merge_parts(std::span<Element> items, std::size_t first_count, Precedes const& precedes)
{
    std::span<Element> const first_part = items.first(first_count);
    std::vector<Element> const held(first_part.begin(), first_part.end());
    std::size_t from_held = 0;
    std::size_t from_second = first_count;
    std::size_t into = 0;
    while (from_held < held.size() && from_second < items.size())
    {
        bool const takes_second = precedes(items[from_second], held[from_held]);
        items[into++] = takes_second ? items[from_second++] : held[from_held++];
    }
    std::ranges::copy(std::span<Element const>{held}.subspan(from_held), items.subspan(into).begin());
}

template <typename Element, typename Precedes>
void sort_by_merging(std::span<Element> items, Precedes const& precedes)
{
    if (items.size() < 2)
    {
        return;
    }
    std::size_t const half = items.size() / 2;
    sort_by_merging(items.first(half), precedes);
    sort_by_merging(items.subspan(half), precedes);
    merge_parts(items, half, precedes);
}

// Array.prototype.sort and toSorted: precedes(a, b) is upstream's compare(a, b) < 0.
template <typename Element, typename Precedes>
void sort_stably(std::span<Element> items, Precedes const& precedes)
{
    if (items.size() < shortest_merged_count)
    {
        sort_by_insertion(items, precedes);
    }
    else
    {
        sort_by_merging(items, precedes);
    }
}

// 0 to `count` - 1.
[[nodiscard]] inline std::vector<std::size_t> list_indices(std::size_t count)
{
    std::vector<std::size_t> indices(count);
    std::iota(indices.begin(), indices.end(), std::size_t{0});
    return indices;
}

// The indices below `count`, sorted stably: how elements told apart by identity are sorted.
template <typename Precedes>
[[nodiscard]] std::vector<std::size_t> sort_indices_stably(std::size_t count, Precedes const& precedes)
{
    std::vector<std::size_t> indices = list_indices(count);
    sort_stably(std::span<std::size_t>{indices}, precedes);
    return indices;
}
}

#pragma once

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

namespace skeleton_solver::detail
{
// From this length the pinned runtime merges by a rule that is not ported, and a textbook merge sort stands in.
inline constexpr std::size_t shortest_merged_count = 64;

// Where the bisection puts `item` among those placed before it. Its probes are part of the result under an inconsistent
// predicate, so no library search stands in.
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

// The leading run, reversed where it descends, then each later item inserted by bisection. Needs two items.
template <typename Element, typename Precedes>
void sort_by_insertion(std::span<Element> items, Precedes const& precedes)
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
    for (std::size_t next = run_length; next < items.size(); ++next)
    {
        std::size_t const low = find_place(items.first(next), items[next], precedes);
        std::span<Element> const moved = items.subspan(low, next - low + 1);
        std::ranges::rotate(moved, moved.end() - 1);
    }
}

// Merges the two ordered parts of `items`, taking from the second only an item that precedes.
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
    while (from_held < held.size())
    {
        items[into++] = held[from_held++];
    }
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
    if (items.size() < 2)
    {
        return;
    }
    if (items.size() < shortest_merged_count)
    {
        sort_by_insertion(items, precedes);
    }
    else
    {
        sort_by_merging(items, precedes);
    }
}
}

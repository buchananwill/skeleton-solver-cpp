#pragma once

#include "record_reader.h"

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <iterator>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
using first_live_id = skeleton_solver::strong_value<struct first_live_id_tag, int>;
using live_id_end = skeleton_solver::strong_value<struct live_id_end_tag, int>;

// The ids a block's counts leave live: from the first, below the end, which is never less than the first.
struct id_range
{
    first_live_id first;
    live_id_end end;
};

using node_range = skeleton_solver::strong_value<struct node_range_tag, id_range>;
using edge_range = skeleton_solver::strong_value<struct edge_range_tag, id_range>;
using interior_range = skeleton_solver::strong_value<struct interior_range_tag, id_range>;
using accepted_range = skeleton_solver::strong_value<struct accepted_range_tag, id_range>;

// What one kind of record has said of each live id, carried from block to block.
template <typename Value>
struct block_table
{
    std::string_view kind;
    std::vector<located<Value>> entries{};
};

void require_id(record_reader& reader, int id, id_range live, source_line line);
[[nodiscard]] int read_block_id(record_reader& reader, id_range live, int previous);

// Applies the next block's records of one kind to the state before it. The table grows one record at a time, so that
// no count from the file sizes it.
template <typename Value, typename Parse>
void apply_block(record_reader& reader, id_range live, block_table<Value>& table, Parse parse)
{
    auto const size = static_cast<std::size_t>(live.end.value - live.first.value);
    if (table.entries.size() > size)
    {
        table.entries.erase(std::next(table.entries.begin(), static_cast<std::ptrdiff_t>(size)), table.entries.end());
    }
    int previous = live.first.value - 1;
    while (reader.next_is(table.kind))
    {
        reader.take(table.kind);
        previous = read_block_id(reader, live, previous);
        auto const slot = static_cast<std::size_t>(previous - live.first.value);
        if (slot > table.entries.size())
        {
            reader.fail(read_fault::inconsistent_count);
        }
        if (reader.has_failed())
        {
            return;
        }
        located<Value> entry{.value = parse(reader), .line = reader.line()};
        if (slot == table.entries.size())
        {
            table.entries.push_back(std::move(entry));
        }
        else
        {
            table.entries[slot] = std::move(entry);
        }
    }
    if (table.entries.size() < size)
    {
        reader.fail(read_fault::inconsistent_count);
    }
}
}

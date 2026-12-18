#pragma once

#include "block_ids.h"
#include "located.h"
#include "record_reader.h"

#include <cstddef>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
// What one kind of record has said of each live id, carried from block to block.
template <typename Value>
struct block_table
{
    std::string_view kind;
    std::vector<located<Value>> entries{};
};

void require_id(record_reader& reader, int id, id_range live, source_line line);
[[nodiscard]] int read_block_id(record_reader& reader, id_range live, int previous);

// Applies the next block's records of one kind to the state before it, growing the table one record at a time so that
// no count from the file sizes it.
template <typename Value, typename Parse>
void apply_block(record_reader& reader, id_range live, block_table<Value>& table, Parse parse)
{
    auto const size = static_cast<std::size_t>(live.end.value - live.first.value);
    if (table.entries.size() > size)
    {
        table.entries.resize(size);
    }
    int id = live.first.value - 1;
    while (reader.next_is(table.kind))
    {
        reader.take(table.kind);
        id = read_block_id(reader, live, id);
        auto const slot = static_cast<std::size_t>(id - live.first.value);
        if (slot > table.entries.size())
        {
            reader.fail(read_fault::inconsistent_count);
        }
        if (reader.has_failed())
        {
            return;
        }
        located<Value> entry{.value = parse(reader), .line = reader.get_line()};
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

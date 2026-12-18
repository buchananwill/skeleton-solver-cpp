#include "block_table.h"

#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver_oracle/read_fault.h>

namespace skeleton_solver_oracle::detail
{
void require_id(record_reader& reader, int id, id_range live, source_line line)
{
    if (id < live.first.value || id >= live.end.value)
    {
        reader.fail(read_fault::out_of_range, line);
    }
}

int read_block_id(record_reader& reader, id_range live, int previous)
{
    int const id = read_count(reader);
    require_id(reader, id, live, reader.line());
    if (id <= previous)
    {
        reader.fail(read_fault::unexpected_record);
    }
    return id;
}
}

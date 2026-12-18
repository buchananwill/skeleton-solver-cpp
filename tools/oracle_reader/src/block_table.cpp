#include "block_table.h"

#include "block_ids.h"
#include "located.h"
#include "record_reader.h"
#include "record_values.h"

#include <skeleton_solver_oracle/read_fault.h>

namespace skeleton_solver_oracle::detail
{
void require_id(record_reader& reader, int id, id_range live, source_line line)
{
    bool const is_outside = id < live.first.value || id >= live.end.value;
    if (is_outside)
    {
        reader.fail(read_fault::out_of_range, line);
    }
}

int read_block_id(record_reader& reader, id_range live, int previous)
{
    int const id = read_count(reader);
    require_id(reader, id, live, reader.get_line());
    if (id <= previous)
    {
        reader.fail(read_fault::unexpected_record);
    }
    return id;
}
}

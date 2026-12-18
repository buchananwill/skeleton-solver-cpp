#pragma once

namespace skeleton_solver_oracle::detail
{
class record_reader;

// The records that open an index and say what it was exported from. They are held to their shape and not returned: no
// consumer of the reader asks where the files came from.
void read_provenance(record_reader& reader);
}

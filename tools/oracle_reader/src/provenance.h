#pragma once

namespace skeleton_solver_oracle::detail
{
class record_reader;

// The provenance records that open an index are held to their shape and not returned, since no consumer of the reader
// asks where the files came from.
void read_provenance(record_reader& reader);
}

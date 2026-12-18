#include "boundary_rows.h"
#include "oracle_indexes.h"
#include "suites.h"

#include <optional>
#include <skeleton_solver_oracle/boundary_index.h>

namespace skeleton_solver_tests
{
void add_boundary_tests()
{
    // With no index there is no row of its cases, and the manifest's names then go missing.
    std::optional<skeleton_solver_oracle::boundary_index> const index = detail::read_committed_boundary_index();
    if (index)
    {
        detail::add_corpus_rows(*index);
        detail::add_record_rows(*index);
        detail::add_public_rows(*index);
    }
    detail::add_front_rows();
}
}

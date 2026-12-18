#pragma once

#include "deviation.h"

#include <skeleton_solver_oracle/outline_predicate.h>
#include <vector>

namespace skeleton_solver_oracle
{
struct boundary_index;
}

// The rows of the suite skeleton.boundary, and where a deviation moves one (boundary decision 59).
namespace skeleton_solver_tests::detail
{
// What an outline that meets these predicates, of which there is one at least, is refused as.
[[nodiscard]] deviation place_outline(std::vector<skeleton_solver_oracle::outline_predicate> const& holding);

void add_corpus_rows(skeleton_solver_oracle::boundary_index const& index);
void add_record_rows(skeleton_solver_oracle::boundary_index const& index);
void add_public_rows(skeleton_solver_oracle::boundary_index const& index);
void add_front_rows();
}

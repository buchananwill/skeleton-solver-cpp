#pragma once

#include <skeleton_solver/input_refusal.h>

#include <skeleton_solver_oracle/outline_predicate.h>
#include <string>
#include <vector>

// The rows of the suite skeleton.boundary, and where a deviation moves one (boundary decision 59).
namespace skeleton_solver_tests::detail
{
// A deviation's row group and the refusal it gives in upstream's place.
struct deviation
{
    std::string group;
    skeleton_solver::input_refusal refusal;
};

// What an outline that meets these predicates, of which there is one at least, is refused as.
[[nodiscard]] deviation place_outline(std::vector<skeleton_solver_oracle::outline_predicate> const& holding);

void add_boundary_corpus_rows();
void add_boundary_record_rows();
void add_boundary_public_rows();
}

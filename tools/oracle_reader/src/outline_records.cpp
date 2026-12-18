#include "outline_records.h"

#include "record_reader.h"
#include "record_values.h"

#include <algorithm>
#include <array>
#include <functional>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
[[nodiscard]] outline_predicate read_outline_predicate(record_reader& reader);

inline constexpr std::array<std::pair<std::string_view, outline_predicate>, 4> predicate_names{{
    {"crossing", outline_predicate::crossing},
    {"degenerate", outline_predicate::degenerate},
    {"zero_perimeter", outline_predicate::zero_perimeter},
    {"contact", outline_predicate::contact},
}};

std::vector<outline_predicate> read_outline_predicates(record_reader& reader)
{
    std::vector<outline_predicate> predicates = read_list(reader, read_outline_predicate);
    // Each is written at most once, in the order the enum declares.
    if (std::ranges::adjacent_find(predicates, std::greater_equal{}) != predicates.end())
    {
        reader.fail(read_fault::invalid_value);
    }
    return predicates;
}

outline_predicate read_outline_predicate(record_reader& reader)
{
    return read_named(reader, predicate_names);
}
}

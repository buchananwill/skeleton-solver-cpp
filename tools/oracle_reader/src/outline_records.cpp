#include "outline_records.h"

#include "record_reader.h"
#include "record_values.h"

#include <array>
#include <skeleton_solver_oracle/outline_predicate.h>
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
    return read_list(reader, read_outline_predicate);
}

outline_predicate read_outline_predicate(record_reader& reader)
{
    return read_named(reader, predicate_names);
}
}

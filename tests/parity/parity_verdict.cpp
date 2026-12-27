#include "parity/parity_verdict.h"

#include "solve_case_list.h"

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
[[nodiscard]] bool is_on_deviation_row(skeleton_solver_oracle::deviation_name const& deviation,
                                       std::string_view register_text);

case_verdict judge_case(std::optional<skeleton_solver_oracle::deviation_name> const& deviation,
                        std::string_view register_text, std::vector<std::string> const& differences)
{
    if (deviation && !is_on_deviation_row(*deviation, register_text))
    {
        return case_verdict::unknown_mark;
    }
    if (differences.empty())
    {
        return case_verdict::equal;
    }
    return deviation ? case_verdict::excused : case_verdict::differs;
}

case_verdict judge_listed_case(listed_case const& listed, std::string_view register_text,
                               std::vector<std::string> const& differences)
{
    bool const is_marked_holed_case = listed.deviation && is_holed(listed.shape);
    if (is_marked_holed_case)
    {
        return case_verdict::holed_mark;
    }
    return judge_case(listed.deviation, register_text, differences);
}

bool is_on_deviation_row(skeleton_solver_oracle::deviation_name const& deviation, std::string_view register_text)
{
    // The index's `diff_67` is the register's `DIFF-67`; the reader holds the name to that form.
    constexpr std::string_view index_prefix = "diff_";
    std::string const opening = "\n| DIFF-" + deviation.value.substr(index_prefix.size()) + " |";
    std::size_t const start = register_text.find(opening);
    if (start == std::string_view::npos)
    {
        return false;
    }
    std::string_view const from_row = register_text.substr(start + 1);
    return from_row.substr(0, from_row.find('\n')).find("| deviation |") != std::string_view::npos;
}
}

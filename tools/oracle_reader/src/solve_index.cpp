#include "case_paths.h"
#include "provenance.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <cstddef>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
[[nodiscard]] solve_case_entry read_solve_case_entry(record_reader& reader);
[[nodiscard]] deviation_name read_deviation_name(record_reader& reader);
[[nodiscard]] std::string make_solve_oracle_path(solve_case_entry const& entry, std::string_view extension);
}

read_result<std::vector<solve_case_entry>> read_solve_index(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_solve_index 1"})};
    detail::read_provenance(reader);
    return detail::finish_read(reader,
                               detail::read_counted_records(reader, detail::counted_kind{"cases"},
                                                            detail::run_kind{"case"}, detail::read_solve_case_entry));
}

std::string make_solve_case_path(solve_case_entry const& entry)
{
    return detail::make_solve_oracle_path(entry, ".case");
}

std::string make_solve_trace_path(solve_case_entry const& entry)
{
    return detail::make_solve_oracle_path(entry, ".trace");
}

namespace detail
{
solve_case_entry read_solve_case_entry(record_reader& reader)
{
    return solve_case_entry{.family = solve_family_name{read_path_word(reader)},
                            .name = case_name{read_path_word(reader)},
                            .deviation = read_optional(reader, read_deviation_name)};
}

// The register's `diff_` and the digits of its number, two at least.
deviation_name read_deviation_name(record_reader& reader)
{
    constexpr std::string_view prefix = "diff_";
    constexpr std::size_t least_digits = 2;
    std::string const word = read_path_word(reader);
    bool const has_prefix = word.starts_with(prefix);
    std::string_view const digits = has_prefix ? std::string_view{word}.substr(prefix.size()) : std::string_view{};
    bool const is_deviation =
        has_prefix && digits.size() >= least_digits && digits.find_first_not_of("0123456789") == std::string_view::npos;
    if (!is_deviation)
    {
        reader.fail(read_fault::invalid_value);
    }
    return deviation_name{word};
}

std::string make_solve_oracle_path(solve_case_entry const& entry, std::string_view extension)
{
    return join_case_path(path_directory{"solve"}, case_group{entry.family.value}, case_leaf{entry.name.value},
                          path_extension{extension});
}
}
}

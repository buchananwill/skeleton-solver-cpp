#include "case_paths.h"
#include "provenance.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <algorithm>
#include <array>
#include <ranges>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/roster_name.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
[[nodiscard]] index_entry read_entry(record_reader& reader);
[[nodiscard]] std::string make_oracle_path(index_entry const& entry, std::string_view extension);

inline constexpr std::array<std::pair<std::string_view, case_roster>, 3> roster_names{{
    {"-", case_roster::none},
    {"clean", case_roster::clean},
    {"known_defect", case_roster::known_defect},
}};
}

read_result<std::vector<index_entry>> read_index(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_index 1"})};
    detail::read_provenance(reader);
    return detail::finish_read(reader, detail::read_counted_records(reader, detail::counted_kind{"cases"},
                                                                    detail::run_kind{"case"}, detail::read_entry));
}

std::string_view spell(case_roster roster)
{
    std::ranges::iterator_t<decltype(detail::roster_names)> const named =
        std::ranges::find(detail::roster_names, roster, &std::pair<std::string_view, case_roster>::second);
    return named == detail::roster_names.end() ? std::string_view{} : named->first;
}

std::string make_case_id(index_entry const& entry)
{
    return detail::join_case_id(detail::case_group{entry.suite.value}, detail::case_leaf{entry.name.value});
}

std::string make_case_path(index_entry const& entry)
{
    return detail::make_oracle_path(entry, ".case");
}

std::string make_trace_path(index_entry const& entry)
{
    return detail::make_oracle_path(entry, ".trace");
}

namespace detail
{
index_entry read_entry(record_reader& reader)
{
    return index_entry{.suite = suite_name{read_path_word(reader)},
                       .name = case_name{read_path_word(reader)},
                       .authority = case_authority{std::string{reader.read_word()}},
                       .roster = read_named(reader, roster_names),
                       .title = case_title{std::string{reader.read_rest()}}};
}

std::string make_oracle_path(index_entry const& entry, std::string_view extension)
{
    return join_case_path(path_directory{"cases"}, case_group{entry.suite.value}, case_leaf{entry.name.value},
                          path_extension{extension});
}
}
}

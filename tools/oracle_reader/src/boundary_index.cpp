#include "case_paths.h"
#include "diagnostic_records.h"
#include "outline_records.h"
#include "provenance.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <skeleton_solver_oracle/boundary_index.h>
#include <skeleton_solver_oracle/outline_predicate.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
[[nodiscard]] std::vector<blocking_entry> read_blocking_entries(record_reader& reader);
[[nodiscard]] corpus_outline_entry read_corpus_outline(record_reader& reader);
[[nodiscard]] boundary_case_entry read_boundary_case_entry(record_reader& reader);
}

read_result<boundary_index> read_boundary_index(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_boundary_index 1"})};
    detail::read_provenance(reader);
    return detail::finish_read(
        reader, boundary_index{
                    .blocking = detail::read_blocking_entries(reader),
                    .corpus_outlines = detail::take_while(reader, "corpus_outline", detail::read_corpus_outline),
                    .cases = detail::read_counted_records(reader, detail::counted_kind{"cases"},
                                                          detail::run_kind{"case"}, detail::read_boundary_case_entry)});
}

std::string make_boundary_case_path(boundary_case_entry const& entry)
{
    return detail::join_case_path(detail::path_directory{"boundary"}, detail::case_group{entry.family.value},
                                  detail::case_leaf{entry.name.value}, detail::path_extension{".boundary"});
}

namespace detail
{
std::vector<blocking_entry> read_blocking_entries(record_reader& reader)
{
    std::vector<blocking_entry> entries;
    for (auto const& [word, kind] : diagnostic_names)
    {
        reader.take("blocking", read_fault::inconsistent_count);
        expect_word(reader, word);
        entries.push_back(blocking_entry{.kind = kind, .blocking = read_flag(reader)});
    }
    return entries;
}

// Only a case that meets a predicate is listed.
corpus_outline_entry read_corpus_outline(record_reader& reader)
{
    std::string const suite = read_path_word(reader);
    std::string const name = read_path_word(reader);
    std::vector<outline_predicate> holding = read_outline_predicates(reader);
    if (holding.empty())
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return corpus_outline_entry{.case_id = join_case_id(case_group{suite}, case_leaf{name}),
                                .holding = std::move(holding)};
}

boundary_case_entry read_boundary_case_entry(record_reader& reader)
{
    return boundary_case_entry{.family = family_name{read_path_word(reader)},
                               .name = case_name{read_path_word(reader)}};
}
}
}

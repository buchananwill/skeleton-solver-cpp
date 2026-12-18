#include "located.h"
#include "outline_records.h"
#include "provenance.h"
#include "record_reader.h"
#include "record_values.h"
#include "result_records.h"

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
[[nodiscard]] std::vector<corpus_outline_entry> read_corpus_outlines(record_reader& reader);
[[nodiscard]] corpus_outline_entry read_corpus_outline(record_reader& reader);
[[nodiscard]] std::vector<boundary_case_entry> read_boundary_case_entries(record_reader& reader);
}

read_result<boundary_index> read_boundary_index(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_boundary_index 1"})};
    detail::read_provenance(reader);
    std::vector<blocking_entry> blocking = detail::read_blocking_entries(reader);
    std::vector<corpus_outline_entry> corpus_outlines = detail::read_corpus_outlines(reader);
    std::vector<boundary_case_entry> cases = detail::read_boundary_case_entries(reader);
    return detail::finish_read(reader, boundary_index{.blocking = std::move(blocking),
                                                      .corpus_outlines = std::move(corpus_outlines),
                                                      .cases = std::move(cases)});
}

std::string make_boundary_case_path(boundary_case_entry const& entry)
{
    return "boundary/" + entry.family.value + "/" + entry.name.value + ".boundary";
}

namespace detail
{
// One record for every diagnostic kind, in the order the kinds are declared.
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

std::vector<corpus_outline_entry> read_corpus_outlines(record_reader& reader)
{
    std::vector<corpus_outline_entry> entries;
    while (reader.next_is("corpus_outline"))
    {
        reader.take("corpus_outline");
        entries.push_back(read_corpus_outline(reader));
    }
    return entries;
}

// Only a case that meets a predicate is listed.
corpus_outline_entry read_corpus_outline(record_reader& reader)
{
    std::string case_id = read_path_word(reader);
    case_id.append("_").append(read_path_word(reader));
    std::vector<outline_predicate> holding = read_outline_predicates(reader);
    if (holding.empty())
    {
        reader.fail(read_fault::inconsistent_count);
    }
    return corpus_outline_entry{.case_id = std::move(case_id), .holding = std::move(holding)};
}

std::vector<boundary_case_entry> read_boundary_case_entries(record_reader& reader)
{
    reader.take("cases");
    int const count = read_count(reader);
    source_line const counted_at = reader.get_line();
    std::vector<boundary_case_entry> entries;
    while (reader.next_is("case"))
    {
        reader.take("case");
        entries.push_back(boundary_case_entry{.family = family_name{read_path_word(reader)},
                                              .name = case_name{read_path_word(reader)}});
    }
    if (std::cmp_not_equal(entries.size(), count))
    {
        reader.fail(read_fault::inconsistent_count, counted_at);
    }
    return entries;
}
}
}

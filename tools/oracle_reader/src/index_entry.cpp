#include "record_reader.h"
#include "record_values.h"

#include <array>
#include <skeleton_solver_oracle/index_entry.h>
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
void read_provenance(record_reader& reader);
index_entry read_entry(record_reader& reader);
std::string read_path_word(record_reader& reader);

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
    reader.take("cases");
    int const count = detail::read_count(reader);
    detail::source_line const counted_at = reader.line();
    std::vector<index_entry> entries;
    while (reader.next_is("case"))
    {
        reader.take("case");
        entries.push_back(detail::read_entry(reader));
    }
    if (std::cmp_not_equal(entries.size(), count))
    {
        reader.fail(read_fault::inconsistent_count, counted_at);
    }
    return detail::finish_read(reader, std::move(entries));
}

std::string make_case_id(index_entry const& entry)
{
    return entry.suite.value + "_" + entry.name.value;
}

std::string make_case_path(index_entry const& entry)
{
    return "cases/" + entry.suite.value + "/" + entry.name.value + ".case";
}

std::string make_trace_path(index_entry const& entry)
{
    return "cases/" + entry.suite.value + "/" + entry.name.value + ".trace";
}

namespace detail
{
// Held to its shape and not returned: no consumer of the reader asks where the files came from.
void read_provenance(record_reader& reader)
{
    reader.take("upstream");
    static_cast<void>(reader.word());
    reader.take("runtime");
    expect_word(reader, "node");
    static_cast<void>(reader.word());
    expect_word(reader, "v8");
    static_cast<void>(reader.word());
    static_cast<void>(reader.word());
    static_cast<void>(reader.word());
    reader.take("compiler");
    expect_word(reader, "typescript");
    static_cast<void>(reader.word());
    static_cast<void>(reader.word());
}

index_entry read_entry(record_reader& reader)
{
    suite_name suite{read_path_word(reader)};
    case_name name{read_path_word(reader)};
    case_authority authority{std::string{reader.word()}};
    case_roster const roster = read_named(reader, roster_names);
    case_title title{std::string{reader.rest()}};
    return index_entry{.suite = std::move(suite),
                       .name = std::move(name),
                       .authority = std::move(authority),
                       .roster = roster,
                       .title = std::move(title)};
}

// A consumer joins a path from a suite and a name.
std::string read_path_word(record_reader& reader)
{
    std::string_view const word = reader.word();
    if (word.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string_view::npos)
    {
        reader.fail(read_fault::invalid_value);
    }
    return std::string{word};
}
}
}

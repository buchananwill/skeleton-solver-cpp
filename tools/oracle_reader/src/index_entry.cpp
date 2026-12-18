#include "located.h"
#include "record_reader.h"
#include "record_values.h"

#include <array>
#include <initializer_list>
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
void skip_words(record_reader& reader, std::initializer_list<std::string_view> named);
[[nodiscard]] index_entry read_entry(record_reader& reader);
[[nodiscard]] std::string read_path_word(record_reader& reader);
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
    reader.take("cases");
    int const count = detail::read_count(reader);
    detail::source_line const counted_at = reader.get_line();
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
    return detail::make_oracle_path(entry, ".case");
}

std::string make_trace_path(index_entry const& entry)
{
    return detail::make_oracle_path(entry, ".trace");
}

namespace detail
{
// Held to its shape and not returned: no consumer of the reader asks where the files came from.
void read_provenance(record_reader& reader)
{
    reader.take("upstream");
    skip_words(reader, {"commit"});
    reader.take("runtime");
    expect_word(reader, "node");
    skip_words(reader, {"node version"});
    expect_word(reader, "v8");
    skip_words(reader, {"v8 version", "platform", "architecture"});
    reader.take("compiler");
    expect_word(reader, "typescript");
    skip_words(reader, {"typescript version", "options digest"});
}

void skip_words(record_reader& reader, std::initializer_list<std::string_view> named)
{
    for ([[maybe_unused]] auto const& name : named)
    {
        static_cast<void>(reader.read_word());
    }
}

index_entry read_entry(record_reader& reader)
{
    return index_entry{.suite = suite_name{read_path_word(reader)},
                       .name = case_name{read_path_word(reader)},
                       .authority = case_authority{std::string{reader.read_word()}},
                       .roster = read_named(reader, roster_names),
                       .title = case_title{std::string{reader.read_rest()}}};
}

// A consumer joins a path from a suite and a name.
std::string read_path_word(record_reader& reader)
{
    std::string_view const word = reader.read_word();
    if (word.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string_view::npos)
    {
        reader.fail(read_fault::invalid_value);
    }
    return std::string{word};
}

std::string make_oracle_path(index_entry const& entry, std::string_view extension)
{
    std::string path = "cases/" + entry.suite.value + "/" + entry.name.value;
    path.append(extension);
    return path;
}
}
}

#include "case_paths.h"
#include "provenance.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <skeleton_solver_oracle/numeric_index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_oracle
{
namespace detail
{
[[nodiscard]] numeric_index_entry read_numeric_entry(record_reader& reader);
}

read_result<std::vector<numeric_index_entry>> read_numeric_index(std::string_view text)
{
    detail::record_reader reader{read_records(text, file_format{"skeleton_numeric_index 1"})};
    detail::read_provenance(reader);
    return detail::finish_read(reader,
                               detail::read_counted_records(reader, detail::counted_kind{"files"},
                                                            detail::run_kind{"file"}, detail::read_numeric_entry));
}

std::string make_numeric_id(numeric_index_entry const& entry)
{
    return entry.primitive.value + "." + entry.group.value;
}

std::string make_numeric_path(numeric_index_entry const& entry)
{
    return detail::join_case_path(detail::path_directory{"numeric"}, detail::case_group{entry.primitive.value},
                                  detail::case_leaf{entry.group.value}, detail::path_extension{".vectors"});
}

namespace detail
{
numeric_index_entry read_numeric_entry(record_reader& reader)
{
    return numeric_index_entry{.primitive = primitive_name{read_path_word(reader)},
                               .group = group_name{read_path_word(reader)},
                               .count = read_count(reader)};
}
}
}

#include "located.h"
#include "provenance.h"
#include "record_reader.h"
#include "record_runs.h"
#include "record_values.h"

#include <skeleton_solver_oracle/numeric_index.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string_view>
#include <utility>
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
    reader.take("files");
    int const count = detail::read_count(reader);
    detail::source_line const counted_at = reader.get_line();
    std::vector<numeric_index_entry> entries;
    while (reader.next_is("file"))
    {
        reader.take("file");
        entries.push_back(detail::read_numeric_entry(reader));
    }
    if (std::cmp_not_equal(entries.size(), count))
    {
        reader.fail(read_fault::inconsistent_count, counted_at);
    }
    return detail::finish_read(reader, std::move(entries));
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

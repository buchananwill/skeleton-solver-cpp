#include "first_word.h"

#include <cstddef>
#include <limits>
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
// Every piece between separators, the empty ones included, so that there is always a last one.
[[nodiscard]] std::vector<std::string_view> split_at(std::string_view text, char separator);
[[nodiscard]] std::vector<std::string_view> split_lines(std::string_view text);
}

read_result<std::vector<text_record>> read_records(std::string_view text, file_format format)
{
    std::vector<std::string_view> const lines = detail::split_lines(text);
    // A line's number is an int, so a file with more lines than one can number cannot be read.
    if (std::cmp_greater_equal(lines.size(), (std::numeric_limits<int>::max)()))
    {
        return read_failure{.fault = read_fault::unreadable_file, .line = 0};
    }
    bool const is_of_format = !lines.empty() && lines.front() == format.value;
    if (!is_of_format)
    {
        return read_failure{.fault = read_fault::wrong_format, .line = 1};
    }
    std::vector<text_record> records;
    for (std::size_t at = 1; at < lines.size(); ++at)
    {
        int const line = static_cast<int>(at) + 1;
        if (detail::get_first_word(lines[at]) != "end")
        {
            records.push_back(text_record{.line = line, .text = lines[at]});
            continue;
        }
        if (lines[at] != "end")
        {
            return read_failure{.fault = read_fault::wrong_value_count, .line = line};
        }
        if (at + 1 < lines.size())
        {
            return read_failure{.fault = read_fault::text_after_end, .line = line + 1};
        }
        return records;
    }
    return read_failure{.fault = read_fault::missing_end, .line = 0};
}

std::vector<std::string_view> split_tokens(std::string_view text)
{
    return detail::split_at(text, ' ');
}

namespace detail
{
std::vector<std::string_view> split_at(std::string_view text, char separator)
{
    std::vector<std::string_view> pieces;
    std::size_t start = 0;
    for (std::size_t end = text.find(separator); end != std::string_view::npos; end = text.find(separator, start))
    {
        pieces.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    pieces.push_back(text.substr(start));
    return pieces;
}

std::vector<std::string_view> split_lines(std::string_view text)
{
    std::vector<std::string_view> lines = split_at(text, '\n');
    // The last piece has no line feed: it keeps a carriage return, and is no line where it is empty.
    std::string_view const unterminated = lines.back();
    lines.pop_back();
    for (auto& line : lines)
    {
        if (line.ends_with('\r'))
        {
            line.remove_suffix(1);
        }
    }
    if (!unterminated.empty())
    {
        lines.push_back(unterminated);
    }
    return lines;
}
}
}

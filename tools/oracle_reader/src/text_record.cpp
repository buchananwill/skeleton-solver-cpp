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
std::vector<std::string_view> split_lines(std::string_view text);
}

read_result<std::vector<text_record>> read_records(std::string_view text, file_format format)
{
    std::vector<std::string_view> const lines = detail::split_lines(text);
    // A line's number is an int.
    if (std::cmp_greater_equal(lines.size(), (std::numeric_limits<int>::max)()))
    {
        return read_failure{.fault = read_fault::unreadable_file, .line = 0};
    }
    if (lines.empty() || lines.front() != format.value)
    {
        return read_failure{.fault = read_fault::wrong_format, .line = 1};
    }
    std::vector<text_record> records;
    for (std::size_t at = 1; at < lines.size(); ++at)
    {
        int const line = static_cast<int>(at) + 1;
        if (lines[at].substr(0, lines[at].find(' ')) != "end")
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
    std::vector<std::string_view> tokens;
    std::size_t start = 0;
    for (std::size_t end = text.find(' '); end != std::string_view::npos; end = text.find(' ', start))
    {
        tokens.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    tokens.push_back(text.substr(start));
    return tokens;
}

namespace detail
{
std::vector<std::string_view> split_lines(std::string_view text)
{
    std::vector<std::string_view> lines;
    std::size_t start = 0;
    for (std::size_t end = text.find('\n'); end != std::string_view::npos; end = text.find('\n', start))
    {
        std::string_view line = text.substr(start, end - start);
        if (line.ends_with('\r'))
        {
            line.remove_suffix(1);
        }
        lines.push_back(line);
        start = end + 1;
    }
    if (start < text.size())
    {
        lines.push_back(text.substr(start));
    }
    return lines;
}
}
}

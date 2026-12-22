#include "case_body.h"

#include "input_failure.h"
#include "numbered_line.h"
#include "record_text.h"
#include "record_words.h"

#include <cstddef>
#include <limits>
#include <skeleton_solver_demo/input_file.h>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_demo::detail
{
[[nodiscard]] std::variant<case_body, input_failure> end_body(std::vector<std::string_view> const& lines,
                                                              std::size_t at, std::vector<numbered_line> records);

std::variant<case_body, input_failure> find_case_body(std::string_view text)
{
    std::vector<std::string_view> const lines = split_lines(text);
    // A line's number is an int, so a file with more lines than one can number cannot be read.
    if (std::cmp_greater_equal(lines.size(), (std::numeric_limits<int>::max)()))
    {
        return input_failure{.fault = input_fault::unreadable_file, .line = 0};
    }
    bool const is_of_format = !lines.empty() && lines.front() == format_line;
    if (!is_of_format)
    {
        return input_failure{.fault = input_fault::wrong_format, .line = 1};
    }
    std::vector<numbered_line> records;
    for (std::size_t at = 1; at < lines.size(); ++at)
    {
        std::string_view const word = get_first_word(lines[at]);
        if (word == outcome_word)
        {
            return case_body{.records = std::move(records), .ending = case_ending::recorded_outcome};
        }
        if (word == end_word)
        {
            return end_body(lines, at, std::move(records));
        }
        records.push_back(numbered_line{.number = static_cast<int>(at) + 1, .text = lines[at]});
    }
    return input_failure{.fault = input_fault::missing_end, .line = 0};
}

std::variant<case_body, input_failure> end_body(std::vector<std::string_view> const& lines, std::size_t at,
                                                std::vector<numbered_line> records)
{
    int const line = static_cast<int>(at) + 1;
    if (lines[at] != end_word)
    {
        return input_failure{.fault = input_fault::wrong_value_count, .line = line};
    }
    if (at + 1 < lines.size())
    {
        return input_failure{.fault = input_fault::text_after_end, .line = line + 1};
    }
    return case_body{.records = std::move(records), .ending = case_ending::input_only};
}
}

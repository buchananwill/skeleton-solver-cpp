#include "record_text.h"

#include <cstddef>
#include <string_view>
#include <vector>

namespace skeleton_solver_demo::detail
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

std::string_view get_first_word(std::string_view text)
{
    return text.substr(0, text.find(' '));
}
}

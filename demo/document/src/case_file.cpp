#include "input_failure.h"

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <system_error>
#include <variant>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] std::optional<std::string> read_file_text(std::string const& path);
[[nodiscard]] std::optional<source_failure> find_unreplaceable(std::string const& path);
[[nodiscard]] bool did_write_text(std::string const& path, std::string const& text);
[[nodiscard]] source_failure make_path_failure(std::string const& path, std::string const& reason);
[[nodiscard]] source_failure locate_failure(std::string const& path, source_failure const& failure);
}

std::variant<parsed_case, source_failure> read_case_file(std::string const& path)
{
    std::optional<std::string> const text = detail::read_file_text(path);
    if (!text)
    {
        return detail::locate_failure(
            path, detail::make_source_failure({.fault = detail::input_fault::unreadable_file, .line = 0}));
    }
    std::variant<parsed_case, source_failure> parsed = parse_case(*text);
    if (std::holds_alternative<source_failure>(parsed))
    {
        return detail::locate_failure(path, std::get<source_failure>(parsed));
    }
    return parsed;
}

std::optional<source_failure> write_solve_input(std::string const& path, solve_input const& input)
{
    if (std::optional<source_failure> const refusal = detail::find_unreplaceable(path))
    {
        return refusal;
    }
    if (!detail::did_write_text(path, format_solve_input(input)))
    {
        return detail::make_path_failure(path, "not written");
    }
    return std::nullopt;
}

namespace detail
{
std::optional<std::string> read_file_text(std::string const& path)
{
    // Reading a directory as a stream can throw, so only a regular file is opened.
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error))
    {
        return std::nullopt;
    }
    std::ifstream file{path, std::ios::binary};
    if (!file)
    {
        return std::nullopt;
    }
    std::string text;
    std::array<char, 4096> chunk{};
    // Read through the stream, which records a failed read; reading its buffer directly records none.
    while (file)
    {
        file.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        text.append(chunk.data(), static_cast<std::size_t>(file.gcount()));
    }
    if (file.bad())
    {
        return std::nullopt;
    }
    return text;
}

// Nothing where the path holds no file, or one that parses as an input alone.
std::optional<source_failure> find_unreplaceable(std::string const& path)
{
    std::error_code error;
    bool const is_absent = std::filesystem::symlink_status(path, error).type() == std::filesystem::file_type::not_found;
    if (is_absent)
    {
        return std::nullopt;
    }
    std::optional<std::string> const text = read_file_text(path);
    if (!text)
    {
        return make_path_failure(path, "not replaced, it is no file that can be read");
    }
    std::variant<parsed_case, source_failure> const parsed = parse_case(*text);
    if (std::holds_alternative<source_failure>(parsed))
    {
        return make_path_failure(path, "not replaced, it is no input file");
    }
    if (std::get<parsed_case>(parsed).ending != case_ending::input_only)
    {
        return make_path_failure(path, "not replaced, it holds an outcome");
    }
    return std::nullopt;
}

bool did_write_text(std::string const& path, std::string const& text)
{
    std::ofstream file{path, std::ios::binary};
    file << text;
    file.close();
    return !file.fail();
}

source_failure make_path_failure(std::string const& path, std::string const& reason)
{
    return source_failure{.message = path + ": " + reason};
}

source_failure locate_failure(std::string const& path, source_failure const& failure)
{
    return source_failure{.message = path + ":" + failure.message};
}
}
}

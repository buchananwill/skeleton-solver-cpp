#include "input_failure.h"
#include "parse_case_text.h"

#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/located_failure.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] std::optional<std::string> read_file_text(std::string const& path);
[[nodiscard]] std::optional<source_failure> find_unreplaceable(std::string const& path);
[[nodiscard]] bool did_write_text(std::string const& path, std::string const& text);
[[nodiscard]] bool did_replace_file(std::string const& path, std::string const& text);
[[nodiscard]] source_failure make_path_failure(std::string const& path, std::string const& reason);

inline constexpr std::string_view staged_suffix = ".saving";
}

std::variant<parsed_case, source_failure> read_case_file(std::string const& path)
{
    std::optional<std::string> const text = detail::read_file_text(path);
    if (!text)
    {
        return make_located_failure({.path = path, .line = 0}, detail::spell(detail::input_fault::unreadable_file));
    }
    std::variant<parsed_case, detail::input_failure> parsed = detail::parse_case_text(*text);
    if (std::holds_alternative<detail::input_failure>(parsed))
    {
        auto const& failure = std::get<detail::input_failure>(parsed);
        return make_located_failure({.path = path, .line = failure.line}, detail::spell(failure.fault));
    }
    return std::get<parsed_case>(std::move(parsed));
}

std::optional<source_failure> write_solve_input(std::string const& path, solve_input const& input)
{
    if (std::optional<source_failure> const refusal = detail::find_unreplaceable(path))
    {
        return refusal;
    }
    if (!detail::did_replace_file(path, format_solve_input(input)))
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
    std::variant<parsed_case, input_failure> const parsed = parse_case_text(*text);
    if (std::holds_alternative<input_failure>(parsed))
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

// The text goes to a file beside the path first, so that a write that fails leaves the path as it was.
bool did_replace_file(std::string const& path, std::string const& text)
{
    std::string const staged = path + std::string{staged_suffix};
    std::error_code error;
    if (did_write_text(staged, text))
    {
        std::filesystem::rename(staged, path, error);
        if (!error)
        {
            return true;
        }
    }
    static_cast<void>(std::filesystem::remove(staged, error));
    return false;
}

source_failure make_path_failure(std::string const& path, std::string const& reason)
{
    return source_failure{.message = path + ": " + reason};
}
}
}

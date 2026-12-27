// skeleton_solver_package_bits: for each of the roster's cases and each hand-written refusal input, writes the input
// and the entries of its solve and its stepped solve into the directory it is given, which the Godot package's
// transcripts must equal line for line (Godot package decisions 51 and 55 to 58).
#include "case_options.h"
#include "corpus_path.h"
#include "corpus_read.h"
#include "package_bits/package_input.h"
#include "package_bits/refusal_inputs.h"
#include "solve_outcome_bits.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_options.h>
#include <skeleton_solver/solve_result.h>
#include <skeleton_solver/solve_skeleton.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/strong_value.h>
#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <optional>
#include <skeleton_solver_demo/text_file.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
enum class package_bits_exit { written = 0, unread_input = 1, usage = 2, unwritten_output = 3 };

using output_directory = skeleton_solver::strong_value<struct output_directory_tag, std::string>;

struct package_case
{
    std::string id;
    skeleton_solver_oracle::case_input input;
};

struct case_file
{
    std::string_view suffix;
    std::string text;
};

inline constexpr std::size_t program_name_and_directory = 2;
inline constexpr std::array roster_suites{std::string_view{"single"}, std::string_view{"weighted"},
                                          std::string_view{"holed"}};

[[nodiscard]] package_bits_exit run_command(std::vector<std::string> const& arguments);
[[nodiscard]] package_bits_exit write_every_case(output_directory const& directory);
// The roster's cases in the index's order, then the refusal inputs in their list's; nothing where a file is unread.
[[nodiscard]] std::optional<std::vector<package_case>> list_package_cases();
[[nodiscard]] bool did_add_roster_cases(std::vector<package_case>& cases);
[[nodiscard]] bool did_add_refusal_cases(std::vector<package_case>& cases);
[[nodiscard]] bool is_roster_entry(skeleton_solver_oracle::index_entry const& entry);
[[nodiscard]] bool did_write_case(output_directory const& directory, package_case const& listed);
[[nodiscard]] std::vector<std::string> list_solve_bits(skeleton_solver_oracle::case_input const& input);
[[nodiscard]] std::vector<std::string> list_stepped_bits(skeleton_solver_oracle::case_input const& input);
// A plain solve as a stepped outcome with no snapshots and no first failed snapshot (Godot package decision 57).
[[nodiscard]] skeleton_solver::stepped_solve_outcome make_stepped_outcome(skeleton_solver::solve_outcome outcome);
// One entry a line, then `end`, so that a transcript cut short is told from a whole one.
[[nodiscard]] std::string make_transcript_text(std::vector<std::string> const& entries);

// The read's value, or nothing and `<path>:<line>: <fault>` on the error stream.
template <typename Value>
[[nodiscard]] std::optional<Value> report_read(std::string_view path, skeleton_solver_oracle::read_result<Value> read)
{
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(read))
    {
        skeleton_solver_oracle::read_failure const failure = std::get<skeleton_solver_oracle::read_failure>(read);
        std::cerr << path << ':' << failure.line << ": " << skeleton_solver_oracle::spell(failure.fault) << '\n';
        return std::nullopt;
    }
    return std::get<Value>(std::move(read));
}

package_bits_exit run_command(std::vector<std::string> const& arguments)
{
    if (arguments.size() != program_name_and_directory)
    {
        std::cerr << "usage: skeleton_solver_package_bits <output directory>\n";
        return package_bits_exit::usage;
    }
    return write_every_case(output_directory{arguments[1]});
}

package_bits_exit write_every_case(output_directory const& directory)
{
    std::optional<std::vector<package_case>> const cases = list_package_cases();
    if (!cases)
    {
        return package_bits_exit::unread_input;
    }
    bool const is_written = std::ranges::all_of(
        *cases, [&directory](package_case const& listed) { return did_write_case(directory, listed); });
    return is_written ? package_bits_exit::written : package_bits_exit::unwritten_output;
}

std::optional<std::vector<package_case>> list_package_cases()
{
    std::vector<package_case> cases;
    bool const is_read = did_add_roster_cases(cases) && did_add_refusal_cases(cases);
    return is_read ? std::optional{std::move(cases)} : std::nullopt;
}

bool did_add_roster_cases(std::vector<package_case>& cases)
{
    std::optional<std::vector<skeleton_solver_oracle::index_entry>> const index =
        report_read(make_corpus_path("index.txt"), read_parsed_result("index.txt", skeleton_solver_oracle::read_index));
    if (!index)
    {
        return false;
    }
    for (skeleton_solver_oracle::index_entry const& entry : *index)
    {
        if (!is_roster_entry(entry))
        {
            continue;
        }
        std::string const path = skeleton_solver_oracle::make_case_path(entry);
        std::optional<skeleton_solver_oracle::case_record> record =
            report_read(make_corpus_path(path), read_parsed_result(path, skeleton_solver_oracle::read_case));
        if (!record)
        {
            return false;
        }
        cases.push_back(
            package_case{.id = skeleton_solver_oracle::make_case_id(entry), .input = std::move(record->input)});
    }
    return true;
}

bool did_add_refusal_cases(std::vector<package_case>& cases)
{
    for (refusal_input const input : list_refusal_inputs())
    {
        std::string const path = make_refusal_input_path(input);
        std::optional<std::string> const text = report_read(path, skeleton_solver_oracle::read_text(path));
        std::optional<skeleton_solver_oracle::case_input> read =
            text ? report_read(path, read_package_input(*text)) : std::nullopt;
        if (!read)
        {
            return false;
        }
        cases.push_back(package_case{.id = make_refusal_case_id(input), .input = *std::move(read)});
    }
    return true;
}

bool is_roster_entry(skeleton_solver_oracle::index_entry const& entry)
{
    return std::ranges::find(roster_suites, std::string_view{entry.suite.value}) != roster_suites.end();
}

bool did_write_case(output_directory const& directory, package_case const& listed)
{
    std::array const files{
        case_file{.suffix = ".input", .text = make_package_input_text(listed.input)},
        case_file{.suffix = ".solve.bits", .text = make_transcript_text(list_solve_bits(listed.input))},
        case_file{.suffix = ".stepped.bits", .text = make_transcript_text(list_stepped_bits(listed.input))},
    };
    for (case_file const& file : files)
    {
        std::filesystem::path const path =
            std::filesystem::path{directory.value} / (listed.id + std::string{file.suffix});
        if (!skeleton_solver_demo::did_write_text(skeleton_solver_demo::file_path{path.string()}, file.text))
        {
            std::cerr << path.string() << ": not written\n";
            return false;
        }
    }
    return true;
}

std::vector<std::string> list_solve_bits(skeleton_solver_oracle::case_input const& input)
{
    return list_outcome_bits(make_stepped_outcome(call_with_case_input(
        input, [](std::span<skeleton_solver::vector2 const> outline, skeleton_solver::solve_options const& options) {
            return skeleton_solver::solve_skeleton(outline, options);
        })));
}

std::vector<std::string> list_stepped_bits(skeleton_solver_oracle::case_input const& input)
{
    return list_outcome_bits(call_with_case_input(
        input, [](std::span<skeleton_solver::vector2 const> outline, skeleton_solver::solve_options const& options) {
            return skeleton_solver::solve_skeleton_stepped(outline, options);
        }));
}

skeleton_solver::stepped_solve_outcome make_stepped_outcome(skeleton_solver::solve_outcome outcome)
{
    if (std::holds_alternative<skeleton_solver::input_refusal>(outcome))
    {
        return std::get<skeleton_solver::input_refusal>(std::move(outcome));
    }
    return skeleton_solver::stepped_solve_result{.snapshots = {},
                                                 .result = std::get<skeleton_solver::solve_result>(std::move(outcome)),
                                                 .first_failed_snapshot = std::nullopt};
}

std::string make_transcript_text(std::vector<std::string> const& entries)
{
    std::string text;
    for (std::string const& entry : entries)
    {
        text += entry + "\n";
    }
    text += "end\n";
    return text;
}
}

int main(int argc, char** argv)
{
    std::vector<std::string> const arguments(argv, argv + argc);
    return static_cast<int>(skeleton_solver_tests::detail::run_command(arguments));
}

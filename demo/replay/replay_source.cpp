#include "replay_source.h"

#include <skeleton_solver/vector2.h>

#include <algorithm>
#include <iterator>
#include <skeleton_solver_demo/located_failure.h>
#include <skeleton_solver_demo/scene.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_demo
{
namespace detail
{
[[nodiscard]] source_failure describe_failure(std::string const& path, skeleton_solver_oracle::read_failure failure);
[[nodiscard]] input_loop make_input_loop(skeleton_solver_oracle::case_loop const& recorded);
template <typename Value, typename Read>
[[nodiscard]] std::variant<Value, source_failure> read_file(std::string const& path, Read read);
}

std::variant<scene, source_failure> read_replay_scene(std::string const& path)
{
    std::variant<skeleton_solver_oracle::case_record, source_failure> read = read_replay_case(path);
    if (std::holds_alternative<source_failure>(read))
    {
        return std::get<source_failure>(std::move(read));
    }
    auto& record = std::get<skeleton_solver_oracle::case_record>(read);
    std::vector<std::vector<skeleton_solver::vector2>> loops;
    std::ranges::transform(record.input.loops, std::back_inserter(loops),
                           [](skeleton_solver_oracle::case_loop const& loop) { return loop.vertices; });
    return scene{.loops = std::move(loops), .outcome = std::move(record.outcome)};
}

std::variant<skeleton_solver_oracle::case_record, source_failure> read_replay_case(std::string const& path)
{
    return detail::read_file<skeleton_solver_oracle::case_record>(path, skeleton_solver_oracle::read_case);
}

std::variant<std::vector<skeleton_solver_oracle::index_entry>, source_failure>
read_replay_list(std::string const& oracle_directory)
{
    return detail::read_file<std::vector<skeleton_solver_oracle::index_entry>>(oracle_directory + "/index.txt",
                                                                               skeleton_solver_oracle::read_index);
}

std::string make_replay_case_path(std::string const& oracle_directory, skeleton_solver_oracle::index_entry const& entry)
{
    return oracle_directory + "/" + skeleton_solver_oracle::make_case_path(entry);
}

solve_input make_solve_input(skeleton_solver_oracle::case_input const& recorded)
{
    std::vector<input_loop> loops;
    std::ranges::transform(recorded.loops, std::back_inserter(loops), detail::make_input_loop);
    return solve_input{.loops = std::move(loops),
                       .perceptual_floor = recorded.perceptual_floor,
                       .noise_floor = recorded.noise_floor,
                       .winding = recorded.winding};
}

namespace detail
{
// The record has no weights where its file wrote `-`, which is all ones, as the empty array is.
input_loop make_input_loop(skeleton_solver_oracle::case_loop const& recorded)
{
    return input_loop{.vertices = recorded.vertices, .weights = recorded.weights.value_or(std::vector<double>{})};
}

// What `read` makes of the file's text, or where the file or the text is faulty the failure at its line.
template <typename Value, typename Read>
std::variant<Value, source_failure> read_file(std::string const& path, Read read)
{
    skeleton_solver_oracle::read_result<std::string> const text = skeleton_solver_oracle::read_text(path);
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(text))
    {
        return describe_failure(path, std::get<skeleton_solver_oracle::read_failure>(text));
    }
    skeleton_solver_oracle::read_result<Value> read_value = read(std::get<std::string>(text));
    if (std::holds_alternative<skeleton_solver_oracle::read_failure>(read_value))
    {
        return describe_failure(path, std::get<skeleton_solver_oracle::read_failure>(read_value));
    }
    return std::get<Value>(std::move(read_value));
}

source_failure describe_failure(std::string const& path, skeleton_solver_oracle::read_failure failure)
{
    return make_located_failure({.path = path, .line = failure.line}, skeleton_solver_oracle::spell(failure.fault));
}
}
}

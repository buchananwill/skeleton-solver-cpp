#include <skeleton_solver_demo/canvas_view.h>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <utility>
#include <variant>

namespace skeleton_solver_demo
{
opened_input make_starting_opened()
{
    return {.shown = make_session(make_starting_input()),
            .kind = opening_kind::starting_input,
            .listed = skeleton_solver_oracle::case_roster::none};
}

std::variant<opened_input, source_failure> open_input(std::string const& path,
                                                      skeleton_solver_oracle::case_roster listed)
{
    std::variant<session, source_failure> read = open_session(path);
    if (std::holds_alternative<source_failure>(read))
    {
        return std::get<source_failure>(std::move(read));
    }
    return opened_input{
        .shown = std::get<session>(std::move(read)), .kind = opening_kind::opened_case, .listed = listed};
}
}

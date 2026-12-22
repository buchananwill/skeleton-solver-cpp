#include "case_files.h"

#include "viewer_state.h"

#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/opened_input.h>
#include <skeleton_solver_demo/session.h>
#include <skeleton_solver_demo/source_failure.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <string>
#include <variant>

namespace skeleton_solver_demo::detail
{
void open_file(viewer_state& state, std::string const& path, skeleton_solver_oracle::case_roster listed)
{
    std::variant<opened_input, source_failure> const opened = open_input(path, listed);
    if (std::holds_alternative<source_failure>(opened))
    {
        state.message = viewer_message{std::get<source_failure>(opened).message};
        return;
    }
    replace_session(state, std::get<opened_input>(opened));
}

void save_input(viewer_state& state)
{
    std::string const path = state.fields.save.value;
    if (path.empty())
    {
        state.message = viewer_message{"no save path"};
        return;
    }
    std::optional<source_failure> const failed = write_solve_input(path, get_input(state.current));
    state.message = viewer_message{failed ? failed->message : "saved " + path};
}
}

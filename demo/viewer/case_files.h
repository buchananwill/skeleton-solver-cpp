#pragma once

#include <skeleton_solver_oracle/index_entry.h>
#include <string>

namespace skeleton_solver_demo
{
struct viewer_state;
}

namespace skeleton_solver_demo::detail
{
// A file that does not open leaves the session as it was and shows why.
void open_file(viewer_state& state, std::string const& path, skeleton_solver_oracle::case_roster listed);
// Writes the shown input to the save field's path and shows what came of it; an empty path writes nothing.
void save_input(viewer_state& state);
}

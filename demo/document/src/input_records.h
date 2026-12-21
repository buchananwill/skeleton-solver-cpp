#pragma once

namespace skeleton_solver_demo
{
struct solve_input;
}

namespace skeleton_solver_demo::detail
{
class record_cursor;

// The loop and option records, as they open a case file.
[[nodiscard]] solve_input read_solve_input(record_cursor& cursor);
}

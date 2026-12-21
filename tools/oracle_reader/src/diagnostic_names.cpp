#include "diagnostic_records.h"
#include "result_names.h"

#include <skeleton_solver/diagnostic.h>

#include <skeleton_solver_oracle/diagnostic_names.h>
#include <string_view>

namespace skeleton_solver_oracle
{
std::string_view spell(skeleton_solver::diagnostic_kind kind)
{
    return detail::spell_named(detail::diagnostic_names, kind);
}
}

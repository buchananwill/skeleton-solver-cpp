#include "fp_guard.h"

#include "diagnostic_construction.h"

#include "skeleton_solver/diagnostic.h"

#include <optional>
#include <string>
#include <string_view>

namespace skeleton_solver::detail
{
diagnostic make_diagnostic(diagnostic_kind kind, std::string_view sentence)
{
    return diagnostic{.kind = kind, .detail = std::string{sentence}, .causality = std::nullopt};
}
}

#include "fp_guard_end.h"

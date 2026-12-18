#include "diagnostic_records.h"

#include <skeleton_solver/diagnostic.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <skeleton_solver_oracle/diagnostic_names.h>
#include <string_view>
#include <utility>

namespace skeleton_solver_oracle
{
std::string_view spell(skeleton_solver::diagnostic_kind kind)
{
    std::ptrdiff_t const offset =
        std::ranges::find(detail::diagnostic_names, kind,
                          &std::pair<std::string_view, skeleton_solver::diagnostic_kind>::second)
        - detail::diagnostic_names.begin();
    bool const is_unnamed = offset == std::ssize(detail::diagnostic_names);
    return is_unnamed ? std::string_view{} : detail::diagnostic_names[static_cast<std::size_t>(offset)].first;
}
}

#include "fp_guard.h"

#include "hypotenuse.h"

#include "bit_classification.h"
#include "fusion_probe.h"
#include "fusion_probe_definition.h"
#include "tolerance_constants.h"

#include <cassert>
#include <cmath>

namespace skeleton_solver::detail
{
[[nodiscard]] double choose_larger(double first_size, double second_size);
[[nodiscard]] bool is_within_fast_contract(double first_size, double second_size);

SKELETON_SOLVER_DEFINE_FUSION_PROBE(hypotenuse_avoids_fusion)

double compute_hypotenuse(double first, double second)
{
    assert(is_within_fast_contract(std::fabs(first), std::fabs(second)));
    return std::sqrt(first * first + second * second);
}

// V8's approach for two operands; see THIRD_PARTY_NOTICES.md.
double compute_hypotenuse_slow(double first, double second)
{
    double const first_size = std::fabs(first);
    double const second_size = std::fabs(second);
    bool const either_is_infinite = first_size == positive_infinity || second_size == positive_infinity;
    if (either_is_infinite)
    {
        return positive_infinity;
    }
    bool const either_is_nan = has_nan_bits(first_size) || has_nan_bits(second_size);
    if (either_is_nan)
    {
        return quiet_nan;
    }
    double const larger = choose_larger(first_size, second_size);
    if (larger == 0)
    {
        return 0;
    }
    double const first_share = first_size / larger;
    double const second_share = second_size / larger;
    return std::sqrt(first_share * first_share + second_share * second_share) * larger;
}

double choose_larger(double first_size, double second_size)
{
    return first_size > second_size ? first_size : second_size;
}

bool is_within_fast_contract(double first_size, double second_size)
{
    bool const are_finite_and_bounded = first_size <= fast_operand_ceiling && second_size <= fast_operand_ceiling;
    double const larger = choose_larger(first_size, second_size);
    bool const are_squares_precise = larger == 0 || larger >= fast_operand_floor;
    return are_finite_and_bounded && are_squares_precise;
}
}

#include "fp_guard_end.h"

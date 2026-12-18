#include "pun_check.h"
#include "pun_sample_point.h"

#include <skeleton_solver/strong_value.h>

SKELETON_SOLVER_CHECK_FIELDS(skeleton_solver_tests::pun_sample_point, x, y);

int main()
{
    using first_role = skeleton_solver::strong_value<struct first_role_tag, int>;
    using second_role = skeleton_solver::strong_value<struct second_role_tag, int>;
    struct strong_owner
    {
        first_role first;
        second_role second;
    };
    SKELETON_SOLVER_CHECK_FIELDS(strong_owner, first, second);
    return 0;
}

#include "pun_check.h"

#include <skeleton_solver/strong_value.h>

int main()
{
    using first_role = skeleton_solver::strong_value<struct first_role_tag, int>;
    using second_role = skeleton_solver::strong_value<struct second_role_tag, int>;
    using third_role = skeleton_solver::strong_value<struct third_role_tag, int>;
    struct three_roles
    {
        first_role first;
        second_role second;
        third_role third;
    };
    SKELETON_SOLVER_CHECK_FIELDS(three_roles, first, second);
    return 0;
}

#include "pun_check.h"

int main()
{
    struct counted_index
    {
        int count;
        int index;
    };
    SKELETON_SOLVER_CHECK_FIELDS(counted_index, count, index);
    return 0;
}

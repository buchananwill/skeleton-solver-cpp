#include <skeleton_solver_demo/element_class.h>
#include <skeleton_solver_demo/element_colour.h>

namespace skeleton_solver_demo
{
element_colour get_colour(element_class drawn_as)
{
    switch (drawn_as)
    {
    case element_class::outline:
        return element_colour{0x222222};
    case element_class::hole:
        return element_colour{0x8b4513};
    case element_class::vertex:
        return element_colour{0x222222};
    case element_class::skeleton:
        return element_colour{0x1f6feb};
    case element_class::newly_targeted:
        return element_colour{0xd100b1};
    case element_class::culled:
        return element_colour{0x999999};
    case element_class::open:
        return element_colour{0xe69500};
    case element_class::unresolved:
        return element_colour{0xd11515};
    case element_class::mark:
        return element_colour{0xd11515};
    case element_class::failed:
        return element_colour{0xffdddd};
    }
    return element_colour{0x000000};
}

element_colour get_region_colour(region_ground ground)
{
    return ground == region_ground::failed ? element_colour{0xf0d0d0} : element_colour{0xf0f0f0};
}
}

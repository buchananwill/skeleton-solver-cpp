#include <skeleton_solver_demo/element_class.h>
#include <string_view>

namespace skeleton_solver_demo
{
std::string_view spell(element_class drawn_as)
{
    switch (drawn_as)
    {
    case element_class::outline:
        return "outline";
    case element_class::hole:
        return "hole";
    case element_class::vertex:
        return "vertex";
    case element_class::skeleton:
        return "skeleton";
    case element_class::newly_targeted:
        return "new";
    case element_class::culled:
        return "culled";
    case element_class::open:
        return "open";
    case element_class::unresolved:
        return "unresolved";
    case element_class::mark:
        return "mark";
    case element_class::failed:
        return "failed";
    }
    return "unknown";
}
}

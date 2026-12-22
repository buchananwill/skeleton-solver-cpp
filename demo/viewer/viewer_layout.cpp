#include "viewer_layout.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace skeleton_solver_demo::detail
{
display_scale get_usable_scale(float reported)
{
    bool const is_usable = reported > 0 && std::isfinite(reported);
    return display_scale{is_usable ? reported : 1};
}

int get_window_extent(point_length points, display_scale scale, usable_pixels usable)
{
    double const wanted = static_cast<double>(points.value) * static_cast<double>(scale.value);
    int const largest = usable.value > 0 ? usable.value : (std::numeric_limits<int>::max)();
    return wanted < largest ? static_cast<int>(std::lround(wanted)) : largest;
}

// The side columns narrow to their least before the canvas gives up any of its extent (viewer 34).
column_widths split_columns(pixel_length available, canvas_padding padding, display_scale scale)
{
    float const contents = available.value - padding.value;
    float const side = std::clamp((contents - (canvas_extent.value * scale.value)) / 2,
                                  narrowest_side_column.value * scale.value, widest_side_column.value * scale.value);
    return column_widths{.side = side_column_width{side}, .canvas = canvas_column_width{available.value - (2 * side)}};
}
}

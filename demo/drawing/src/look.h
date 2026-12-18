#pragma once

#include "element_class.h"
#include "markup.h"

#include <string>
#include <string_view>

namespace skeleton_solver_demo::detail
{
// How each class looks: the style sheet, and the key that names them.
inline constexpr std::string_view style_sheet = R"(<style>
line{stroke-linecap:round}
text{font:12px monospace;fill:#222222}
.outline{stroke:#222222}
.hole{stroke:#8b4513}
.vertex{fill:#222222}
.skeleton{stroke:#1f6feb}
.new{stroke:#d100b1}
.culled{stroke:#999999}
.open{stroke:#e69500}
.unresolved{stroke:#d11515}
.mark{fill:none;stroke:#d11515}
.failed{fill:#ffdddd}
path.outline{fill:#f0f0f0;stroke:none}
.failed~path.outline{fill:#f0d0d0}
.large line{stroke-width:24}
.large .new{stroke-width:70}
.large .culled{stroke-dasharray:120 90}
.large .mark{stroke-width:40}
.step line{stroke-width:50}
.step .new{stroke-width:140}
.step .culled{stroke-dasharray:240 180}
.step .mark{stroke-width:80}
.key line{stroke-width:2}
.key .new{stroke-width:5}
.key .culled{stroke-dasharray:6 4}
.key .mark{stroke-width:2}
</style>
)";

inline constexpr box_paint background_paint{R"(fill="#ffffff")"};
inline constexpr box_paint panel_border_paint{R"(fill="none" stroke="#cccccc")"};

inline constexpr int line_height = 16;
inline constexpr int key_height = element_class_count * line_height;

// A sample of each class beside its name, the first sample centred at the height of the point given.
void append_key(std::string& markup, markup_point top_left);
}

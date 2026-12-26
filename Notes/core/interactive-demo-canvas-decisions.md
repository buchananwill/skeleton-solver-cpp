---
title: "Interactive Demo Canvas: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [interactive-demo-decisions.md]
verified_by: [skeleton.interactive_demo]
---

# Interactive Demo Canvas

This component of node 9's [interactive demo](./interactive-demo-decisions.md) ("demo n") fixes what the user ruled of
the canvas (SSC.D202, SSC.D203): zoom with unit size and fit, a readable look, one numbering of id labels, and an
inserted vertex that lands on its edge. The [worker](./interactive-demo-worker-decisions.md) ("worker n") fixes when a
skeleton is dimmed and the [viewer](./interactive-demo-viewer-decisions.md) ("viewer n") the controls and the window. It
fixes declarations (§1) and behaviour (§2), without function bodies. [Boundary](./boundary-decisions.md) is "node 6 n".

A point is a screen point (viewer 25). A colour called node 4's was read in its drawing at `a26142b`, unmerged.
*(interpretation)* is this writer's reading of a ruling and *(unmeasured)* what was not tried. Nothing here was
compiled, pun-checked or looked at on a screen.

## 1. Type Roster

In namespace `skeleton_solver_demo`. The first header is the drawing's and the rest are the interaction's.

`demo/drawing/include/skeleton_solver_demo/page_colour.h`

```cpp
inline constexpr element_colour background_colour{0xffffff}; // was: literals in the drawing's look.h, as is the next
inline constexpr element_colour ink_colour{0x222222};
```

`demo/interaction/include/skeleton_solver_demo/canvas_view.h`

```cpp
struct canvas_point { double x{}; double y{}; };   // points from the canvas's top left, y down
using canvas_segment = std::array<canvas_point, 2>;
using canvas_offset = strong_value<struct canvas_offset_tag, canvas_point>;
using canvas_width = strong_value<struct canvas_width_tag, double>;
using canvas_height = strong_value<struct canvas_height_tag, double>;
using points_per_length = strong_value<struct points_per_length_tag, double>;
using zoom_factor = strong_value<struct zoom_factor_tag, double>;
using wheel_notches = strong_value<struct wheel_notches_tag, double>; // above 0 zooms in
enum class opening_kind { starting_input, opened_case };
struct canvas_size { canvas_width width; canvas_height height; };
struct camera { points_per_length scale{1}; skeleton_solver::vector2 centre; };
struct canvas_view { canvas_size size; skeleton_solver_demo::camera camera; };
// No camera has a scale that is 0, negative or not finite, or a centre that is not finite (SSC.D380): where none
// results, the function gives nothing.
[[nodiscard]] std::optional<camera> make_opening_camera(solve_input const& input, canvas_size size,
                                                        opening_kind opened);
[[nodiscard]] camera make_unit_camera(solve_input const& input);
[[nodiscard]] std::optional<camera> fit_camera(solve_input const& input, canvas_size size);
[[nodiscard]] std::optional<camera> pan_camera(canvas_view view, canvas_offset moved);
[[nodiscard]] std::optional<camera> zoom_camera(canvas_view view, canvas_point fixed, zoom_factor factor);
[[nodiscard]] std::optional<camera> zoom_by_wheel(solve_input const& input, canvas_view view, canvas_point fixed,
                                                  wheel_notches turned);
[[nodiscard]] std::optional<canvas_point> map_to_canvas(canvas_view view, skeleton_solver::vector2 point);
[[nodiscard]] std::optional<skeleton_solver::vector2> map_to_caller(canvas_view view, canvas_point point);
```

`demo/interaction/include/skeleton_solver_demo/pointer.h`

```cpp
struct vertex_drag { loop_vertex vertex; skeleton_solver::vector2 from; canvas_point pressed; };
[[nodiscard]] selection pick_element(session const& shown, canvas_view view, canvas_point pointer);
[[nodiscard]] std::optional<move_vertex> make_drag_edit(vertex_drag drag, canvas_view view, canvas_point pointer);
[[nodiscard]] std::optional<insert_vertex> make_insert_edit(solve_input const& input, canvas_view view,
                                                            canvas_point pointer);
// A hole's half side is a twentieth of the visible smaller extent (viewer 22), nothing where it would not land
// inside the shape (viewer 37); the window decides neither (viewer 18, SSC.D380).
[[nodiscard]] std::optional<add_hole> make_hole_edit(solve_input const& input, canvas_view view,
                                                     canvas_point pointer);
```

`demo/interaction/include/skeleton_solver_demo/canvas_drawing.h`

```cpp
using canvas_row = strong_value<struct canvas_row_tag, int>;
using span_left = strong_value<struct span_left_tag, double>;
using span_right = strong_value<struct span_right_tag, double>;
using not_drawn_count = strong_value<struct not_drawn_count_tag, int>;
enum class id_labels { hidden, shown };
enum class label_kind { id, removed, not_drawn };        // at is an x's centre and any other label's bottom left
enum class emphasis { none, selected, dimmed };          // dimmed: an earlier skeleton while the next solves
using paint_opacity = strong_value<struct paint_opacity_tag, double>;
inline constexpr paint_opacity dimmed_opacity{0.6};
inline constexpr std::size_t max_fill_crossings = 4'194'304;   // a fill crossing more row centres gives no span
struct fill_span { canvas_row row; span_left left; span_right right; };
struct canvas_stroke { element_class drawn_as{}; skeleton_solver_demo::emphasis emphasis{};
                       std::array<canvas_point, 2> ends; };
struct canvas_dot { element_class drawn_as{}; skeleton_solver_demo::emphasis emphasis{}; canvas_point centre; };
struct canvas_label { canvas_point at; label_kind kind{}; std::string text; };
struct canvas_drawing
{
    region_ground ground{};
    std::vector<fill_span> fill;
    std::vector<canvas_stroke> strokes;
    std::vector<canvas_dot> dots;
    std::vector<canvas_label> labels;
    not_drawn_count not_drawn;
};
[[nodiscard]] std::vector<fill_span> fill_even_odd(solve_input const& input, canvas_view view);
[[nodiscard]] canvas_drawing compose_canvas(session const& shown, canvas_view view, id_labels labels);
```

`demo/interaction/include/skeleton_solver_demo/canvas_look.h`

```cpp
using stroke_width = strong_value<struct stroke_width_tag, double>;
using dot_radius = strong_value<struct dot_radius_tag, double>;
using halo_margin = strong_value<struct halo_margin_tag, double>;
using label_size = strong_value<struct label_size_tag, double>;
inline constexpr element_colour selection_colour{0x40c057};
inline constexpr halo_margin selection_margin{3};        // beyond the element on every side
inline constexpr label_size label_font_size{12};
inline constexpr stroke_width mark_ring_width{2};        // the mark's ring has the radius get_dot_radius gives
inline constexpr double longest_dashed_line = 1'000'000; // a longer line gives no dashes
[[nodiscard]] stroke_width get_stroke_width(element_class drawn_as);
[[nodiscard]] dot_radius get_dot_radius(element_class drawn_as, emphasis drawn_with);
[[nodiscard]] std::vector<std::array<canvas_point, 2>> make_dashes(std::array<canvas_point, 2> clipped);
```

## 2. Decisions / Specification

### Unit size, fit and zoom (SSC.D202, SSC.D203)

1. **The starting input opens at unit size where it fits and is fitted otherwise**, at launch and by `new`: it fits
   where the box of its finite vertices at scale 1 leaves 20 points clear on every side of the canvas
   *(interpretation)*. Worked: the 800-unit L opens at scale 1 on 840 by 840, and fitted on 800 by 600, at scale 0.6.
2. **An opened case is always fitted**, replayed or input alone, from the list, a path or the argument, even where it
   would fit at unit size.
3. **`show unit size` sets scale 1, one unit to one screen point, centred on the box of the input's finite vertices**,
   and on (0, 0) where there is none. Worked: the L on 880 by 880 has c (400, 400), so (0, 0) is drawn at (40, 840).
4. **`fit shape` sets the camera of `fit_camera`**: the same centre, with the limiting extent at 0.8 of the canvas.
   Worked: the L on 880 by 880 gets scale 0.88.
5. **The wheel zooms about the pointer by 1.1 for a notch**: a turn of w notches multiplies the scale by 1 + 0.1 |w|
   going in and divides it by that going out, which takes a trackpad's part notches with no `pow`, as lint refuses one.
6. **The wheel's limits follow the shape and always admit unit size and fit**: they are a hundredth of the lesser of 1
   and the fit's scale, and a hundred times the greater. A scale already beyond a limit is never moved backwards.
   Worked: a fit of 0.88 gives 0.0088 to 100. At 150 a notch in stays 150 and a notch out gives 136.36. At 0.005 a notch
   out stays 0.005.

### The look (SSC.D203)

7. **The canvas states its own ground and ink and takes neither from Dear ImGui's style**: node 4's white beneath
   everything, or the `failed` colour on a failed step, and node 4's ink for every label.
8. **Sizes are in points, so they hold at every zoom**:

   | Class | Stroke | Dot's radius | Selected dot |
   |---|---|---|---|
   | `outline`, `hole` | 2 | 4 | 7 |
   | `vertex`, the handle of every loop's vertices | none | 7 | 7 |
   | `skeleton`, `open`, `unresolved` | 1.5 | 4 | 7 |
   | `culled` | 1.5, dashes of 6 and gaps of 4 | 4 | 7 |
   | `newly_targeted` | 4.5 | 4 | 7 |
   | `mark` | 3 on an edge | a ring of 12, 2 wide | the same |

9. **Every drawn graph's node that is no exterior node has a dot in the `skeleton` class**, an id at or above that
   graph's `num_exterior_nodes`, so what can be picked can be seen and an exterior node keeps its input's handle alone.
10. **A selection has a halo of `selection_colour`, three points beyond the element on every side, and keeps its own
    colour**: a vertex, a node, an edge, or every edge of a selected loop, and for an exterior node its vertex's
    handle. Red stays the mark's and unresolved's.
11. **No `element_class` is added**, as node 4's key lists that enum and every picture would change (demo 55): a node's
    dot borrows a class, and selection is an `emphasis`.
12. **The painting order is ground, fill, halos, input edges, graph edges, dots, marks, labels**, so a halo hides
    nothing and nothing hides a number.

### One numbering (SSC.D203)

13. **With a current result the id labels are that solve's node and edge ids alone**, at any step: `n4` at each node
    drawn, an input vertex taking its node's by `loop_map` and no index of its own, and `e7` once for each edge drawn,
    exterior ones included. A solved edge that vertex removal made from several input edges is labelled once, at the
    middle of its first drawn input piece (SSC.D460). Worked: a square given widdershins as (0, 0), (800, 0), (800, 800), (0, 800) is reversed,
    so (0, 0) is `n3` and the edge from it to (800, 0) is `e2` (node 6 34).
14. **With no current result they are the input's own vertex indices alone**: before node 7, while a solve is awaited
    and on a refusal, `v4` on the outline and `1:v4` on loop 1, the indices that a refusal and the edits use.
15. **An id sits six points right of and six above its node or vertex, or at the middle of its edge's drawn segment**,
    at `label_font_size`, and an element has at most one.
16. **A vertex that the solve removed has an `x` in place of an id**, centred on it, wherever the ids are switched on.
    Worked: (0, 300) inserted on the L's first edge is removed at the default noise floor, so it has the `x` and
    (0, 800) is `n1`, though it is now input vertex 2.
17. **The report counts the removed vertices of every loop under the outcome's line**, as `removed vertices 1`,
    whether ids are switched on or not, and has no such line where the count is 0 or no result is current.

### An inserted vertex lands on its edge (SSC.D203)

18. **A double click inserts at the closest point of the nearest input edge within 15 points**, the lower loop and then
    edge winning a tie, and never at the pointer, which would dent the shape. The share along the edge is found on the
    canvas and applied to the caller's ends, and a coordinate that both ends share is kept bit for bit. Worked: the L at
    unit size on 880 by 880, double click at (52, 540), twelve points right of edge 0, inserts (0, 300) as vertex 1.
19. **A double click never doubles a vertex**: it inserts nothing within eight points of an input vertex, and an edge
    whose closest point is one of its ends does not take it, so a zero-length edge never does *(interpretation)*. An edge
    wholly off the canvas is neither picked nor inserted on, and a double click inserts nothing where the position it
    makes would lie more than 1 point from the closest point (SSC.D467).

## 3. Deferred (explicitly out of scope)

- The rest of what the upstream comparison left, playing the steps and a ghost of the last good skeleton first among it:
  upstream is a check for high-value omissions and no list to match (SSC.D202), and SSC.D203 takes four additions.

## 4. Retirement

- The background and ink literals in the drawing's `look.h`, for the two in `page_colour.h`, with no byte of a picture
  changed (demo 55).

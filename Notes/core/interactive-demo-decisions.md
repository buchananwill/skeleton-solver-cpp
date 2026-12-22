---
title: "Interactive Demo: Fixed Design Decisions"
type: decision-spec
area: core
status: approved
date: 2026-12-18
part_of: [standalone-solver-roadmap.md]
---

# Interactive Demo

This spec traverses node 9, Interactive demo, of the [roadmap](./standalone-solver-roadmap.md), under the
[scope spec](./standalone-solver-scope-decisions.md) ("scope n"). It fixes what the demo does without a window: the
edited input, the replay, the steps, the diagnostics and what a canvas holds. It has four components: the
[worker](./interactive-demo-worker-decisions.md) ("worker n"), the live solve off the window's thread, the
[canvas](./interactive-demo-canvas-decisions.md) ("canvas n"), zoom, look, id numbering and insertion on an edge, the
[viewer](./interactive-demo-viewer-decisions.md) ("viewer n"), the window, the third-party code and the preset, and the
[exit](./interactive-demo-exit-decisions.md) ("exit n"), the tests, verification, completion and waits. Each fixes
declarations (§1) and behaviour (§2), without function bodies. The node starts on replay of the oracle over node 6's
public types and completes only once it runs on node 7 (SSC.D103, SSC.D192).

[Headless demo](./headless-demo-decisions.md) is "node 4 n", [boundary](./boundary-decisions.md) "node 6 n",
[single-loop solver](./single-loop-decisions.md) "node 7 n" and its [proof](./single-loop-proof-decisions.md) "proof n".
Node 4's drawing was read at `02b657f`, unmerged. *(interpretation)* is this writer's reading of an approved text and
*(unmeasured)* what was not tried. No declaration here was compiled or pun-checked. **§5 holds the user's rulings on
this spec's thirteen questions** (SSC.D199, SSC.D204), and a decision that rests on one cites it by its number.

## 1. Type Roster

Everything in `demo/` is in namespace `skeleton_solver_demo`. `skeleton_solver::` is written out.

**`demo/document`, target `skeleton_solver_demo_document`: links `skeleton_solver::core` alone**

`demo/document/include/skeleton_solver_demo/source_failure.h`

```cpp
struct source_failure { std::string message; };   // was: in demo/source/source.h
```

`demo/source/source.h`

```cpp
// was: declared beside source_failure, which moves
[[nodiscard]] std::variant<scene, source_failure> read_scene(std::string const& path);
```

`demo/document/include/skeleton_solver_demo/solve_input.h`

```cpp
struct input_loop
{
    std::vector<skeleton_solver::vector2> vertices;
    std::vector<double> weights;                  // empty: all ones
};
struct solve_input                                // what one solve is given, owned
{
    std::vector<input_loop> loops;                // 0 the outline
    std::optional<skeleton_solver::perceptual_floor_length> perceptual_floor;
    std::optional<skeleton_solver::noise_floor_length> noise_floor;
    skeleton_solver::winding_policy winding{skeleton_solver::winding_policy::normalise};
};
[[nodiscard]] solve_input make_starting_input();
```

`demo/document/include/skeleton_solver_demo/input_file.h`

```cpp
enum class case_ending { input_only, recorded_outcome }; // `end`, or an `outcome` record
struct parsed_case { solve_input input; case_ending ending{}; };
[[nodiscard]] std::variant<parsed_case, source_failure> parse_case(std::string_view text);
[[nodiscard]] std::string format_solve_input(solve_input const& input);
[[nodiscard]] std::variant<parsed_case, source_failure> read_case_file(std::string const& path);
[[nodiscard]] std::optional<source_failure> write_solve_input(std::string const& path, solve_input const& input);
```

`demo/document/include/skeleton_solver_demo/number_field.h`

```cpp
[[nodiscard]] std::string format_number(double value);
[[nodiscard]] std::optional<double> parse_number(std::string_view text);
```

`demo/document/include/skeleton_solver_demo/solve_stepped.h`

```cpp
[[nodiscard]] skeleton_solver::stepped_solve_outcome solve_stepped(solve_input const& input); // once node 7 lands
```

**`demo/drawing`: node 4's, still linking `skeleton_solver::core` alone**

`demo/drawing/include/skeleton_solver_demo/element_class.h`

```cpp
enum class element_class { outline, hole, vertex, skeleton, newly_targeted, culled, open, unresolved, mark, failed };
inline constexpr int element_class_count = static_cast<int>(element_class::failed) + 1; // was: in drawing/src
[[nodiscard]] std::string_view spell(element_class drawn_as);                           // was: in detail
```

`demo/drawing/include/skeleton_solver_demo/edge_class.h`

```cpp
enum class shown_moment { step, result };
using previous_edges = std::optional<std::span<skeleton_solver::edge const>>;           // was: in detail
// Nothing for a culled edge without a target.
[[nodiscard]] std::optional<element_class> classify_interior_edge(
    skeleton_solver::edge shown, skeleton_solver::interior_edge record, previous_edges before, shown_moment moment);
```

`demo/drawing/include/skeleton_solver_demo/element_colour.h`

```cpp
using element_colour = strong_value<struct element_colour_tag, std::uint32_t>;          // 0xRRGGBB
enum class region_ground { plain, failed };
[[nodiscard]] element_colour get_colour(element_class drawn_as);
[[nodiscard]] element_colour get_region_colour(region_ground ground);
```

`demo/drawing/include/skeleton_solver_demo/index_lookup.h`

```cpp
// The index an id names among `count` elements, or nothing where it names none.
[[nodiscard]] std::optional<std::size_t> find_index(int id, std::size_t count);          // was: in drawing/src
template <typename... Ids> [[nodiscard]] int get_value(std::variant<Ids...> named);     // as `find_index` is, SSC.D380
```

`demo/drawing/include/skeleton_solver_demo/vertex_box.h`

```cpp
struct vertex_box { skeleton_solver::vector2 least; skeleton_solver::vector2 greatest; };
void append_finite_vertices(std::span<skeleton_solver::vector2 const> loop, std::vector<skeleton_solver::vector2>& finite);
[[nodiscard]] std::optional<vertex_box> find_vertex_box(std::span<skeleton_solver::vector2 const> vertices);
```

`demo/drawing/include/skeleton_solver_demo/report_lines.h`

```cpp
[[nodiscard]] std::string make_outcome_line(skeleton_solver::stepped_solve_outcome const& outcome); // was: in detail
[[nodiscard]] std::string make_diagnostic_line(std::size_t place, skeleton_solver::diagnostic const& reported);
```

**`demo/replay`, target `skeleton_solver_demo_replay`: proof §1's, linking the drawing, the document and the reader**

`demo/replay/replay_source.h`

```cpp
[[nodiscard]] std::variant<scene, source_failure> read_replay_scene(std::string const& path); // proof §1
[[nodiscard]] std::variant<skeleton_solver_oracle::case_record, source_failure> read_replay_case(
    std::string const& path);
[[nodiscard]] std::variant<std::vector<skeleton_solver_oracle::index_entry>, source_failure> read_replay_list(
    std::string const& oracle_directory);
[[nodiscard]] solve_input make_solve_input(skeleton_solver_oracle::case_input const& recorded);
```

**`tools/oracle_reader`**

`tools/oracle_reader/include/skeleton_solver_oracle/outcome_comparison.h`

```cpp
namespace skeleton_solver_oracle
{
[[nodiscard]] std::vector<std::string> find_outcome_differences( // was: proof §1's, in skeleton_solver_tests
    skeleton_solver::stepped_solve_outcome const& actual, case_record const& expected);
}
```

**`demo/interaction`, target `skeleton_solver_demo_interaction`: links the document, the drawing and the replay**

`demo/interaction/include/skeleton_solver_demo/selection.h`

```cpp
struct loop_vertex { skeleton_solver::loop_index loop; skeleton_solver::input_vertex_index vertex; };
struct loop_edge { skeleton_solver::loop_index loop; skeleton_solver::input_edge_index edge; };
using selection = std::variant<std::monostate, skeleton_solver::loop_index, loop_vertex, loop_edge,
                               skeleton_solver::node_id, skeleton_solver::edge_id>;
```

`demo/interaction/include/skeleton_solver_demo/edit.h`

```cpp
using hole_half_side = strong_value<struct hole_half_side_tag, double>;
using edge_weight = strong_value<struct edge_weight_tag, double>;
struct move_vertex { loop_vertex vertex; skeleton_solver::vector2 position; };
struct insert_vertex { loop_edge edge; skeleton_solver::vector2 position; };
struct delete_vertex { loop_vertex vertex; };
struct add_hole { hole_half_side half_side; skeleton_solver::vector2 centre; };
struct delete_hole { skeleton_solver::loop_index loop; };
struct reverse_loop { skeleton_solver::loop_index loop; };
struct set_weight { loop_edge edge; edge_weight weight; };
struct clear_weights { skeleton_solver::loop_index loop; };
struct set_perceptual_floor { std::optional<skeleton_solver::perceptual_floor_length> value; };
struct set_noise_floor { std::optional<skeleton_solver::noise_floor_length> value; };
struct set_winding { skeleton_solver::winding_policy value{}; };
using edit = std::variant<move_vertex, insert_vertex, delete_vertex, add_hole, delete_hole, reverse_loop, set_weight,
                          clear_weights, set_perceptual_floor, set_noise_floor, set_winding>;
// Nothing where the edit names what the input does not hold or cannot take.
[[nodiscard]] std::optional<solve_input> apply_edit(solve_input const& input, edit change);
```

`demo/interaction/include/skeleton_solver_demo/session.h`

```cpp
using snapshot_index = strong_value<struct snapshot_index_tag, std::size_t>;
using first_generation = strong_value<struct first_generation_tag, solve_generation>;             // worker §1
using requested_generation = strong_value<struct requested_generation_tag, solve_generation>;
enum class shown_origin { solved, recorded };
class edit_history                                                 // never empty or inconsistent, SSC.D408
{
public:
    edit_history() = default;                                      // one state, the empty input
    explicit edit_history(solve_input const& first);
    [[nodiscard]] solve_input const& get_current() const;          // read-only: only the three below move it
    [[nodiscard]] bool is_at_first_state() const;                  // every edit undone, decision 11
    void commit(solve_input state, edit made);                     // drops the states after the current one
    std::optional<edit> undo();                                    // the edit taken back, or nothing at the first
    std::optional<edit> redo();                                    // the edit made again, or nothing at the last
private:
    std::vector<solve_input> states_{solve_input{}};
    std::size_t current_{};                                        // below states_.size()
    std::vector<edit> edits_;                                      // edits_[i] made states_[i + 1] from states_[i]
};
struct session
{
    edit_history history;
    std::optional<solve_input> preview;                            // a drag in progress
    std::optional<edit> previewed;                                 // the edit that made the preview
    std::optional<skeleton_solver_oracle::case_record> opened;     // a replayed case, whole
    std::optional<first_generation> first;                         // this and the next two arrive with the worker
    std::optional<requested_generation> requested;                 // empty from each change of the input
    std::optional<solved_outcome> solved;                          // the newest to arrive, current or earlier
    std::vector<std::string> differences;                          // a current solved against opened
    shown_origin origin{};
    std::optional<snapshot_index> step;                            // empty: the result
    selection selected;
};
[[nodiscard]] session make_session(solve_input const& input);
[[nodiscard]] session make_replay_session(skeleton_solver_oracle::case_record const& record);
[[nodiscard]] std::variant<session, source_failure> open_session(std::string const& path);
[[nodiscard]] solve_input const& get_input(session const& shown);
[[nodiscard]] shown_origin get_shown_origin(session const& shown); // recorded while the record shows, SSC.D406
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::stepped_solve_outcome const>> get_shown_outcome(
    session const& shown);
[[nodiscard]] std::optional<std::reference_wrapper<skeleton_solver::graph const>> get_shown_graph(session const& shown);
void make_edit(session& changed, edit change);
void preview_edit(session& changed, edit change);
void commit_preview(session& changed);
void cancel_preview(session& changed);
void undo_edit(session& changed);
void redo_edit(session& changed);
void show_step(session& changed, std::optional<snapshot_index> step);
void show_origin(session& changed, shown_origin origin);
void select_element(session& changed, selection element);
void select_diagnostic(session& changed, std::size_t place);
void select_refusal(session& changed);
```

**The canvas's headers of this target**, `canvas_view.h`, `pointer.h`, `canvas_drawing.h` and `canvas_look.h`, are in
[canvas](./interactive-demo-canvas-decisions.md) §1.

`demo/interaction/include/skeleton_solver_demo/report_line.h`

```cpp
using diagnostic_place = strong_value<struct diagnostic_place_tag, std::size_t>;
struct refusal_place {};
using report_target = std::variant<std::monostate, diagnostic_place, refusal_place>; // what a press selects
struct report_line { std::string text; report_target selects; };
```

`demo/interaction/include/skeleton_solver_demo/inspection.h`

```cpp
[[nodiscard]] std::vector<std::string> compose_inspection(session const& shown); // of what is selected
// The report's lines (SSC.D380), each saying what a press on it selects (viewer 22); `listed` is the roster of the
// case list's entry that the case was opened from, `none` otherwise, and the session holds none (SSC.D289 Q4).
[[nodiscard]] std::vector<report_line> compose_report(session const& shown, skeleton_solver_oracle::case_roster listed);
[[nodiscard]] skeleton_solver::removed_vertex_count count_removed_vertices(session const& shown); // of every loop
```

## 2. Decisions / Specification

### What is this node's

1. **This node owns seeing and changing one solve**, and takes nothing from the nodes either side:

   | Matter | Node |
   |---|---|
   | editing one input, stepping one solve, its diagnostics, replay and comparison with the record | 9 |
   | the SVG picture and the oracle's reader | 4 |
   | validation, refusals, the public types | 6 |
   | the solve | 7, and 8 for several rings |
   | offsets, faces and strips | 10 |
   | trees, level by level | 11 |

2. **The demo uses the public API alone** (scope 38): no file of it includes a header from `solver/src`, and it decides
   nothing geometric about validity, winding, weights or completeness, which it shows as the library returns them.
3. **`solver/` is unchanged by this node**: no file, option, flag, changelog line or version.
4. **The layers run one way**: the window links the interaction, the interaction links the replay, the document and the
   drawing, and the interaction includes neither SDL nor Dear ImGui, so every behaviour here is built and tested on all
   fifteen presets.
5. **The viewer may reach the oracle's reader through the replay, for good** (SSC.D103, SSC.D204, question 2, amending
   scope §1): it reads this repository's own development data, and `skeleton_svg` still drops the reader at node 7.

### Replay, then the solver

6. **The node starts on replay**: a committed case is shown from its record, with every snapshot, diagnostic and
   refusal, through the public types that node 7's solve returns.
7. **Before node 7 an edited input has no outcome**: the canvas shows the input, the report says `not solved`, and no
   stand-in solver, nearest case or stale skeleton is shown.
8. **From node 7 the outcome shown in full is the C++ solver's for the input as shown**, made by `solve_stepped`, which
   calls `skeleton_solver::solve_skeleton_stepped` with that input's loops, weights, floors and winding and nothing else.
9. **Every live solve runs on one worker thread from the start, and the old skeleton is dimmed while a new one is
   solving** (SSC.D199, the worker spec): the newest input replaces what waits, the window waits for no solve and none
   is cancelled. A solve's cost at the corpus's largest case is *(unmeasured)*.
10. **The replay stays as the divergence debugger** (SSC.D103): while an opened case is unedited, a switch shows
    `solved` or `recorded`, and keeps the step, the camera and any selection. A case opens at `recorded` before node 7
    and at `solved` from it, and an edited one shows `solved` alone.
11. **An opened case is unedited exactly when its history stands at its first state with no preview**, so undoing to
    that state brings the record back and any other state hides it.
12. **The differences are `skeleton_solver_oracle::find_outcome_differences` of the current solved outcome and the
    record**, computed as that outcome arrives, only for an unedited opened case, and listed whole, so a difference of
    one bit that no pixel shows is still named (SSC.D204, question 4).
13. **A record is shown as recorded and never as right**: a case of the known-defect roster is labelled so, and a
    difference is listed without a judgement, as the register or a later node may explain it.
14. **A holed solve is shown as node 7 returns it until node 8 lands**, a first snapshot, `multi_ring_step_refused` and
    an incomplete result, and node 8 then changes no file of this node (SSC.D204, question 1).

### The edited input

15. **A `solve_input` is exactly what one solve is given and is never repaired**: no snapping, clamping, reordering,
    rewinding or validation, so whatever the library would refuse can be made and its refusal seen.
16. **The starting input is the L (0, 0), (0, 800), (400, 800), (400, 400), (800, 400), (800, 0)** (SSC.D201), in
    screen-pixel units, clockwise with y up, unweighted, at default options. It is no committed case, so it shows
    `not solved` until node 7 (SSC.D204, question 13).
17. **An edit that names what the input does not hold changes nothing**, and no id or index from a session, file or
    outcome is followed before its range is checked.
18. **Inserting a vertex puts it directly after the edge's first vertex, and both halves keep that edge's weight**.
    A double click gives it the edge's closest point and never the pointer's, and nothing on an edge of no length
    (SSC.D203, canvas 18 and 19). Worked: weights (1, 2, 3, 4), insert on edge 1, gives (1, 2, 2, 3, 4), and on the
    edge from (0, 0) to (0, 800) a click at caller's (12, 300), at unit size, inserts (0, 300).
19. **Deleting a vertex erases the weight of the edge leaving it, so the joined edge keeps the weight of the edge that
    entered it**, as canonicalisation's survivors do (node 6 27). Worked: weights (1, 2, 3, 4), delete vertex 2, gives
    (1, 2, 4).
20. **A loop can be taken below three vertices but not below one**, because `too_few_vertices` is worth showing and a
    loop without a vertex has nothing to select.
21. **A hole is added as a square, wound widdershins, after the last loop**: (c.x - h, c.y - h), (c.x + h, c.y - h),
    (c.x + h, c.y + h), (c.x - h, c.y + h) for centre c and half side h, with no weights. Loop 0 is never deleted.
22. **Reversing an m-vertex loop keeps each weight on its wall**: vertex j becomes m - 1 - j and edge j takes the weight
    of edge (m - 2 - j) mod m (node 6 32). Worked: (a, b, c, d) gives (c, b, a, d).
23. **The first weight set on an unweighted loop writes ones for its other edges**, and clearing writes the empty array
    again, so an unweighted loop stays unweighted until a person changes it.
24. **A weight array of the wrong length is left as it is by every edit but clearing and deleting its hole**, and
    setting a weight in it changes nothing, so an opened `weight_count` refusal stays what was opened.
25. **History is a list of whole inputs**: an edit drops the states after the current one and appends, undo and redo
    move along it, and an edit whose `format_solve_input` text is unchanged appends nothing (SSC.D204, question 5).
26. **A drag is one edit**: each movement replaces the preview from the last committed state, release commits it, and
    cancelling, or coming back to within the drag's threshold, restores that state bit for bit.
27. **A typed number is taken only when entered, by `parse_number` over the whole text, and shown by `format_number` in
    the shortest round trip**, so looking at a value never rewrites its bits. `nan`, `inf`, `-inf` and `-0` are taken.

### Files

28. **The demo has one parser of a case's input records**, proof 28's, and it lives in `demo/document`: it reads up to
    `outcome` or `end`, refuses by line what node 4 9 refuses in those records, and sizes no storage from a count.
29. **Saving writes those input records and `end`**, ASCII with LF, each number shortest round trip, each option spelled
    out, so node 7's `skeleton_svg` draws a saved input and a person can reproduce what was seen (SSC.D204, question 5).
30. **Saving replaces only a file that itself parses as `input_only`**, so it can overwrite neither an oracle record
    nor an unrelated file. **It stages the text in a directory it makes at `<path>.saving` and renames the file in it
    over the path** (SSC.D343, amending SSC.D237), so that a failed save leaves the path as it was; anything already at
    `<path>.saving` refuses the save ([issue](./ISSUE-leftover-saving-directory.md)).
31. **Opening follows the file's ending**: `recorded_outcome` opens as a replay through the reader, with its fault shown
    if that fails, and `input_only` opens as an input.

### Steps

32. **A position is a snapshot's index or the result**: opening starts at the result, stepping past the last snapshot
    reaches the result, and stepping before snapshot 0 stays there.
33. **A changed outcome keeps the position where it still exists and otherwise shows the result**, so a drag can be
    watched at one step.
34. **A step is classified as node 4 21 draws one, by the same function**: `newly_targeted` from step 1 against the step
    before, `open` for a live edge without a target, and in the result `unresolved` and no `newly_targeted`.
35. **The first failed snapshot has the `failed` ground, unless its outcome is dimmed, and can be jumped to**, and an
    index of it beyond the snapshots is reported and never followed.

### Diagnostics, refusals and inspection

36. **The report is node 4 22's lines, made by the same functions, or `solving` alone while a solve is awaited**, every
    diagnostic in the library's order, each with its `detail` beneath it, which a screen can show and a byte-compared
    picture could not (node 4 24). A current result that removed vertices has their count under the outcome's line
    (SSC.D203, canvas 17).
37. **Each diagnostic is labelled blocking or informational by `skeleton_solver::is_blocking`** and by nothing of the
    demo's own.
38. **Choosing a diagnostic with an element selects that node or edge at the result**, and one without an element
    selects nothing.
39. **Choosing a refusal selects its vertex or edge, else its loop, else nothing**, on the input as given, since a
    refusal has no graph.
40. **A selection outlives a change of step or origin, and an edge or node not in that graph is reported as `not in
    this step`**, so one element can be followed through its life.
41. **A change of the input clears a selection of a node or an edge of the graph**, so an id is never carried over to
    another solve's element. A selection in the input stays while what it names exists, an inserted vertex becomes the
    selection, and deleting what is selected clears it.
42. **The inspection says what the public types say of the selection, numbers in the shortest round trip**, and while a
    solve is awaited only what the input itself says of it:

    | Selection | Shown |
    |---|---|
    | input vertex | position, its node by `loop_map`, or that it was removed |
    | input edge | the caller's weight, its solved edge, that edge's exterior weight |
    | loop | vertex and weight counts, whether reversed |
    | node | position, in-edges, out-edges |
    | edge | source, target, basis, both parents, culled, `max_offset`, its weight where exterior |
    | nothing | the normalisation, completeness, and counts of nodes and edges |

43. **A causality magnitude is labelled as unit space**, as every other length shown is the caller's.

### The canvas

44. **The canvas has a camera of its own and not node 4's `panel_view`**, which is fixed to the shape, rounds to
    integers and has no inverse. All mapping is in doubles until a clipped point is handed to the window.
45. **Caller y points up and canvas y down, with one scale**: `x = width / 2 + (p.x - c.x) * s` and
    `y = height / 2 - (p.y - c.y) * s`. Worked: 800 by 600, c (0, 0), s 100 sends (1, 2) to (500, 100).
46. **Zooming keeps the point under the pointer still**. Worked: that view zoomed by 2 about (500, 100) has s 200 and c
    (0.5, 1), and (1, 2) still maps to (500, 100). The wheel's step and limits are canvas 5 and 6 (SSC.D202).
47. **Fitting reads the finite input vertices alone and gives the limiting extent 0.8 of the canvas**, centred on their
    box, a zero extent gives way to the other, and two zeros give scale 1. Unit size has that centre at scale 1, and
    which of the two an input opens at is canvas 1 and 2 (SSC.D202, SSC.D203).
48. **A drag adds the pointer's movement to the position the vertex had when pressed**: `x + dx / s`, `y - dy / s`,
    and under three points of movement is no edit. Worked: s 100, from (1, 2), pressed (400, 300), pointer (450, 280)
    gives (1.5, 2.2).
49. **Picking takes the nearest point within eight points, then the nearest segment within eight**: an input vertex
    wins a tie with a node and an input edge with a graph edge, so editing always has its handle. A dimmed node or edge
    is never picked. A double click, which only inserts, reaches an input edge within fifteen (canvas 18).
50. **The canvas looks as node 4's picture does, on its white and with no new class**: the same classes and colours from
    the same functions, a 24-point stub along the basis of an edge without a target, a dot for a zero length, and
    diagnostics' marks at the result alone. It adds a dot for each skeleton node and a halo on what is selected, at
    stated sizes (SSC.D203, canvas 7 to 12). A refusal marks its vertex or edge, or the whole loop where it names only
    that. While a solve is awaited the earlier skeleton is dimmed and has no mark.
51. **The region is filled even-odd by horizontal spans, one per row of canvas, with no triangulation** (SSC.D204,
    question 6, SSC.F56): Dear ImGui fills no polygon with holes, and spans also fill a crossing or half-edited input.
    An edge crosses a row's centre y where exactly one end has `end.y <= y`, crossings sort by x and pair up. Worked: a
    square from 10 to 20 with a hole from 13 to 17 gives, in row 15, 10 to 13 and 17 to 20, and in row 10, 10 to 20.
    Row r is the strip from y = r to r + 1, sampled at its centre r + 0.5, and the rows are those whose centre is on the
    canvas. Spans are clipped to [0, width] and a span of no width after clipping is dropped. The fill is bounded: where
    the edges cross more row centres than `max_fill_crossings`, 4,194,304 (64 MiB of crossings, which a 4K window of
    2160 rows reaches only with 1941 edges that each cross all of them), it gives no span, a refusal and not a failed
    allocation, as it does where the canvas is not positive and finite.
52. **What cannot be drawn is left out and counted**, as node 4 20: a non-finite point, an element out of range, a
    line with an unmappable end. The region is filled whole or not at all, as node 4's `draw_region` does (SSC.D289,
    Q8): a loop with an unmappable vertex leaves every loop out of the fill, as filling the rest would paint a hole as
    region. Lines are clipped in doubles.
53. **Ids are labels that a person switches on, off at the start, and they are in one numbering at a time** (SSC.D203,
    canvas 13 to 17): with a current result the solve's node and edge ids and an `x` on each vertex it removed, else
    the input's vertex indices. No element has two numbers and nothing dimmed has any.

### What this spec changes of other specs

54. **The amendments of other specs are ruled (SSC.D204) and are these.** The four rows of question 4 are ruled into
    node 4's and node 7's specs before node 7's demo or comparison code is written, and the implementing changes make
    the others:

    | Spec | Amendment |
    |---|---|
    | scope §1 | `skeleton_viewer` also depends, through the replay, on the oracle's reader (question 2) |
    | lint, on what `check` covers | clang-tidy of the window's two directories is `viewer check`'s (question 9) |
    | foundation 26 and 28, verification 12 | the gate's snapshot, its sixteenth preset and the held archives (question 10), and its ThreadSanitizer row, which is no preset (question 12) |
    | node 4 §1 (question 4, as are the three rows below) | the drawing's class, edge classification, colours with the page's two (canvas §1) and two report-line functions become public headers, and `source_failure` moves to the document |
    | proof §1, 28, 29 | the input parser is `demo/document`'s, and `demo/source/solve_source.cpp` reads through it and solves by `solve_stepped` |
    | proof §1, 12 | `find_outcome_differences` is the reader library's, so the tests, the parity check and the viewer share one comparison |
    | proof §1, 30 | whichever of nodes 7 and 9 lands first makes `demo/replay`, and until node 7's move `skeleton_svg` calls `read_replay_scene` |

55. **The drawing's move changes no behaviour and no byte of a picture**: the verifier holds `render`'s 93 files before
    and after byte-identical, as the picture check compares presets and not history.

## 3. Deferred (explicitly out of scope)

- Offsets, faces and strips: node 10 brings the public types.
- Trees, level by level: node 11's exit puts them in both demos.
- A switch for the sanitiser: node 13 adds it.
- Drawing a loop point by point, moving a whole loop and snapping: not needed to reach any input, as vertices can be
  inserted, moved and typed.
- Playing the steps on a timer: stepping is the exit's.
- The wavefront traces: they are the solver's internals and no public result (scope 38).
- Measuring or speeding up a slow solve: node 14.

## 4. Retirement

- `demo/source/source.h`'s `source_failure`, and the `detail` copies of what becomes public in the drawing.
- The drawing's `compose_report` over a scene, for the interaction's `compose_report` over a session (`inspection.h`,
  SSC.D380), and its private line functions, for the two in `report_lines.h`.
- The colour literals in the drawing's style sheet, which then takes them from `get_colour` and `get_region_colour`.
- `find_outcome_differences` in `tests/solve_comparison.h`, which proof §1 plans and is then never written there.

## 5. The user's rulings

All thirteen are ruled as recommended, 3 by SSC.D199 and all by SSC.D204, and are written so above or in a component.
None is open. The numbers are the questions' own.

| | Question | Ruled | Not taken |
|---|---|---|---|
| 1 | Does node 9 complete on node 7, while a holed solve still refuses its first step of several rings? (14) | Yes, as SSC.D192 says: holes are edited and replayed whole, and node 8 changes nothing here. | Completion also waits on node 8. |
| 2 | May the viewer keep a link to the oracle's reader, which scope §1's line for it does not name? (5) | Yes, and scope §1 gains the words, as SSC.D103 keeps the replay. | Replay leaves the viewer at node 7, and divergences are found by the parity check alone. |
| 3 | Does the skeleton follow a drag live? (9) | Yes, from a worker thread, with the old skeleton dimmed while a new one is solving (SSC.D199). | None: it was ruled before it was put. |
| 4 | May node 9 amend node 4's and your approved node 7 proof spec as decision 54 lists? (12, 54) | Yes: each is one home for what would otherwise be written twice. | The demo carries its own classification, parser and comparison. |
| 5 | Is the editing surface right: undo and redo, open and save of case inputs, holes added as squares, no drawing point by point? (21, 25, 29) | Yes: it reaches every input with few modes. | Drop undo or saving, or add point-by-point drawing. |
| 6 | Is an aliased span fill under an anti-aliased outline good enough? (51) | Yes: it is right for any holes and needs no triangulator. | An in-house bridge and ear clip, about 100 lines for one hole in the spike, or no fill. |
| 7 | Are SDL 3.4.22 and Dear ImGui 1.93.1 approved as standing downloads of every clone that builds the viewer? SSC.D103 approved them for the spike alone. (viewer 1 to 8) | Yes, by the recorded URLs and hashes, with no patch and nothing installed. | Vendor both, against scope 37. |
| 8 | Is "one CMake preset" a Ninja preset run from Visual Studio's x64 developer prompt, with `dev.py viewer run` for an ordinary shell? (viewer 14 to 16) | Yes: it is the repository's one generator and toolchain. | A Visual Studio generator preset, which needs no such prompt but is a second generator. |
| 9 | May `check` leave clang-tidy of the window's two directories to `dev.py viewer check`? (exit 4) | Yes: `check` stays offline in every worktree. | `check` fetches both libraries, or the window is never tidied. |
| 10 | Does the merge gate build and check the viewer as a sixteenth preset, needing both archives once? (exit 9) | Yes, or the viewer rots unseen. | It is built at this node's close and by hand afterwards. |
| 11 | Will you run the viewer from a fresh clone once, as the node closes? (exit 14) | Yes: no automatic check sees a shown window, the GPU's lines or a high-DPI screen. | The hidden-window check stands alone. |
| 12 | Shall anything run ThreadSanitizer on the worker, as no preset does? (exit 21) | A gate row with a planted race: WSL clang builds the tests with it and runs the worker's and the session's, at some 5 to 15 times their run time by Clang's documentation. It adds no preset. Its runtime is installed for clang 21, untried, and unchecked for the LLVM 22 pin. | A `linux_clang_thread_sanitised` preset in `verify all` and the gate, for every suite; or neither, and races are left to review. |
| 13 | What does the starting L show before node 7, as no committed case is that input? (7, 16) | `not solved`, with the replay one press away in the case list: the node completes on node 7, whose live solve then draws the L, so this lasts only until then. | Commit a case of it, which is new oracle data needing your agreement, and open on that; or open on `sweep_offedge_offedge_l_k1_s7919`, the same L 300 across from (100, 100). A record scaled to fit is not offered: the solve's unit space differs, so it would be no record. |

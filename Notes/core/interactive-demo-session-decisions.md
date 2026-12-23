---
title: "Interactive Demo Session: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-22
part_of: [interactive-demo-decisions.md]
verified_by: [skeleton.interactive_demo]
---

# Interactive Demo Session

This component of node 9's [interactive demo](./interactive-demo-decisions.md) ("demo n") declares the interaction, the
target that holds the edited input, the session, its edits and what the window asks of them. The demo spec fixes their
behaviour, and it held these declarations until it outgrew one file. What the canvas adds is in
[canvas](./interactive-demo-canvas-decisions.md) §1.

## 1. Type Roster

Everything here is in namespace `skeleton_solver_demo`. `skeleton_solver::` is written out.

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
    [[nodiscard]] bool is_at_last_state() const;                   // nothing to redo, SSC.D453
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

`demo/interaction/include/skeleton_solver_demo/opened_input.h`

```cpp
struct opened_input
{
    session shown;
    opening_kind kind{};                                           // canvas §1
    skeleton_solver_oracle::case_roster listed{};
};
[[nodiscard]] opened_input make_starting_opened();
// `listed` is `none` for a path that no list entry named.
[[nodiscard]] std::variant<opened_input, source_failure> open_input(std::string const& path,
                                                                    skeleton_solver_oracle::case_roster listed);
```

`demo/interaction/include/skeleton_solver_demo/panel_queries.h`

```cpp
struct entered_floor { std::optional<double> value; };             // empty: no floor
[[nodiscard]] bool is_unedited_case(session const& shown);         // demo 11
[[nodiscard]] std::optional<skeleton_solver::vector2> find_vertex_position(solve_input const& input, loop_vertex chosen);
[[nodiscard]] bool holds_edge(solve_input const& input, loop_edge chosen);
// Nothing where the input has no such edge, or its loop does not give each of its edges a weight.
[[nodiscard]] std::optional<edge_weight> find_weight(solve_input const& input, loop_edge chosen);
[[nodiscard]] std::optional<skeleton_solver::loop_index> find_selected_loop(selection chosen);
// Nothing for a refusal, no shown outcome or a solve in which no snapshot failed; the index may name no snapshot.
[[nodiscard]] std::optional<std::size_t> find_first_failed_snapshot(session const& shown);
// Nothing where the text is neither empty nor a number.
[[nodiscard]] std::optional<entered_floor> parse_floor(std::string_view text);
```

`demo/interaction/include/skeleton_solver_demo/input_selection.h`

```cpp
// An exterior node or edge of the shown solve as the input vertex or edge that the canvas halos for it (canvas 10),
// the first of them where there are several, and every other selection as it is.
[[nodiscard]] selection get_input_selection(session const& shown);
```

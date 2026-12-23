---
title: "Headless Demo: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-17
part_of: [standalone-solver-roadmap.md]
verified_by: [skeleton.oracle_reader, skeleton.headless_demo]
---

# Headless Demo

This spec traverses node 4, Headless demo, of the [roadmap](./standalone-solver-roadmap.md) under the
[scope spec](./standalone-solver-scope-decisions.md), cited as "scope n", [Foundation](./foundation-decisions.md) as
"foundation n" and the [oracle](./oracle-decisions.md) as "oracle n". A command draws a solve as SVG, and a development
library reads the oracle's files for it and for the tests (SSC.D70), and both speak in the public types that this node
declares in `solver/` (SSC.D109). §1 fixes declarations and §2 behaviour, without function bodies. *(measured)* means
probed as §5 records, *(inferred)* not run, *(interpretation)* this writer's reading of an approved text, and
*(unmeasured)* not tried.

## 1. Type Roster

```text
solver/include/skeleton_solver/    declarations alone, each exactly as scope §1 declares it
  vector2.h                vector2
  floor_lengths.h          perceptual_floor_length, noise_floor_length
  winding_policy.h         winding_policy
  element_ids.h            node_id, edge_id, exterior_id
  graph.h                  incoming_edge_ids, outgoing_edge_ids, clockwise_parent_id, widdershins_parent_id, length,
                           offset_time, node, edge, interior_edge, loop, graph
  loop_map.h               loop_map
  normalisation.h          to_unit_factor, from_unit_factor, normalisation
  diagnostic.h             diagnostic_kind, causality_oracle, causality_detail, diagnostic
  input_refusal.h          refusal_kind, loop_index, input_vertex_index, input_edge_index, input_refusal
  solve_result.h           solve_result, solve_outcome
  stepped_solve_result.h   stepped_solve_result, stepped_solve_outcome
solver/CHANGELOG.md        one line under `### API changes`, naming these headers

tools/oracle_reader/   skeleton_solver_oracle_reader: include/skeleton_solver_oracle/, src/; a header per primary type
demo/                  CMakeLists.txt
  drawing/             skeleton_solver_demo_drawing: include/skeleton_solver_demo/{scene,panel_view,svg}.h, src/
                       amended by SSC.D204: also include/skeleton_solver_demo/{element_class,edge_class,
                       element_colour,page_colour,report_lines}.h, declared by node 9 §1 and its canvas §1
  document/            skeleton_solver_demo_document, node 9's: include/skeleton_solver_demo/source_failure.h
                       (amended by SSC.D204)
  source/              skeleton_solver_demo_source: source.h, solve_source.cpp (amended by SSC.D204; node 7's
                       single-loop proof §1)
  replay/              skeleton_solver_demo_replay: replay_source.{h,cpp}, this node's oracle source renamed (the same
                       amendment)
  skeleton_svg/        skeleton_svg: main.cpp
tests/                 oracle_reader_tests.cpp, headless_demo_tests.cpp, public_types_pun_checks.cpp

skeleton_svg <case file> <svg file>       0 written | 1 input unread or malformed | 2 usage | 3 output not written
python Scripts/dev.py render [case id]    build, draw into build/render, with one page that shows what was drawn
```

**`tools/oracle_reader`**

```cpp
namespace skeleton_solver_oracle
{
using skeleton_solver::strong_value;
enum class read_fault { unreadable_file, wrong_format, unexpected_record, wrong_value_count, invalid_value,
                        out_of_range, inconsistent_count, missing_end, text_after_end };
struct read_failure { read_fault fault{}; int line{}; };                      // from 1; 0: the file as a whole
template <typename Value> using read_result = std::variant<Value, read_failure>;
using file_format = strong_value<struct file_format_tag, std::string_view>;   // a file's whole first line
struct text_record { int line{}; std::string_view text; };                    // borrows the text it was read from

[[nodiscard]] read_result<std::string> read_text(std::string const& path);
[[nodiscard]] read_result<std::vector<text_record>> read_records(std::string_view text, file_format format);
[[nodiscard]] std::vector<std::string_view> split_tokens(std::string_view text);
[[nodiscard]] std::optional<double> parse_number(std::string_view token);
[[nodiscard]] std::optional<int> parse_count(std::string_view token);         // also an id
[[nodiscard]] std::optional<std::uint64_t> parse_bits(std::string_view token); // 16 lower-case hexadecimal digits

struct number_vector { std::string token; std::uint64_t bits{}; };
enum class case_roster { none, clean, known_defect };
using suite_name = strong_value<struct suite_name_tag, std::string>;
using case_name = strong_value<struct case_name_tag, std::string>;
using case_authority = strong_value<struct case_authority_tag, std::string>;
using case_title = strong_value<struct case_title_tag, std::string>;
struct index_entry { suite_name suite; case_name name; case_authority authority; case_roster roster{};
                     case_title title; };
struct case_loop { std::vector<skeleton_solver::vector2> vertices;
                   std::optional<std::vector<double>> weights; };             // empty optional: `-`
struct case_input { std::vector<case_loop> loops;
                    std::optional<skeleton_solver::perceptual_floor_length> perceptual_floor;
                    std::optional<skeleton_solver::noise_floor_length> noise_floor;
                    skeleton_solver::winding_policy winding{}; };
struct case_record { case_input input; skeleton_solver::stepped_solve_outcome outcome; };

using clockwise_neighbour = strong_value<struct clockwise_neighbour_tag, skeleton_solver::edge_id>;
using widdershins_neighbour = strong_value<struct widdershins_neighbour_tag, skeleton_solver::edge_id>;
struct wavefront_link { std::optional<clockwise_neighbour> clockwise;
                        std::optional<widdershins_neighbour> widdershins; };
struct boundary                                                               // unit space, whole after its block
{
    std::vector<std::vector<skeleton_solver::edge_id>> inputs;
    std::vector<skeleton_solver::vector2> positions;                          // by node id
    std::vector<std::optional<skeleton_solver::offset_time>> max_offsets;     // by interior edge, from the first
    std::vector<bool> accepted;                                               // by id, below the accepted count
    std::vector<wavefront_link> links;                                        // by interior edge, from the first
};
struct trace { int num_exterior_edges{}; std::vector<boundary> boundaries; };

[[nodiscard]] read_result<std::vector<number_vector>> read_numbers(std::string_view text);
[[nodiscard]] read_result<std::vector<index_entry>> read_index(std::string_view text);
[[nodiscard]] read_result<case_record> read_case(std::string_view text);
[[nodiscard]] read_result<trace> read_trace(std::string_view text);
[[nodiscard]] std::string make_case_id(index_entry const& entry);
[[nodiscard]] std::string make_case_path(index_entry const& entry);           // relative to tests/oracle
[[nodiscard]] std::string make_trace_path(index_entry const& entry);
[[nodiscard]] std::string_view spell(read_fault fault);
}
```

**`demo/`**

```cpp
namespace skeleton_solver_demo
{
using skeleton_solver::strong_value;
struct scene { std::vector<std::vector<skeleton_solver::vector2>> loops;      // as the caller gave them, 0 the outline
               skeleton_solver::stepped_solve_outcome outcome; };

struct panel_point { int x{}; int y{}; };                                     // a panel is 10000 units square, y down
using view_unit = strong_value<struct view_unit_tag, double>;                 // caller's length per panel unit
struct panel_view { panel_point inset; skeleton_solver::vector2 top_left; view_unit unit{1}; };
[[nodiscard]] std::optional<panel_view> fit_view(scene const& drawn);
[[nodiscard]] std::optional<panel_point> map_point(panel_view const& view, skeleton_solver::vector2 point);
[[nodiscard]] std::string draw_svg(scene const& drawn);

struct source_failure { std::string message; };      // was: source.h; demo/document's source_failure.h (SSC.D204)
[[nodiscard]] std::variant<scene, source_failure> read_scene(std::string const& path);
}
```

## 2. Decisions / Specification

### Layers

1. **The demo has three targets in one direction**: `skeleton_svg` links the source, the source links the drawing
   and (amended by SSC.D211) `demo/document`, and the drawing links `skeleton_solver::core` alone. The reader is linked
   by the replay, which the tests and the viewer use and `skeleton_svg` does not (amended by SSC.D204; node 7's
   single-loop proof 30).
2. **The drawing takes the public types as they are**, so node 7's solve and node 9's replay (SSC.D103) hand it a
   `stepped_solve_outcome` with no mapping. The `scene` adds only what that cannot say, the caller's loops, which a
   refusal does not hold and a result holds only canonicalised. Node 7 replaces `read_scene` in `skeleton_svg` and
   changes no drawing.
3. **"No dependency" means nothing from outside this repository but the standard library** (scope 36, SSC.D108):
   until node 7 the roadmap has the demo draw the oracle's files and SSC.D70 lets it use the reader for that, while
   the drawing keeps scope §1's "the library and nothing else" to the letter.
4. **`solver/` gains §1's declarations and learns nothing of this node** (SSC.D109, scope 44):
   - they are scope §1's public output types, the `vector2` those need, and the two floors and `winding_policy` that
     the reader needs (SSC.D109 as amended);
   - they bring no function of the API, no behaviour and no enumerator that scope §1 lacks, and any change to them is
     node 6's;
   - the changelog's line lists them, the version stays `0.1.0-dev`, and the smoke includes each new header;
   - the top-level build alone adds `demo/` and `tools/oracle_reader/`, and the source check on `solver/` also refuses
     the names of both and of their targets.

### The reader

5. **The reader is standard library and `solver/`'s public headers only** (SSC.D70, SSC.D108): it links
   `skeleton_solver::core` for them and is never installed.
6. **The reader returns the public types and copies none** (SSC.D109). It declares only what scope §1 has no type for:
   the case's owned input, the index, the numbers and the trace.
7. **The grammar is oracle §1's as amended by SSC.D105**: in a trace `exterior <count>` follows `boundaries <count>`.
   A trace's interior edges start at that count, which is stated and never inferred from the records present.
8. **Every read returns a `read_result`, with no exception, assertion, output or exit**: the first fault stops it and
   names the line. A caller prints `<path>:<line>: <fault>`.
9. **A file is refused for what oracle 31 lists, and also for** a record out of order, an id or reference outside its
   live range, a new id without its records, a count its records do not meet, a solve with no snapshot, text after
   `end`, and in the index a suite or name outside `[a-z0-9_]`. A consumer can then index what it was given and join a
   path from it. None of these refused a file of node 3's prototype export *(measured)*.
10. **No count from a file sizes storage before the records it counts have been read**, so a wrong count is a fault
    and never an allocation.
11. **A block applies to the state before it** (oracle 28), and the reader returns each snapshot and boundary whole.
    `detail` stays empty, as the format has none.
12. **`parse_number` takes exactly the format's numbers**: `nan`, `inf`, `-inf`, or digits, sign, point and exponent
    read by `std::from_chars` over the whole token, out of range being a failure (oracle 25). It refuses the other
    words and forms that `from_chars` would accept.
13. **Every platform proves its reader on `numbers.txt`** by the test `skeleton.oracle_reader.numbers.bits_<digits>`,
    one row per line, compared by bits and a NaN by being NaN (oracle 26).
14. **Node 5 and later nodes link the reader into tests and tools, never into `solver/`**: a node's data has a first
    line of its own (oracle 32) and is read through `read_records`, `split_tokens` and the parsers, by a reader that
    node's spec adds to this library. Where a public type of §1 says the value, that reader returns it and declares no
    copy.

### The command

15. **`skeleton_svg` has one form**, two paths and no option. A refused or failed solve is a picture and exits 0. A
    non-zero exit says why on standard error, and exits 1 and 2 touch no output.
16. **`python Scripts/dev.py render [case id]` is how a person or agent runs it** (SSC.D61): it builds
    `windows_msvc`, empties `build/render` and draws the 93 cases of `single`, `weighted` and `holed`, or the one named
    case of any suite. It writes `index.html` beside them with each id, title and roster, and ends with
    `render: PASS`, `FAIL` or, with no committed oracle, `INCOMPLETE` (foundation 27).

### The picture

17. **One file shows the whole solve**: `result.graph` in a 640 px panel, a report and a key beside it, then one 240 px
    panel per snapshot, five to a row and labelled `step <s>`. The width is 1280 and the height grows.
18. **All panels of a file share one view, fitted to the finite input vertices alone**, so steps are comparable and a
    stray node cannot shrink the shape. The larger extent spans 8000 of the panel's 10000 units and the shape is
    centred. The margin held every node of the corpus, the worst being 8.9% of the extent outside *(measured)*.
19. **The caller's y points up and the panel's down**, with one scale for both axes:
    `x = inset.x + floor((p.x - top_left.x) / unit + 0.5)`, `y = inset.y + floor((top_left.y - p.y) / unit + 0.5)`,
    `top_left` being least x and greatest y, `unit` the larger extent divided by 8000, and `inset`, on each axis,
    `(10000 - span) / 2` in integers, `span` being `floor(extent / unit + 0.5)`. Worked example, a square from (0, 0)
    to (4, 4): unit 0.0005, (0, 4) maps to (1000, 1000), top left, and (0, 0) to (1000, 9000), bottom left.
20. **Degenerate and unrepresentable geometry is shown or counted, never guessed**:
    - a unit that is zero becomes 1, so a shape with no extent is a dot at the centre;
    - with no finite vertex or a non-finite extent nothing is drawn, and the report says `no drawable extent`;
    - a point that is non-finite or maps beyond 1,000,000 units in either axis is not drawn, nor a line to it, and a
      point merely outside the panel is clipped. The panel's label counts both as `not drawn <n>` and `outside <n>`;
    - an id or index outside what the outcome or the loops hold is never followed: its element is not drawn and is
      counted as `not drawn`, as a replay may hand the drawing a broken result.
21. **Each element has one look and one SVG class**, which the key names:

    | Class | Drawn as |
    |---|---|
    | `outline`, `hole`, `vertex` | input edges, dark and brown; input vertices as dots; the region filled even-odd |
    | `skeleton` | an interior edge with a target that is neither `new` nor `culled`, blue; a zero-length one or self-loop is still a dot |
    | `new` | from step 1, in the steps alone, a live edge whose target the step before did not have, heavy magenta |
    | `culled` | a culled edge with a target, dashed grey; one without is not drawn |
    | `open`, `unresolved` | a live edge without a target, a stub of 400 units along its basis: amber in a step, red in the result; a dot if a basis component is non-finite or beyond 2 |
    | `mark` | in the large panel alone, one for each diagnostic's element and for a refusal's index where it has one: a red ring on the node, the vertex or the edge's source |
    | `failed` | the ground of the first failed snapshot's panel, pale red |
22. **The report is a line for the outcome, then one per diagnostic in order**: `solved, complete` or
    `solved, incomplete`, with `, first failed step <s>` where there is one; `refused <kind>` with its loop and index;
    each diagnostic's number and kind, with oracle, element and magnitude where it has them. The drawing spells each
    enumerator itself, as scope §1 does, since it cannot link the reader and no API function spells one.
23. **A refusal is drawn from its input**, with the one large panel, no steps and the mark of its loop and index.
24. **No detail, title or path enters a picture**, only fixed words, enumerators' spellings and numbers, so nothing
    needs escaping and moving a file changes no byte.

### Bytes

25. **A picture is ASCII with LF and a final newline, written in binary, its records in input, panel and id order.**
26. **Every number in it is an integer but a diagnostic's magnitude**, which is `std::to_chars` in scientific shortest
    form, or `nan`, `inf` or `-inf`. No stream, locale or `printf` formats any of them. A stub's two offsets are each
    truncated to an integer before they are added to its start.
27. **No floating-point addition or subtraction in the drawing takes a product or a halving as an operand**, as a
    compiler may fuse it. A mapping of that shape gave other bytes wherever it was contracted, and decision 19's gave
    the same bytes in thirteen builds, five of them contracted *(measured)*. This stands in for a flag, pragma or guard:
    MSVC's `/fp:precise` did not undo a preset's `/fp:contract` *(measured)*, lint refuses the pragma, and the guard is
    private to the library (scope 38).
28. **The same scene gives the same bytes on every supported platform**, proved by the picture check of decision 33.

### Proof of the exit

29. **`skeleton.oracle_reader` has rows for** the numbers, every fault on planted text, hand-written blocks that add,
    change and forget records, CRLF, the index, and `corpus.<id>` for all 1,071 cases. A corpus row reads case and
    trace and holds boundaries to snapshots and the two exterior counts to each other.
30. **`skeleton.headless_demo.render.<id>` covers all 1,071 cases through the replay** (CT.R2; amended by SSC.D204,
    node 7's single-loop proof 30) and asserts:
    - one panel per snapshot and the result, or one for a refusal;
    - in each, one line per input edge and per interior edge with a target, in its class;
    - in the large panel, one mark per diagnostic element and per refusal index;
    - each diagnostic's and refusal's kind in the report as the case file spells it;
    - the larger input extent spans 8000 units, within one, and every vertex and node lies inside the panel;
    - the same bytes from a second drawing (CT.R9).
31. **Hand-written scenes cover what the corpus lacks** (CT.R10): the worked example, a shape with no extent, an
    overflowing one, non-finite and far points, ids out of range, each class, each refusal index, every enumerator of
    the three kinds it spells, and an integer shape that gives identical bytes when translated by 2^40 and,
    separately, when scaled by 2^-1000 and by 2^900.
32. **A green row says that a record was drawn, never that it is right**: a known-defect case renders green and is no
    expectation of a solve (oracle 49), and no picture is committed as a golden (CT.R4, CT.R11).
33. **The picture check runs after the suites of an unfiltered `test`, in `verify` and in the gate**, outside CTest as
    the smoke is and under the preset's emulator. On each preset it draws the 93 roster cases and requires exit 0 and a
    file that Python's XML parser reads with root `svg`, and one call for each of exits 1, 2 and 3. `verify` and the
    gate also require every preset's files byte-identical to `windows_msvc`'s.
34. **The gate proves the picture check on plants**: a cut file, a missing file, one changed byte and a wrong exit each
    fail it, and so does a demo name planted in `solver/`.
35. **A person is shown the pictures once, as the node closes**: the lead gives the user `render`'s page of the 93,
    and the journal records what was said. No test waits on it, and a later change of drawing does not repeat it
    unless the lead asks.
36. **The exit is unprovable until node 3's corpus is committed**: so are the rows of decision 13, the index and corpus
    rows, every render row, the picture check and the viewing. The public declarations, the planted and hand-written
    rows, mapping, formatting and layering are provable before. The node completes only on the committed corpus, and no
    prototype export enters the tree.

### Joining the build

37. **All four targets build in all fifteen presets with no option of their own**, in the preset's exception and RTTI
    mode, under the forced mode check, each compiler's whole warning set and fatal linker warnings. None uses `catch`.
38. **`check` covers them as it covers tests**: format, text rules and clang-tidy with both new include roots. The pun
    check of foundation 23 runs over every struct and parameter list of §1, the public types in this node rather than
    node 6, with scope 68's two exemptions alone.
39. **The tests find `tests/oracle` by one compile definition on the test target** and register each case's rows from
    the index (oracle 37). Every row is a manifest line, and an unreadable index loses them and so fails.
40. **The gate's snapshot and cleanliness report add `demo/` and `tools/oracle_reader/`** beside what foundation 26
    names.
41. **The tiers are node 1's**: the loop is `test windows_clang_sanitised`, a unit closes on `verify`, and on
    `verify all` where it writes number reading, mapping or formatting, which differ by platform (verification 4,
    SSC.D108). The node closes on `gate`.
42. **The implementing change edits `CLAUDE.md`'s Commands** to add `render` and the picture check, and the node
    completes with `verified_by: [skeleton.oracle_reader, skeleton.headless_demo]`.

### What waits

43. **The node starts once node 1's unit 2 has a first verified loop and its pun check built (SSC.D158, amending
    SSC.D116's "closed"), and finishes only after node 1's gate and node 3's committed
    corpus** (SSC.D116). Its first slice is §1's public headers and the reader, which node 5 also waits on.

## 3. Deferred (explicitly out of scope)

- Drawing the C++ solver's results and where `skeleton_svg` then takes its input: node 7's spec.
- `hole`, `solve_options`, the API's functions, validation, every behaviour and any change to the public types: node
  6's spec, or node 7's for the solve (decision 4).
- Weights, ids, zoom and selection in the picture: node 9's inspector, as they crowd a static one.
- Offsets, faces and trees: nodes 10 and 11 bring the public types and what the drawing then takes.
- Primitive vectors and their readers: node 5's spec (decision 14).
- A legible shape beyond the double range's extent: none is in the corpus, and decision 20 names it in the picture.

## 4. Retirement

- None.

## 5. What was probed

A throwaway C++ reader and drawing ran on 2026-12-17 over node 3's prototype export, which predates SSC.D105's line.

- **Corpus:** 1,071 cases and 14,673 snapshots; at most 81 snapshots, 355 edges and 28 diagnostics in a case, 20
  snapshots in a roster. Input extents ran from 2 to 1,550 and coordinates to 1e13; no vertex or node was non-finite.
- **Bytes:** all 1,071 pictures, 284 MB in memory and at most 3.5 MB each, hashed alike in thirteen builds over MSVC,
  VS clang, WSL GCC and clang, and ARM64 GCC and clang under QEMU. All read the 39 numbers of `numbers.txt` right.
- **Cost:** reading and drawing all cases took 1 to 1.4 s on Windows, 6 s in WSL on the mounted drive, 23 to 38 s under
  QEMU and 30 s sanitised, against the 300 s limit of a suite.
- **Legibility:** six pictures were looked at in headless Edge by the writer: holes, a failed step, a refusal, 1e13
  from the origin, the farthest stray node and the largest case. The key was not drawn.
- **Refusals:** a Python check of decision 9's ranges, order and completeness over every case and trace found none to
  refuse, and five planted faults each fired it.
- **Declarations:** §1's two C++ blocks over scope §1's public types, as one file, compiled on MSVC and VS clang with
  exceptions and RTTI off, and the pun check held on 214 ordered pairs of fields.
- **Not run:** a C++ trace reader and its cost, a trace with `exterior`, the refusals in C++, each public header by
  itself and in the smoke, a drawing over the public types, the parameter lists' pun check, lint and the whole warning
  sets, the render operation, the picture check and its process cost, other viewers.

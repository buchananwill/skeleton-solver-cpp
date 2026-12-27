---
title: "Interactive Demo Viewer: Fixed Design Decisions"
type: decision-spec
area: core
status: completed
date: 2026-12-18
part_of: [interactive-demo-decisions.md]
verified_by: [skeleton.interactive_demo]
---

# Interactive Demo Viewer

This component of node 9's [interactive demo](./interactive-demo-decisions.md) ("demo n") fixes the window over it, the
third-party code that only the window uses, and the preset and commands that reach it. What proves them is the
[exit](./interactive-demo-exit-decisions.md) spec's ("exit n"), and what it paints is the
[canvas](./interactive-demo-canvas-decisions.md) spec's ("canvas n"). It fixes declarations (§1) and behaviour (§2),
without function bodies. [Scope](./standalone-solver-scope-decisions.md) is "scope n",
[foundation](./foundation-decisions.md) "foundation n", [verification](./verification-decisions.md) "verification n" and
[lint](./lint-decisions.md) "lint n".

*(spike)* is what the viewer spike measured on this machine (SSC.F56, the message of `e10aafd`), evidence and no draft
(SSC.D104). *(source)* was read by this writer on 2026-12-18 from the official release API or the official archive, §5.
*(unmeasured)* was not tried, and nothing here was built. A question is one of demo §5's, all ruled (SSC.D204).

## 1. Type Roster

**The two dependencies**, both the newest release on 2026-12-18 and neither a prerelease *(source)*

| | SDL | Dear ImGui |
|---|---|---|
| Version, tag | 3.4.22, `release-3.4.22` | 1.93.1, `v1.93.1` |
| Commit | `4efb4a0d95e8187a77f2574d197e6843e483c5bf` | `1ddd7ee13d12cf2663ca175141e38398fab39711` |
| Licence | zlib, copyright 1997-2026 Sam Lantinga | MIT, copyright 2014-2026 Omar Cornut |
| Official source | `libsdl-org/SDL` on GitHub, the release's own asset | `ocornut/imgui` on GitHub, the tag's archive, as the release has no asset |
| Obtained | CMake `FetchContent`, by the URL and hash below | the same |
| Bytes | 15,668,511 | 2,204,434 |

`demo/third_party/CMakeLists.txt`

```cmake
FetchContent_Declare(sdl3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
    URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
    DOWNLOAD_DIR "${CMAKE_SOURCE_DIR}/build/downloads")
FetchContent_Declare(imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1.tar.gz
    URL_HASH SHA256=ab054563b427b32d3096a1bd975813d355aaabecfeb537f13cfda9d1dedfe2af
    DOWNLOAD_NAME imgui-1.93.1.tar.gz
    DOWNLOAD_DIR "${CMAKE_SOURCE_DIR}/build/downloads")
# SDL   on: SDL_STATIC
#       off: SDL_SHARED SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL
#            SDL_AUDIO SDL_CAMERA SDL_GPU SDL_HAPTIC SDL_HIDAPI SDL_JOYSTICK SDL_POWER SDL_SENSOR
#            SDL_SYSTEM_ICONV
# skeleton_solver_imgui, static
#   sources: imgui, imgui_draw, imgui_tables, imgui_widgets, backends/imgui_impl_{sdl3,sdlrenderer3}: each .cpp
#   public definitions: IMGUI_DISABLE_OBSOLETE_FUNCTIONS IMGUI_DISABLE_DEFAULT_FONT_BITMAP
```

`demo/THIRD_PARTY_NOTICES.md` carries each full notice of what is compiled in

| Inside | Component and version | Licence |
|---|---|---|
| SDL | stb_image 2.30 | MIT or public domain, taken as MIT |
| SDL | miniz 1.15 | Unlicense |
| SDL | qsort 1.16, G. McCaughan | zlib |
| SDL | SDL_rotate, from A. Schiffler's SDL_gfx; no version stated | zlib |
| SDL | yuv2rgb, A. Descamps; no version stated | BSD-3-Clause |
| SDL | libm, from fdlibm; no version stated | Sun's permissive notice |
| SDL | imKStoUCS; no version stated | MIT |
| SDL | Khronos API headers, as bundled | MIT or Apache-2.0, per file |
| SDL | OpenGL header from Mesa, B. Paul and VMware | MIT |
| SDL | a pixel read from Collabora; SDL_vulkan.h, M. Callow | zlib |
| SDL | dlmalloc 2.8.6; `strtok_r` from PDCLib | CC0 |
| SDL | debug font, the IBM VGA glyphs; CRC, murmur3, calendar and blending routines; PDCLib's search | public domain |
| Dear ImGui | stb_truetype 1.27, stb_rect_pack 1.02, stb_textedit 1.15, each slightly modified there | MIT or public domain, taken as MIT |
| Dear ImGui | ProggyForever font, minimal | MIT, Disco Hello and Tristan Grimmer |
| left out by the options | hidapi 0.14.0; ProggyClean font | none owed |

`CMakeLists.txt`

```cmake
option(SKELETON_SOLVER_VIEWER "Build the interactive demo; fetches SDL3 and Dear ImGui" OFF)
if(SKELETON_SOLVER_VIEWER)
    add_subdirectory(demo/third_party)  # ahead of the build mode and the warnings
endif()
```

`demo/CMakeLists.txt`

```cmake
if(SKELETON_SOLVER_VIEWER)
    add_subdirectory(viewer)            # document, replay and interaction are added in every preset
endif()
```

`CMakePresets.json`

```json
{
    "name": "windows_viewer",
    "inherits": "windows_msvc",
    "cacheVariables": {"CMAKE_C_COMPILER": "$env{VCToolsInstallDir}bin/Hostx64/x64/cl.exe", "SKELETON_SOLVER_VIEWER": {"type": "BOOL", "value": "ON"}}
}
```

`demo/viewer/CMakeLists.txt`

```cmake
add_library(skeleton_solver_demo_viewer STATIC)     # the window: the interaction, SDL3 and Dear ImGui
add_executable(skeleton_viewer main.cpp)            # links it alone
# the library defines the oracle's directory, and gives every program that links it utf8_paths.manifest (decision 38)
```

`demo/viewer/main.cpp`

```text
skeleton_viewer [case file]      0 closed | 1 input unread or malformed | 2 usage | 3 no window
```

`demo/viewer/viewer_state.h`, in namespace `skeleton_solver_demo`

```cpp
using screen_origin = strong_value<struct screen_origin_tag, canvas_point>;
using case_filter_text = strong_value<struct case_filter_text_tag, std::string>;
using open_path_text = strong_value<struct open_path_text_tag, std::string>;
using save_path_text = strong_value<struct save_path_text_tag, std::string>;
using viewer_message = strong_value<struct viewer_message_tag, std::string>;
using case_list = std::variant<std::vector<skeleton_solver_oracle::index_entry>, source_failure>;
enum class hole_placement { idle, armed }; // armed: the next primary click on the canvas places a hole
struct field_texts { case_filter_text filter; open_path_text open; save_path_text save; };
struct viewer_state
{
    session current;
    solve_worker worker;              // from node 7, and one for every session
    std::variant<opening_kind, skeleton_solver_demo::camera> camera; // the kind until a frame knows the canvas's size
    canvas_size canvas;               // of the last frame
    screen_origin origin;             // the canvas's top left, of the last frame
    std::optional<vertex_drag> drag;
    hole_placement placement{};
    id_labels labels{};
    case_list cases;
    field_texts fields;
    viewer_message message;
    skeleton_solver_oracle::case_roster listed{}; // of the list entry the case was opened from
};
[[nodiscard]] viewer_state make_viewer_state(session const& opened, opening_kind opened_as, case_list cases); // starts the worker
// The one way a session enters the window: it also drops a pending drag and an armed placement (SSC.D452).
void replace_session(viewer_state& state, opened_input const& opened);
```

`demo/viewer/sdl_host.h`, in namespace `skeleton_solver_demo`

```cpp
enum class renderer_choice { preferred, software };
enum class window_status { open, closed };
enum class window_visibility { hidden, shown };
using frame_count = strong_value<struct frame_count_tag, std::uint64_t>;
struct window_shutdown { void operator()(SDL_Window* window) const; };
struct renderer_shutdown { void operator()(SDL_Renderer* renderer) const; };
struct imgui_shutdown { void operator()(ImGuiContext* context) const; };
struct sdl_host                       // destroyed from the last member up
{
    std::unique_ptr<SDL_Window, window_shutdown> window;
    std::unique_ptr<SDL_Renderer, renderer_shutdown> renderer;
    std::unique_ptr<ImGuiContext, imgui_shutdown> imgui;
    frame_count presented_frames;
};
[[nodiscard]] std::variant<sdl_host, source_failure> open_host(renderer_choice choice); // the window still hidden
[[nodiscard]] window_status poll_events(sdl_host& host);
void render_frame(sdl_host& host, viewer_state& state);
void present_frame(sdl_host& host);
[[nodiscard]] bool should_show_window(frame_count presented, window_visibility visibility);
[[nodiscard]] window_status run_frame(sdl_host& host, viewer_state& state); // shows the window after the first
```

`demo/viewer/panels.h`, in namespace `skeleton_solver_demo::detail`, each panel its own `.cpp`

```cpp
void draw_viewer(viewer_state& state);
void draw_case_panel(viewer_state& state);
void draw_input_panel(viewer_state& state);
void draw_canvas_panel(viewer_state& state, pixel_length height_below); // leaves it free beneath the canvas
void draw_step_bar(viewer_state& state);
void draw_view_buttons(viewer_state& state);
void draw_edit_buttons(viewer_state& state);
void draw_report_panel(viewer_state& state);
void draw_inspection_panel(viewer_state& state);
```

`demo/viewer/case_files.h`, `option_fields.h` and `outcome_switches.h`, in namespace `skeleton_solver_demo::detail`

```cpp
// A file that does not open leaves the session as it was and shows why.
void open_file(viewer_state& state, std::string const& path, skeleton_solver_oracle::case_roster listed);
// Writes the shown input to the save field's path and shows what came of it; an empty path writes nothing.
void save_input(viewer_state& state);
void draw_option_fields(session& changed);
void draw_outcome_switches(session& changed);
```

## 2. Decisions / Specification

### Third-party code

1. **The window has two dependencies, at §1's pins, and no other** (scope 37, SSC.D25, SSC.D204, question 7): no file
   dialog, image, font, maths or triangulation library is added.
2. **They are fetched by `demo/third_party` from their official URLs, held to their SHA-256, and only when
   `SKELETON_SOLVER_VIEWER` is on.** Both hashes were reproduced by a fresh download *(source)*, and SDL's equals the
   digest GitHub publishes for the asset.
3. **An archive is kept in `build/downloads` and used again when its hash matches** *(unmeasured)*, so one download
   serves every later configure and the gate needs no network after it.
4. **Nothing third-party is committed, patched, installed, or found on the system**: no vendoring, submodule or
   `find_package`.
5. **Nothing that an agent writes goes to SDL** (SSC.D115): no report, patch or pull request. The agent instructions
   inside SDL's archive are another project's, govern contributions to it and bind nothing here.
6. **SDL is static and trimmed as §1 lists**, which built and ran *(spike)*, and drops hidapi with its choice of
   licences. Its system iconv is off (SSC.D546): a toolchain's `iconv.h` can rename the calls to a library nothing
   links, and the window needs only SDL's own UTF conversions. Turning it off also skips SDL's `HAVE_SA_SIGACTION`
   and `HAVE_ST_MTIM` checks, which SDL 3.4.18, the Linux preset's SDL, makes only with it on; the viewer reaches
   neither (SSC.D547).
7. **The notices name everything compiled into the viewer and live in `demo/`, never in `solver/`**, as a host that
   vendors the library owes none of them. §1's table is the spike's scan and this writer's search of SDL's sources for
   other holders, narrowed by the options. It may name more than is linked, and the implementer settles it from the
   preset's dependency list before the merge.
8. **A pin moves by a recorded decision that replaces version, commit, URL, hash and notices together.** A mismatched
   hash fails and is never refreshed to pass, which matters as GitHub generates Dear ImGui's archive.

### Build

9. **The option is the root's and off by default**, and `solver/` has no option, name or include for it (scope 44).
10. **The fifteen presets never configure, fetch, compile or need either dependency**, or a C compiler for them, so
    every existing operation works offline in a fresh worktree.
11. **The two third-party targets inherit neither the warning sets, warnings as errors nor the forced mode header**,
    which gave about 10,000 warnings each *(spike)*: SDL keeps its own flags, and Dear ImGui is built with exceptions
    and RTTI off. No `D9xxx` command-line warning appears.
12. **Their headers are system headers to this repository's code, by a means that works at CMake 3.24**, as
    `FetchContent`'s `SYSTEM` argument is newer. The spike's source was then silent under the whole sets.
13. **The viewer's own targets take the repository's whole warning set, fatal linker warnings and the mode**, with no
    suppression.

### The preset and the commands

14. **The one preset is `windows_viewer`: MSVC, x64, Release, Ninja, inheriting `windows_msvc`** (SSC.D204,
    question 8), so it adds an option and no second toolchain: its C compiler is named by the absolute path of the
    parent's C++ compiler (SSC.D313).
15. **A fresh clone needs Visual Studio 2022 with its CMake tools, a network once, and these three commands in its x64
    developer prompt**, with no Python, install or other download *(the prompt's own CMake and Ninja unmeasured)*:

    ```text
    cmake --preset windows_viewer
    cmake --build build/windows_viewer --target skeleton_viewer
    build\windows_viewer\demo\viewer\skeleton_viewer.exe
    ```

16. **`python Scripts/dev.py viewer run [case id]` does the same from an ordinary shell** (SSC.D61), in the environment
    built from scratch, with no timeout on the running window. It is a person's: an agent runs `viewer check`.
17. **`windows_viewer` is none of the fifteen**: `configure`, `build`, `test` and `verify` keep their lists, and only
    `viewer` and the gate build it.

### The window

18. **The window is a shell over the interaction and decides nothing it could decide**: panels hand it edits,
    selections and positions, and paint what `compose_canvas`, `compose_inspection` and `compose_report` return; a hole's
    half side and placement are `make_hole_edit`'s (SSC.D380).
19. **It starts on the case file it is given, else on the starting input**, and a bad argument opens no window.
20. **The layout is fixed, in three columns without docking, and the side columns yield to the canvas** (decision 34):
    cases, files, input with its edit buttons, and options on the left; canvas with the step bar and view buttons in
    the middle; report and inspection on the right. Docking is on another branch of Dear ImGui *(spike)*.
21. **The case list is the committed index's, by id and roster with a filter**, from the source tree's `tests/oracle`,
    and says so where there is none. It shows no title, as titles are UTF-8 and the embedded font is minimal.
22. **The controls are these** (SSC.D202, SSC.D203), and each also has a button or field where it takes a value:

    | Control | Does |
    |---|---|
    | left press; drag on a vertex | selects; moves the vertex |
    | double click within 15 points of an input edge | inserts a vertex on that edge, at its closest point |
    | Delete | deletes the selected vertex |
    | Shift+Delete | deletes the hole that holds the selection |
    | H over the canvas | adds the hole that `make_hole_edit` gives at the pointer: a half side of a twentieth of the visible smaller extent, where it lands inside the shape (decision 37) |
    | Escape | cancels a drag or an armed placement, else clears the selection |
    | middle or right drag; wheel | pans; zooms at the pointer |
    | `show unit size` button | one unit to one screen point, centred on the shape |
    | `fit shape` button, or F | fits the shape |
    | step bar: slider, position, first, back, forward, last | moves to and names the step (decision 35) |
    | Left, Right; Home, End | the step before or after; snapshot 0, the result |
    | buttons: add hole, delete vertex, undo, redo | add hole arms a placement (decision 37); the others as Delete, Ctrl+Z and Ctrl+Y do |
    | Ctrl+Z; Ctrl+Y | undo; redo |
    | I | switches the id labels |
    | fields | coordinates, a weight, both floors, winding, filter, paths |
    | buttons | new, open, save, solved or recorded, first failed step |
    | buttons on the selection's loop | reverse, clear weights, delete hole |
    | report's lines | a press selects that diagnostic's element, or the refusal's place |

23. **No key acts on the canvas while a text field has the focus**, so typing a number cannot edit a shape.
24. **The camera is framed when an input is opened, or at the first frame that knows the canvas's size where none is
    known yet, and at no edit or resize**, so the start is framed and the view never moves under a drag. The starting
    input, at launch and by `new`, opens at unit size where it fits and fitted otherwise, and an opened case always
    fitted (SSC.D203, canvas 1 and 2). Worked, for the starting L (SSC.D201), c (400, 400) in both:

    | Canvas | s | (0, 0) drawn at | three points of drag | a pick's eight points | a new hole's half side |
    |---|---|---|---|---|---|
    | 880 by 880, where it fits | 1 | (40, 840) | 3 units | 8 units | 44 |
    | 800 by 600, where it does not | 0.6 | (160, 540) | 5 units | 13.3 units | 50 |

25. **A canvas point is a pixel divided by the window's display scale**, and style and font scale with it, so unit size
    is one unit to one such point, and the radii, widths, dashes and label size of canvas 8 and 15 hold on a high-DPI
    screen *(unmeasured: the spike's scale was 1)*.
26. **The font is the embedded ProggyForever, added by `AddFontDefaultVector`**, as `AddFontDefault` may choose the
    bitmap font that §1 compiles out *(source)*.
27. **The window writes nothing but a save that was asked for**: Dear ImGui's ini and log file names are null.
28. **The renderer is SDL's preferred one, and the software one where that cannot open**, with vertical sync. The
    window is created hidden and shown after its first frame. Software draws thick lines aliased *(spike)*.
29. **The viewer never changes the floating-point environment of either thread**, and as each solve is checked on the
    worker, a renderer that changed the window's thread afterwards neither refuses nor alters a solve.
30. **SDL's and Dear ImGui's handles are owned by §1's smart pointers**, and a raw pointer is only an argument their
    APIs require, each with its waiver (CPS.R73 raw-pointer-policy).
31. **From node 7 each frame calls `update_solve` once, after its edits and before it is presented**, and the loop goes
    on drawing without waiting for an event, so an outcome is shown with no input from the person.
32. **The worker starts before SDL is initialised**, so it can inherit no environment that SDL or a renderer set.
33. **The window closes before the worker is joined**, as the host is destroyed ahead of the state, so a solve in
    progress holds up the process's exit and never the window's.

### The window's size and its visible controls (SSC.D202, SSC.D203)

34. **The window opens large enough for a canvas of 840 points square, within the display's usable area**, so the L
    opens at unit size where the display allows: each side column is 300 points and narrows to 200 before the canvas
    gives up any of its 840 *(interpretation, unmeasured)*. A 1080p display at 125% has 864 points of height before
    the taskbar and the frame, so there the L opens fitted.
35. **The step bar is always visible beneath the canvas**: a slider with one position for each snapshot and then the
    result, the position as `step n / N` or `result`, N being the last snapshot's index, and first, back, forward and
    last buttons. It moves through the outcome whose steps are drawn, an earlier one included. First and back are
    disabled at snapshot 0, forward and last at the result, and all of it without a snapshot. Worked: of fifteen
    snapshots the slider has sixteen positions, and back from `result` shows `step 14 / 14`.
36. **Add hole, delete vertex, undo and redo are buttons too, each disabled where it would change nothing**; add hole
    arms a placement, and the next primary click on the canvas places the hole there, as H does (SSC.D206).
37. **A hole is added only where all of it lands inside the shape**: its square lies inside the outline and clear of
    every other hole, touching no edge, and `make_hole_edit` decides it. Elsewhere H and a placing click add nothing, and
    an armed placement stays armed
    for the next click until Escape or the button disarms it (SSC.D206). Worked: on the starting L at unit size, half
    side 44, a click at (200, 200) adds a hole and one at the reflex corner (400, 400) adds none.

### Paths

38. **The fields give UTF-8, and a path that is not ASCII reaches the filesystem as that path on every platform**
    (SSC.D452). On Windows `demo/viewer/utf8_paths.manifest` sets the process code page to UTF-8 in every program that
    links the window, which needs Windows 10 1903 or later, a floor for the demo only (SSC.D459).

## 3. Deferred (explicitly out of scope)

- A Linux (since built by the Linux workspace) or macOS viewer: the exit names Windows, and SDL needs system development
  packages on Linux (SSC.F25).
- A sanitised or clang build of the window: the interaction is sanitised on both platforms, and the window's sanitised
  build needs the static runtime *(spike)*.
- Distributing a binary, icons, an installer: node 17 releases the library.
- Docking, several windows, settings kept between runs: none is the exit's.

## 4. Retirement

- `feature/viewer-spike` and its worktree, at the lead's word once this node closes. Its report outlives them as
  SSC.F56.

## 5. What was read

- **Releases:** GitHub's release and tag APIs for both projects gave §1's versions, dates (SDL 2026-12-01, Dear ImGui
  2026-11-26), prerelease flags and commits, and SDL's asset size and digest.
- **Archives:** both were downloaded again from §1's URLs, and their SHA-256 equalled §1's.
- **Licences:** both projects' licence files at their tags, and in the archives the notices and stated versions behind
  §1's table. libm was read by one file, and SDL's sources were searched by text for other holders, which can miss a
  notice with neither a copyright line nor "public domain".
- **Not done:** no configure, build or run, the trim's compiled file list, the reuse of a held archive, the developer
  prompt, pushed SDL events, high DPI, the solve's cost and every declaration's pun check.

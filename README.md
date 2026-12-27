# skeleton-solver-cpp

A host-independent C++20 straight-skeleton solver, intended for embedding in Unreal Engine or any other C++ application.
It will come in two layers:

1. `solver/`: the library, depending only on the C++ standard library. Copy this directory alone to vendor it.
2. `demo/`: a minimal renderer for trying the library without a host. It depends on the solver, never the reverse.

Godot and Bevy packages are planned under `bindings/`, depending on the solver alone. Wrappers for other hosts, Unreal
Engine included, live downstream around a vendored copy of `solver/`.

**Status: pre-release, 0.1.0-dev.** Single-loop solves match the TypeScript and share its known defects: a complete
result can be wrong. Holes are not yet solved. Start from the [notes index](./Notes/_index.md).

The design follows the TypeScript straight-skeleton solver in `@proc-geo/core` (MIT), which is upstream of this project
until this library reaches parity with it. From then on this repository is where the solver's design advances.

## Running the viewer

The interactive demo is a window over the solver. It needs Visual Studio 2022 with its CMake tools, a network once (it
fetches the two libraries the window uses, which are never committed), and these three commands in Visual Studio's x64
developer prompt:

```text
cmake --preset windows_viewer
cmake --build build/windows_viewer --target skeleton_viewer
build\windows_viewer\demo\viewer\skeleton_viewer.exe
```

`python Scripts/dev.py viewer run [case id]` does the same from an ordinary shell.

On Linux, the tooling builds its own toolchain once, without root, from the package mirrors, and the window then runs
over X11:

```text
python Scripts/dev.py provision
python Scripts/dev.py viewer run [case id]
```

`python Scripts/dev.py viewer check` builds the window and runs its frame check.

## Reference

The straight skeleton was introduced in:

> Oswin Aichholzer, Franz Aurenhammer, David Alberts and Bernd Gärtner. "A Novel Type of Skeleton for Polygons."
> *Journal of Universal Computer Science* 1(12), 1995, pp. 752–761.

## Licence

[MIT](./LICENSE)

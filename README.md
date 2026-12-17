# skeleton-solver-cpp

A host-independent C++20 straight-skeleton solver, intended for embedding in Unreal Engine or any other C++ application.
It will come in two layers:

1. `solver/`: the library, depending only on the C++ standard library. Copy this directory alone to vendor it.
2. `demo/`: a minimal renderer for trying the library without a host. It depends on the solver, never the reverse.

A Godot package is planned under `bindings/`, depending on the solver alone. Wrappers for other hosts, Unreal Engine
included, live downstream around a vendored copy of `solver/`.

**Status: planning. There is no library code or build yet.** Start from the [notes index](./Notes/_index.md).

The design follows the TypeScript straight-skeleton solver in `@proc-geo/core` (MIT), which is upstream of this project
until this library reaches parity with it. From then on this repository is where the solver's design advances.

## Reference

The straight skeleton was introduced in:

> Oswin Aichholzer, Franz Aurenhammer, David Alberts and Bernd Gärtner. "A Novel Type of Skeleton for Polygons."
> *Journal of Universal Computer Science* 1(12), 1995, pp. 752–761.

## Licence

[MIT](./LICENSE)

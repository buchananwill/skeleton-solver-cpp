# Decomposition in TypeScript

The TypeScript applications of the `low-entropy-design` principles: the library methods that replace hand-rolled
loops, how a module imports, and where a module split may put its pieces. How a split is carried out is
`LE.R18 mechanical-decomposition` to `LE.R21 include-only-what-used`; an unused import is refused by a strict
`tsconfig.json` and needs no rule here.

- **[TS.R17 collection-methods-over-loops]** Replace a hand-rolled loop with the `Array`, `Map` or `Set` method that
  names it, the TypeScript forms of `LE.R15 use-library-algorithm`:
  - A loop that finds the first match becomes `find`, `findIndex` or `findLast`.
  - A loop that sets a flag on any or every match becomes `some` or `every`.
  - A copy-if or find-and-remove loop becomes `filter`.
  - A loop that pushes a transform of each element becomes `map`, or `flatMap` when it pushes several.
  - A membership scan becomes `includes`, or `Set.has` when it repeats.
  - A de-duplicating loop becomes `new Set(...)`.
  - A loop that groups by key into an object becomes a `Map` built in one pass, or `Object.groupBy` and `Map.groupBy`
    where the project's `lib` has them.
- **[TS.R18 no-barrel-modules]** Import each symbol from the module that defines it, and write no barrel module that
  re-exports a directory.
- **[TS.R19 split-respects-module-graph]** Split a module along its reasons for change, and place each piece where
  every module-graph boundary the project declares still lets its importers reach it.

### [TS.R17 collection-methods-over-loops]

The method names the intent; the loop makes the reader reverse-engineer it, and restates an algorithm the runtime
already implements and tests. A loop stays where it does several of these at once in one pass over a large collection,
or where it must stop early in a way no method expresses.

### [TS.R18 no-barrel-modules]

A barrel makes every importer of one symbol depend on every module the barrel re-exports. It widens the module graph a
boundary checker sees, so a quarantine rule fires on an import that never needed the forbidden module, and it hides
which module a symbol lives in. Importing from the defining module keeps each edge in the graph a real dependency.

### [TS.R19 split-respects-module-graph]

A project that declares its module-graph boundaries (in BuffDeck, the `forbidden` rules of `.dependency-cruiser.cjs`)
has already decided which parts may load which. A split weighs its organisational gain against those boundaries: moving
a shared helper into a directory one of its importers may not reach forces that importer to break the boundary or to
copy the helper. Put the piece on the side every importer can reach, or in a shared module the boundaries already
name. In BuffDeck, type-only imports cross every boundary, because the graph is built after compilation, so a split
that moves only types is never constrained by it.

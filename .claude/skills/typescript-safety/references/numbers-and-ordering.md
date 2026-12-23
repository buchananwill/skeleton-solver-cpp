# Numbers, ordering, text, dates and determinism

The `typescript-safety` rules for values whose arithmetic, comparison or order JavaScript defines differently from
what a reader expects. Where one rule is implemented twice, in TypeScript and in SQL or on a server, the two must agree
on a traced real input: that is `SF.R20 implementations-agree`.

## Sorting and comparison

- **[TSAFE.R25 sort-with-comparator]** Never call `sort()` without a comparator on numbers or mixed values.
- **[TSAFE.R26 valid-comparator]** Write a comparator that returns a number, is antisymmetric, and returns `0` exactly
  for values the ordering treats as equal.
- **[TSAFE.R27 unique-final-sort-key]** End every ordering whose result must be stable in a key that is unique across
  the sorted values.

## Numbers

- **[TSAFE.R28 no-float-equality]** Never compare computed floating-point values with `===` or `!==`; compare within a
  tolerance, or in integer units.
- **[TSAFE.R29 no-tofixed-rounding]** Never round with `toFixed` in logic; round with `Math.round` on scaled integers,
  and keep `toFixed` for display.
- **[TSAFE.R30 safe-integer-range]** Never carry an integer that can exceed `Number.MAX_SAFE_INTEGER` (an id, a Postgres
  `bigint` or `numeric`) as a JavaScript `number`; carry it as a string or a `bigint`.
- **[TSAFE.R31 nullish-default]** Default with `??`, never `||`, where `0`, `''` or `false` is a legitimate value.
- **[TSAFE.R32 checked-number-parse]** Parse a number from text with an explicit radix, and reject an empty string and
  `NaN` before using the result.

## Text

- **[TSAFE.R33 explicit-text-collation]** Order or compare user-facing text by one named method (`localeCompare` with an
  explicit locale and options, or code-unit comparison) used everywhere that ordering is computed.

## Dates

- **[TSAFE.R34 local-date-from-parts]** Never parse a date-only string with `new Date('YYYY-MM-DD')` for a local date;
  build it from its parts.
- **[TSAFE.R35 zero-based-months]** Pass a zero-based month index to `Date` constructors and setters.
- **[TSAFE.R36 calendar-date-arithmetic]** Add days and months through the calendar fields, never by adding multiples of
  24 hours in milliseconds.

## Determinism

These hold where a computation must be reproducible: a simulation, a game engine, a seeded generator, a content hash, a
stable id.

- **[TSAFE.R37 injected-clock-and-seed]** Reach no `Math.random()`, `Date.now()` or `performance.now()` from logic that
  must be reproducible; take the seed or the clock as input.
- **[TSAFE.R38 explicit-iteration-order]** Never let reproducible output depend on object key order or on `Map` and `Set`
  insertion order; sort explicitly.
- **[TSAFE.R39 no-hidden-shared-state]** Keep reproducible logic free of module-level mutable state and of memo caches
  keyed more coarsely than their inputs.

### [TSAFE.R25 sort-with-comparator]

The default `sort()` converts every element to a string and compares code units, so `[10, 9, 1].sort()` is
`[1, 10, 9]`. It also sorts in place (`TSAFE.R20 no-shared-mutation`).

```typescript
const ascending = [...scores].sort((a, b) => a - b)
```

### [TSAFE.R26 valid-comparator]

A comparator that returns a boolean, is not antisymmetric, or disagrees with equality breaks the sort's contract, and
the order it produces is implementation-defined.

### [TSAFE.R27 unique-final-sort-key]

`sort` is stable, so ties keep their input order, and the input order is whatever the data arrived in. A final unique
key makes the order a function of the values alone.

### [TSAFE.R28 no-float-equality]

`0.1 + 0.2 === 0.3` is false. Rounding accumulates in sums, so a threshold compared against a computed total flips on
inputs that differ only in the order they were added.

### [TSAFE.R29 no-tofixed-rounding]

`toFixed` returns a string and rounds the binary value, not the decimal one: `(1.005).toFixed(2)` is `'1.00'`.

### [TSAFE.R30 safe-integer-range]

Past 2^53 a `number` cannot represent every integer, so two distinct ids parse to one value. A Postgres `bigint` or
`numeric` reaches the client as a JSON number or a string depending on the path; parse it as the string the precision
needs.

### [TSAFE.R31 nullish-default]

`count || 10` replaces a real `0` with `10`. `??` replaces only `null` and `undefined`.

### [TSAFE.R32 checked-number-parse]

`Number('')` is `0`, `parseInt('08')` depends on the radix, `parseInt('1.5')` is `1`, and `NaN` propagates silently
through arithmetic and fails every comparison, so an unparsed field reads as a valid zero or never matches anything.

### [TSAFE.R33 explicit-text-collation]

`localeCompare`, code-unit comparison and `toLowerCase()` disagree on accents, case and some scripts, and
`localeCompare` with no locale follows the runtime's default. One list ordered two ways shows the user two orders.

### [TSAFE.R34 local-date-from-parts]

`new Date('2026-03-01')` is UTC midnight, which displays as the previous day everywhere west of UTC.
`new Date(2026, 2, 1)` is local midnight.

### [TSAFE.R36 calendar-date-arithmetic]

A day across a daylight-saving change is 23 or 25 hours, so `date.getTime() + 86_400_000` lands an hour off and, near
midnight, on the wrong day. `setDate(date.getDate() + 1)` follows the calendar.

### [TSAFE.R38 explicit-iteration-order]

Object keys iterate with integer-like keys first, in ascending order, whatever order they were inserted in. A `Map` or
`Set` iterates in insertion order, so its order depends on how it was built.

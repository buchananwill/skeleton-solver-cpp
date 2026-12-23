---
name: typescript-safety
description: >
  TypeScript runtime-safety and correctness rules: the rules whose violation type-checks and then returns a wrong
  answer, loses data or an error, races or leaks. Covers data at trust boundaries, thrown and caught errors, promises
  and async ordering, effects, caches and derived state, mutation and aliasing, production test seams, numbers,
  ordering, dates, determinism and client-side web safety. Loaded by name alongside typescript-style by implementers,
  planners and reviewers of TypeScript; every rule carries a citable serial (TSAFE.R<n>).
---

# TypeScript Safety

A rule lives here when breaking it type-checks and then returns a wrong answer, loses data or an error, races or leaks.
A rule that picks one form among forms that all work lives in `typescript-style`. Each rule is cited as
`TSAFE.R<n> <label>`; `python Scripts/journal.py show TSAFE.R<n> --why` prints a rule with its reasons. A project skill
that contradicts a rule here wins in that project.

| When your change… | Read |
|---|---|
| writes `async`, `await`, a promise, a `catch`, an effect, a mutation or a cached query | [references/async.md](references/async.md) |
| sorts, compares, parses or rounds numbers or text, handles dates, or must be reproducible | [references/numbers-and-ordering.md](references/numbers-and-ordering.md) |
| renders HTML or a URL from data, puts an env var in the bundle, or handles tokens or sessions | [references/web-safety.md](references/web-safety.md) |

## Trust boundaries

- **[TSAFE.R1 validate-external-data]** Parse data that enters from outside the process (a network response, an RPC
  result, `JSON.parse`, storage, URL search params, a file, `postMessage`) with the project's schema library before
  anything trusts it; never cast it (`as T`, `as unknown as T`, `!`, a generic `fetchJson<T>()`).
- **[TSAFE.R2 schema-matches-producer]** Write a runtime schema against the shape its producer sends: field names,
  nullability, a `numeric` or `bigint` that arrives as a string, and every enum member; never against the TypeScript
  type written beside it.
- **[TSAFE.R3 deliberate-parse-strictness]** Parse with the strictness the round trip needs: never parse strictly a
  payload the server may extend, and never write back an object from which a stripping parse dropped fields.
- **[TSAFE.R4 guard-json-parse]** Catch the failure of a `JSON.parse` whose input may be malformed and raise it as a
  named error.

## Errors

- **[TSAFE.R5 only-throw-error]** Throw only `Error` objects, never a string, a plain object or another value.
- **[TSAFE.R6 narrow-caught-errors]** Narrow a caught value (`instanceof Error`, or the library's error type) before
  reading `message`, `code` or any other field of it.
- **[TSAFE.R7 no-swallowed-catch]** Never catch an error and discard it; rethrow it, or handle it in a way the user or
  the caller can observe.
- **[TSAFE.R8 no-error-as-default]** Never turn a failure into a default value the caller cannot tell from real data.
- **[TSAFE.R9 failure-reaches-the-ui]** Leave no UI in a pending or success state after its operation fails.

## Promises and async ordering

- **[TSAFE.R10 no-floating-promises]** `await`, `.catch()` or explicitly `void` every promise.
- **[TSAFE.R11 no-misused-promises]** Never pass a promise-returning function where a void return is expected (an
  `async` callback to `forEach`, an event-handler prop) or use a promise as a condition.
- **[TSAFE.R12 latest-response-wins]** Never let an older response to changing input (typeahead, rapid toggles,
  pagination) overwrite a newer one; cancel it with an `AbortController`, compare a request token, or use a library
  that keys requests by input.
- **[TSAFE.R13 reread-after-await]** Never write a value derived from state read before an `await` when another path can
  change that state before the write.
- **[TSAFE.R14 effects-clean-up]** Tear down every subscription, timer, listener and in-flight request an effect starts,
  in the effect's cleanup.
- **[TSAFE.R15 resolve-after-cache-settles]** Resolve a mutation only once the cache holds its write, so no consumer
  reads the write's predecessor as current.
- **[TSAFE.R16 functional-state-updates]** Compute a state update from the previous state through the updater form
  (`setCount(prev => prev + 1)`) whenever it can run after another update.

## Caches and derived state

- **[TSAFE.R17 invalidate-dependent-reads]** Invalidate or refetch, on every write, each cached read whose server-side
  source the write changes.
- **[TSAFE.R18 distinct-query-keys]** Give two reads that can return different data different cache keys.
- **[TSAFE.R19 no-stored-derived-state]** Compute data derived from server state where it is read; never keep a copy in
  local state that the source can change without re-syncing it.

## Mutation and aliasing

- **[TSAFE.R20 no-shared-mutation]** Never mutate an object or array that a caller, a prop, state, cached query data or
  a frozen config still holds; build a new one.
  - Exception: a value the function created and has not yet shared.
- **[TSAFE.R21 shallow-copy-is-shallow]** Never mutate a nested value reached through a shallow copy (`{ ...x }`,
  `[...xs]`); copy each level you change.
- **[TSAFE.R22 no-readonly-bypass]** Never write through a `readonly` type by a cast or an alias typed as mutable.

## Production test seams

A production module is one that is not a `*.test.ts`, `*.spec.ts`, test-data or fixture file.

- **[TSAFE.R23 no-test-env-branch]** Never branch on the test environment in a production module
  (`process.env.NODE_ENV === 'test'`, `import.meta.env.MODE === 'test'`, `globalThis.__TEST__`, or
  `import.meta.vitest` outside in-source test blocks the project has adopted).
  - Exception: a branch that already exists on a line the change does not edit is grandfathered, and is never raised
    against unchanged code.
  - A branch on a line the change edits counts as added by that change.
- **[TSAFE.R24 no-test-only-symbol]** Add no test-only symbol to a production module: no name containing `ForTesting`,
  `_forTest`, `testOnly`, `testHook` or an equivalent, and no function whose documented purpose is to be called from
  tests.
  - Exception: a symbol that already exists on a line the change does not edit is grandfathered, and is never raised
    against unchanged code.
  - A symbol on a line the change edits counts as added by that change.
  - Exporting a pure function so a test can call it is not a test-only symbol.

## Reasons

### [TSAFE.R1 validate-external-data]

A type on external data is a claim the runtime never checked. A cast makes the claim and moves on, so a renamed field
or an unexpected `null` reaches a consumer that trusts it, and the failure surfaces far from the boundary. A parse
checks the claim where the data enters and fails there, with a message that names the field. A `fetchJson<T>()` is a
cast with a type parameter.

### [TSAFE.R2 schema-matches-producer]

A schema written beside a TypeScript type agrees with that type and nothing else. The producer is the authority: a
field renamed on one side, a nullable column parsed as required, or an enum member the client does not know all pass
review against the type and fail against the server.

### [TSAFE.R3 deliberate-parse-strictness]

A strict object parse refuses an added key, so the live client breaks the day the server adds one. A stripping parse
drops the keys it does not know, so an object read, edited and written back loses them. Know which parse the project
uses, and choose deliberately where a payload makes a round trip.

### [TSAFE.R20 no-shared-mutation]

The caller still holds the reference, so a mutation changes its data behind its back. In React a mutated prop or state
value is the same reference, so nothing re-renders; mutated cached query data corrupts every other reader of that key.
`sort()`, `reverse()` and `splice()` mutate in place: sort a copy. Build the updated value instead:

```typescript
const updated = { ...user, name: 'New Name' }
const appended = [...items, newItem]
```

### [TSAFE.R23 no-test-env-branch]

A production module must read as a description of what the system does, not how it is tested. A branch on the test
environment runs one program under test and another in production, so the tests prove the wrong one. The grandfathering
clause exists because code may predate the rule: an existing branch is retired by its own change, not by a finding
against code nobody touched.

### [TSAFE.R24 no-test-only-symbol]

A test-only symbol is reachable from production and documents nothing production needs. Exporting a pure function so a
test can call it is not a seam: the function is part of the module's design, and the export only widens who may call
it.

# Async, errors and caches: the reasons behind the TSAFE rules

Detail blocks for the `typescript-safety` core rules on errors, promises, effects and caches. Each heading is a rule's
id and label; `journal.py show <id> --why` prints it after the rule.

### [TSAFE.R4 guard-json-parse]

`JSON.parse` throws a `SyntaxError` on malformed input, and an unguarded one turns a bad payload into an exception
whose message names neither the source nor the field. Its result is `any`, so it is also a trust boundary
(`TSAFE.R1 validate-external-data`).

```typescript
let data: unknown
try {
  data = JSON.parse(rawString)
} catch {
  throw new Error('Saved layout is not valid JSON')
}
```

### [TSAFE.R5 only-throw-error]

Only an `Error` carries a stack. A thrown string or object reaches a `catch` that reads `.message` and finds nothing,
and an error reporter that records nothing useful.

### [TSAFE.R6 narrow-caught-errors]

A caught value is `unknown`: a library may throw its own error class, a plain object, or a string. Reading `e.code` from
an error the library wraps differently returns `undefined`, and the branch that depended on it never runs.

### [TSAFE.R7 no-swallowed-catch]

An empty `catch`, or one that only logs, makes the failure invisible to every caller: the operation reads as done.

```typescript
// Wrong
try { riskyOperation() } catch (e) { }

// Right
try {
  riskyOperation()
} catch (error) {
  logger.error('Operation failed:', error)
  throw error
}
```

### [TSAFE.R8 no-error-as-default]

A `catch` that returns `[]`, `0` or `null` hands the caller a value it cannot tell from a real empty result, so a
network failure renders as "no data" and a save that depends on it proceeds.

### [TSAFE.R9 failure-reaches-the-ui]

An `onError` that logs and leaves a spinner spinning, or a button that shows success because the request was sent, tells
the user the operation is still running or has worked. The user acts on that.

### [TSAFE.R10 no-floating-promises]

A promise nobody awaits or catches rejects into the void: the error is lost, and the work it stood for is not ordered
against anything after it. `void` marks a fire-and-forget as deliberate.

```typescript
await saveAnalytics(data)
saveAnalytics(data).catch(err => logger.error(err))
void saveAnalytics(data)
```

### [TSAFE.R11 no-misused-promises]

`forEach` discards its callback's return value, so an `async` callback's promise floats: its errors are lost and the
loop finishes before the work does. An event-handler prop typed to return `void` does the same. A promise used as a
condition is always truthy.

```typescript
// Wrong
items.forEach(async (item) => { await processItem(item) })

// Right
for (const item of items) { await processItem(item) }
await Promise.all(items.map(item => processItem(item)))
```

### [TSAFE.R12 latest-response-wins]

Responses do not arrive in request order. When the input changes faster than the server answers, the slower, older
response lands last and overwrites the newer one, and the screen shows results for a query the user has already
changed.

### [TSAFE.R13 reread-after-await]

Everything another path can change may change during an `await`. State read before it and written after it overwrites
the other path's change, under the same conditions as a lost update in a database.

### [TSAFE.R14 effects-clean-up]

An effect without cleanup keeps its subscription, timer or request alive after unmount: it fires into a component that
is gone, and under Strict Mode's double invocation it runs twice.

### [TSAFE.R15 resolve-after-cache-settles]

A mutation that resolves before its own refetch lands lets a consumer read the predecessor of its own write, so it
treats the save as stale or the form as still dirty.

### [TSAFE.R16 functional-state-updates]

`setCount(count + 1)` uses the `count` the closure captured. When two updates run before a render, or one runs after an
`await`, both start from the same stale value and one is lost. The updater form receives the current value.

### [TSAFE.R17 invalidate-dependent-reads]

Trace every query whose server-side source the write touches, and check that its key matches a prefix the write
invalidates. A read the write does not invalidate serves the old data until it is refetched for another reason.

### [TSAFE.R18 distinct-query-keys]

Two reads sharing one key share one cache entry, so whichever resolves last serves both. A parameter that changes the
response, a tenant or project scope included, belongs in the key.

### [TSAFE.R19 no-stored-derived-state]

A copy of server data in local state is a second source of truth that nothing re-syncs. When the server data changes,
the copy does not, and the two disagree on screen.

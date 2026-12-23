---
name: typescript-style
description: >
  TypeScript conventions that choose one form among forms that all work: naming, named and derived types, exports,
  generics, the `any` and non-null escapes, module-boundary types, awaiting independent work, and the TypeScript
  applications of low-entropy-design (collection methods, imports and barrels, module splits). Use whenever you write,
  edit, plan or review any .ts or .tsx change, in any TypeScript project. Every rule carries a citable serial
  (TS.R<n>).
---

# TypeScript Style

**Load the `typescript-safety` and `low-entropy-design` skills as well.** `typescript-safety` holds the rules whose
violation type-checks and then returns a wrong answer, loses data or an error, races or leaks; `low-entropy-design`
holds the design principles this skill applies to TypeScript; this skill holds the conventions that pick one form among
forms that all work. Each rule is cited as `TS.R<n> <label>`, and `python Scripts/journal.py show TS.R<n> --why` prints
a rule with its reasons. A project skill that contradicts a rule here wins in that project.

A label that names an ESLint rule (`no-explicit-any`) is that rule's name without its plugin prefix, so a lint
diagnostic and a citation name the rule the same way; whether a project enforces it is a fact of that project's lint
config, which cites the statement beside the rule. What a strict `tsconfig.json` refuses (implicit `any`, unused
locals, imports and parameters, switch fallthrough) carries no rule here: code that type-checks cannot violate it.

| When your change… | Read |
|---|---|
| names a subset, variant or transformation of an existing type | [references/type-remapping.md](references/type-remapping.md) |
| splits, merges or moves code between modules, adds an import, or loops over a collection | [references/decomposition.md](references/decomposition.md) |

## Naming

- **[TS.R1 pascal-case-types]** Name types and interfaces in PascalCase, for the domain concept they hold rather than
  their shape.
- **[TS.R2 props-type-name]** Name a component's props type `<ComponentName>Props`.
- **[TS.R3 input-result-names]** Name an operation's argument and result types `<Operation>Input` and
  `<Operation>Result`.
- **[TS.R4 concept-named-unions]** Name an enum or union for its concept (`UserRole`, `TaskStatus`), never with a kind
  suffix (`RoleEnum`, `StatusType`).
- **[TS.R5 informative-generic-names]** Name a type parameter for its role (`TEntity`, `TPayload`, `TKey`).
  - Exception: `T` for a genuinely universal container.

## Declaring types

- **[TS.R6 no-inline-object-types]** Name every object type in a function signature, component prop, return type or
  variable declaration; never write an anonymous object shape there.
- **[TS.R7 types-at-module-scope]** Declare types at module scope, never inside a function body or a conditional, and
  never as a local alias that shadows a broader type.
- **[TS.R8 export-named-types]** Export every named type.
  - Exception: a type genuinely private to one function.
- **[TS.R9 shared-types-colocated]** Put a type that more than one file uses in a `types.ts` at the module or feature
  directory that uses it, never in a global `types/` catch-all, and move a single-file type there as soon as a second
  file needs it.
- **[TS.R10 derive-not-copy]** Derive a subset, variant or transformation of an existing type with `Pick`, `Omit`,
  `Partial`, a mapped type or another remapping; never copy its fields by hand.
- **[TS.R11 generic-over-variants]** Write one generic type for types that share a shape and differ by a parameter.
- **[TS.R12 no-permissive-record]** Never type a knowable shape as `Record<string, unknown>` or another open record;
  write the concrete type or a typed generic.

## Escapes from the type system

- **[TS.R13 no-explicit-any]** Never write `any`; take `unknown` and narrow it.
- **[TS.R14 no-non-null-assertion]** Never write the non-null assertion `!`; narrow with a check that throws or returns.
- **[TS.R15 explicit-module-boundary-types]** Declare the parameter and return types of every exported function.
  - A local or module-private function infers its return type.

## Async form

- **[TS.R16 parallel-independent-awaits]** Await independent work together with `Promise.all`, never one after
  another.

## Reasons

### [TS.R13 no-explicit-any]

`any` switches type checking off for every value it touches, and it spreads: whatever is read from an `any` is `any`.
`unknown` admits the same values and forces a narrowing before use.

```typescript
// Wrong
function process(data: any): any { }

// Right
function process(data: unknown): ProcessResult {
  if (!isProcessInput(data)) throw new Error('Invalid input')
  return transform(data)
}
```

### [TS.R14 no-non-null-assertion]

The rule bans every `!`, guarded or not. A linter cannot see the guard that makes an assertion true, so a rule that
allowed guarded assertions could not be checked; and once a guard exists, the narrowing check is both the proof and the
house form, so the `!` adds nothing.

```typescript
// Wrong
const name = user!.name

// Right
if (!user) throw new Error('User not found')
const name = user.name
```

### [TS.R15 explicit-module-boundary-types]

An exported function's types are its contract with every importer. Inferred, they change whenever the body does, and
the change surfaces as an error two modules away. Inside a module, inference is the shorter form and nothing outside
depends on it.

```typescript
export function calculateScore(items: Item[]): number { }
export async function fetchUser(id: string): Promise<User | null> { }

const double = (n: number) => n * 2
```

### [TS.R16 parallel-independent-awaits]

Sequential awaits of independent work add their latencies; `Promise.all` overlaps them. Work whose input is another's
output is not independent and stays sequential.

```typescript
// Wrong
const users = await fetchUsers()
const projects = await fetchProjects()

// Right
const [users, projects] = await Promise.all([fetchUsers(), fetchProjects()])
```

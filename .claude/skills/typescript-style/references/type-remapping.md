# Type remapping: the toolbox, and the reasons behind the type rules

The type-level meta-functions that derive one type from another, as reference material, followed by the detail blocks
of the `typescript-style` rules on declaring types. Each heading in brackets is a rule's id and label;
`journal.py show <id> --why` prints it after the rule. When a type should have been derived, name the construct that
derives it.

## The toolbox

### Reshaping: `Pick` and `Omit`

```typescript
// Narrow a large type to what a component needs
type UserSummary = Pick<User, 'id' | 'name' | 'avatarUrl'>

// Remove internal fields before exposing a type to an API
type PublicProject = Omit<Project, 'internalNotes' | 'deletedAt'>
```

### Optionality and mutability: `Partial`, `Required`, `Readonly`

```typescript
type UserPatch = Partial<Pick<User, 'name' | 'email' | 'bio'>>   // a patch payload
type ValidatedConfig = Required<RawConfig>                       // complete after validation
type FrozenState = Readonly<AppState>                            // safe to share
```

### Uniform shape over a key union: `Record`

```typescript
type FeatureFlags = Record<'darkMode' | 'betaEditor' | 'newNav', boolean>
type ScoresByPlayer = Record<PlayerId, number>
```

`Record<string, unknown>` is not in this category: it is the absence of a type (`TS.R12 no-permissive-record`).

### Mapped types and key remapping

```typescript
type Nullable<T> = { [K in keyof T]: T[K] | null }
type Getters<T> = { [K in keyof T]: () => T[K] }

// Remap keys with `as`
type Prefixed<T, P extends string> = {
  [K in keyof T as `${P}${Capitalize<string & K>}`]: T[K]
}

// Filter keys by value type
type StringFields<T> = {
  [K in keyof T as T[K] extends string ? K : never]: T[K]
}
```

### Conditional types

```typescript
type ElementOf<T> = T extends (infer E)[] ? E : never

// A conditional distributes over a union
type NonNullable<T> = T extends null | undefined ? never : T
```

### `never` as a constraint

```typescript
type WithoutAdmin = Exclude<Role, 'admin'>             // drop union members
type StringEvents = Extract<Event, { payload: string }> // keep matching members
type IdOf<T> = T extends { id: infer I } ? I : never   // reject a type with no id
type Forbid<T, Keys extends string> = T & { [K in Keys]?: never }  // forbid keys
```

### Template literal types

```typescript
type EventName = `on${Capitalize<'click' | 'hover' | 'focus'>}`  // 'onClick' | 'onHover' | 'onFocus'
type Endpoint = `/${string}/${string}`
```

### Composing them

```typescript
type FormState<T, EditableKeys extends keyof T> = {
  values: Partial<Pick<T, EditableKeys>>
  errors: Partial<Record<EditableKeys, string>>
  touched: Partial<Record<EditableKeys, boolean>>
}
```

## Reasons

### [TS.R6 no-inline-object-types]

An anonymous shape in a signature cannot be imported, so the next file that needs it writes it again, and the two
copies drift. A named type is one declaration every user shares.

```typescript
// Wrong
function createUser(data: { name: string; email: string; role: UserRole }): { id: string; createdAt: Date } { }
function UserCard({ name, email }: { name: string; email: string }) { }

// Right
export interface CreateUserInput { name: string; email: string; role: UserRole }
export interface CreateUserResult { id: string; createdAt: Date }
function createUser(data: CreateUserInput): CreateUserResult { }
```

### [TS.R8 export-named-types]

The cost of an unused export is zero. The cost of a missing export is a duplicated type: an unexported type is the usual
cause of a near-identical shape two directories away.

### [TS.R10 derive-not-copy]

A hand-copied field is a second statement of knowledge the source type already holds. When the source changes, the copy
does not, and nothing reports the drift. A derived type changes with its source.

```typescript
// Wrong
interface UserFormData { name: string; email: string; bio: string }

// Right
type UserFormData = Pick<User, 'name' | 'email' | 'bio'>
type PublicUser = Omit<User, 'passwordHash' | 'deletedAt'>
```

A duplication is shown by naming its source: the fields copied, and the type and line they were copied from.

### [TS.R11 generic-over-variants]

```typescript
// Wrong
interface UserListResponse { items: User[]; total: number; page: number }
interface ProjectListResponse { items: Project[]; total: number; page: number }

// Right
interface PaginatedResponse<TEntity> { items: TEntity[]; total: number; page: number }
```

### [TS.R12 no-permissive-record]

Typed generics and typed props are not boilerplate. `Record<string, unknown>` looks cheap and costs everything: no
consumer can tell what it holds, every read needs a cast or a guard, and in React no reader can tell what changed
between renders. A typed generic such as `IdInnerCellProps<ColorDto>` is free at runtime and proves at compile time
that the cell receives only what it declared, a firewall no dependency array can replicate, because the type system
fails before the code runs and a dependency array fails silently while it runs. The compile-time cost is the
investment; the runtime stability is the return.

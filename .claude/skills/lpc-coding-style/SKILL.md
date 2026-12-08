---
name: lpc-coding-style
description: LPC coding style and formatting conventions for this project. Consult when writing or modifying any LPC code — covers spacing, indentation, braces, naming, control flow, and idiomatic patterns.
---

# LPC Coding Style Guide

This document prepares an LLM for how code should be written in LPC for this project.

## Language and Spelling

Use **Canadian English** spelling throughout all code, comments, documentation, strings, and file names. Key examples:

- colour (not color)
- behaviour (not behavior)
- honour (not honor)
- favourite (not favorite)
- centre (not center)
- defence (not defense)
- analyse (not analyze)
- catalogue (not catalog)
- modelling (not modeling)
- travelling (not traveling)
- initialise/initialisation are acceptable but initialize/initialization is also fine (both are used in Canadian English)

This applies to identifiers (variable names, function names, file names), comments, strings, and documentation.

## Spacing

- Use 2 spaces for indentation.
- Use spaces around operators and after commas.
- No trailing spaces at the end of lines.
- Files must end with a single trailing newline.
- No more than 1 consecutive empty line.
- Use a single space after `//` for comments.
- NO space after `#` for preprocessor directives.
- Use a single space before and after `=` for assignments.
- Use a single space after `,` for function arguments and parameter lists.
- NO space before or after `;` for statement terminators.
- NO space after `(` and before `)` for function calls and definitions.
- NO space after `{` and before `}` for blocks.
- NO space after `[` and before `]` for array indexing.
- NO space after `.` for member access.
- NO space after `->` for pointer member access.
- Use a single space before and after `?` and before and after `:` for ternary operators.
- NO space after `!` for negation.
- Always a single space before an opening brace `{`.

### Keyword Spacing

Control-flow keywords that take a parenthesised condition attach directly to it — no space before `(`:

- `if(`, `for(`, `while(`, `switch(`, `foreach(`

Keywords that sit between blocks or before a brace get a space on both sides:

- `} else {`, `} else if(`, `do {`
- `} catch {`, `} catch(`

Keywords that precede an expression get a space after:

- `return expr;`, `case VALUE:`, `error("...");`

## Bracing Style

- Opening braces for control structures are placed on the same line as the statement.
- Closing braces get their own line unless followed by an `else` or similar continuations.
- **Single-statement bodies do NOT use braces.** Place the body on the next line, indented.
- **Consistency rule:** If ANY branch in an `if`/`else if`/`else` chain requires braces (because it has multiple statements), then ALL branches in that chain use braces. For `switch`, braces are per-case — only the specific `case` that needs multiple statements gets braces; other cases in the same switch remain braceless.
- Examples:

  ```lpc
  // Single-statement if — no braces
  if(condition)
    do_something();

  // Single-statement if/else — no braces
  if(condition)
    do_something();
  else
    do_other_thing();

  // Multi-statement branch — ALL branches get braces
  if(condition) {
    do_something();
    do_more();
  } else {
    do_other_thing();
  }

  // Single-statement while — no braces
  while(condition)
    do_something();

  // Single-statement for — no braces
  for(int i = 0; i < sz; i++)
    do_something(i);

  // Switch: single-statement cases — no braces
  switch(value) {
    case 1:
      do_something();
      break;
    case 2:
      do_other_thing();
      break;
    default:
      do_default();
      break;
  }

  // Switch: multi-statement case — that case gets braces
  switch(value) {
    case 1: {
      do_something();
      do_more();
      break;
    }
    case 2:
      do_other_thing();
      break;
  }
  ```

## Declarations

FluffOS LPC now supports C-style mixed declarations. Declare things close to where they are first used for clarity, unless grouping them helps readability.

### Variables

Prefer declaring locals near their first use inside the narrowest scope that makes sense. Group related locals together when it improves readability.

**Narrow means "as narrow as the variable's actual lifetime", not "as deep as it will go."** Declare a local in the innermost block that fully contains every use of it. If it is read after that block closes, it belongs at the outer scope:

```lpc
// WRONG — declared inside the if, but read after it closes.
void report(object target) {
  if(objectp(target)) {
    string name = target->query_cap_name();
  }

  write(name + " reporting.\n");
}

// RIGHT — the lifetime spans the whole function, so declare it there.
void report(object target) {
  string name = "someone";

  if(objectp(target))
    name = target->query_cap_name();

  write(name + " reporting.\n");
}
```

The driver compiles the first form. That is not a reason to write it: a variable does not exist outside the braces it was declared in, and code is written as though that were enforced.

Global variables may be declared anywhere before use; placing them together near the top of the file is still helpful for discoverability.

Always use an explicit visibility modifier (`private`, `protected`, or `public`) on file-global variables. Global variables should be `private` by default. Only widen to `protected` or `public` when external objects or inheritors genuinely need direct access (which is rare — prefer accessor functions).

File-global variables are preferred to be prefixed with `__` (double underscore). This is a soft preference, not a hard rule — existing files without the prefix are fine and need not be churned. When you do use it, it serves three purposes: collision reduction when multiple inherits define similarly named variables, shadow evasion so locals never accidentally mask a global, and clear taxonomy — a `__` prefix immediately signals "file-global" at every use site. Favour adding it on new globals; leave established bare names alone unless you're already reworking that file.

```lpc
private nosave mapping __cmd_handlers = ([]);
private string *__cmd_paths = ({});
private nosave string *__cmd_history = ({});
```

### Functions

Forward declarations go in one block at the top of the file, above every function body. The block lists every function the file introduces, so it works as the file's table of contents. It also makes each function available everywhere in the file: a bare reference (`fn`, `(: fn :)`, `(: fn, arg :)`) only compiles once the function is declared, and with the whole file declared up front there is never a mid-edit scramble to add the one that is missing.

Four kinds of function get no prototype:

- **Inherited functions**, including overrides of them (`setup()`, `base_setup()`, `mudlib_setup()`, `clean_up()` and the like). They are declared upstream.
- **Driver applies** (`create()`, `init()`, `heart_beat()`, `valid_*()`). The driver calls them by name.
- **Functions that arrive through an `#include`**. The included file declares them.
- **Externally called hooks**: functions something outside the file calls by name, such as a command's `main()` or a signal handler named in `slot()`. Nothing in the file refers to them, so nothing needs them declared. One that the file also calls or references itself does get a prototype.

Each prototype has the same signature, visibility and `varargs` as its definition, and sits on one line, as **Function Signatures** describes, so the block reads as a list:

```lpc
public varargs int parse_channel(string chan, string mesg, string name, int emote, int force);
public varargs string prepare_message(object player, string channel, string message, mapping options);
```

### Function Signatures

A function's signature, in its prototype and its definition alike, sits on one line. It is exempt from the line-width guide, and it is never broken into one parameter per line: kept whole, the signature reads as a single unit of name, parameters and opening brace, and split, it turns into a ragged column that is harder to read than the long line was.

```lpc
public varargs void finish_delay_cast(object tp, mixed fun, int serial, mixed args...) {
```

A signature that runs well past 100 columns is a prompt to look at the function, usually at how many parameters it takes, and not something to accommodate by wrapping.

### Visibility

Always use an explicit visibility modifier (`private`, `protected`, or `public`) on both forward declarations and function definitions. The modifiers mean:

- **`private`** — only callable within the defining object. Use by default for internal helpers, parsing routines, and implementation details.
- **`protected`** — callable by the defining object and any object that inherits it, but not by external callers. Use for functions that inheritors need to call or override.
- **`public`** — callable by any object. Use for the object's external API — functions meant to be called via `call_other` / `->`.

Default to `private`. Widen to `protected` or `public` only when there is a concrete need.

#### Choosing the modifier — by call mechanism

"Concrete need" is decided by *how* the function is reached, which is a
caller fact, not a style preference. Map it directly:

- Reached via `call_other` / `ob->fn()` / `master()->fn()` → must be
  **`public`**; only `public` survives a `call_other`. (Verify by
  grepping for `->fn` / `master()->fn`.)
- Called by an inheriting object as an inherited lfun (e.g. `master.lpc`
  inherits `valid.lpc` and calls `parse_group();` at boot) → **`protected`**;
  `private` is file-scope only and would hide it from the inheritor.
- Called only within the defining file → **`private`**.
- **Driver applies** (`valid_*`, `create`, `heart_beat`, `setup`, etc.) →
  the driver invokes these directly and ignores our visibility entirely,
  so make them **`private`** like any other internal function. Do *not*
  widen an apply just because "the driver calls it."

When unsure whether something has an external caller, grep for it
(`->name`, `"name"`, `master()->name`) rather than guessing — examining
adjacent files reveals convention, not the inheritance topology or call
sites that actually determine visibility.

## Naming Conventions

### snake_case (Primary Convention)

All identifiers use **snake_case** (lowercase words separated by underscores):

- **Function names:** `query_name()`, `set_value()`, `find_target()`, `calculate_damage()`
- **Variable names:** `max_health`, `current_enemy`, `regen_interval`, `attack_speed`
- **Function parameters:** `object target_object`, `string player_name`, `int damage_amount`

Accessor functions use the prefix `query` rather than `get`:
- `query_level()`, `query_name()`, `query_max_hp()`

Mutator functions use the prefix `set`:
- `set_level()`, `set_name()`, `set_max_hp()`

### Private Functions

Do **not** use an underscore `_` prefix to denote private functions — the `private` keyword is sufficient. Private helpers follow the same snake_case convention as all other functions.

### Local Variable Names

Do **not** name a local variable the same as any function in scope. This avoids shadowing and potential confusion. Choose a distinct name instead.

A local that shares a function's name also hides the function from every bare reference below it (see **Function References**): `filter(obs, living)` passes the local, not the function.

### Unused Parameters

When a function signature requires a parameter that the body does
not use (e.g., `caller` in `query_help`), prefix the name with `_`
to suppress the LSP "declared but never read" diagnostic:

```lpc
string query_help(object _caller) {
```

This convention applies only to **parameters** that must exist for
signature compatibility. Do not use `_` prefixed local variables
elsewhere.

### Renaming Functions

When renaming a function (e.g., converting from `snake_case` to `camelCase`, or any other rename), you **must** search the entire codebase for all call-sites and update them. This includes:

- Direct calls: `function_name()`
- Function references: `function_name` passed bare, and `(: function_name :)`
- `call_other` string references: `call_other(ob, "function_name")`
- Arrow calls: `ob->function_name()`
- String literals used as function names in mappings, callbacks, `call_out`, `evaluate`, signal slots, etc.

Use Grep to find all occurrences of the old name before making the change. A renamed function with stale call-sites will cause runtime errors.

### Exceptions

- **Constants** (`#define`) use `ALL_CAPS_WITH_UNDERSCORES`: `MAX_LEVEL`, `COLOUR_D`
- **Class names** use PascalCase (uppercase first letter): `ClassGMCP`, `ClassEvent`
- **GMCP handler functions** use PascalCase to match protocol convention: `Hello()`, `Supports()`, `Items()`

### Examples

```lpc
// Function names
mixed query_effective_boon(string cl, string type) { ... }
void process_expired_buffs() { ... }
object find_nearest_enemy(object tp) { ... }

// Variable names
int regen_interval;
string target_name;
mapping current_enemies = ([]);
float attack_speed = 2.0;

// File-global variables (soft __ preference)
private nosave mapping __current_enemies = ([]);

// Constants
#define MAX_CAPACITY 100
#define COMBAT_TICK_RATE 2
```

## Control Structures

- For switch statements, the `case` keyword is not indented, but case content is indented one level.
- Always include a `default` case in switch statements when appropriate.
- Switch bracing follows the rules in the **Bracing Style** section above — see there for examples.

## Blank Line Padding

Use blank lines to give code room to breathe. The rules below keep control blocks visually separate from the code around them.

### After control blocks

Always place a blank line **after** the closing of these control structures (unless the next line is itself a closing brace):

- `if` / `else if` / `else` chains
- `while` loops
- `for` / `foreach` loops
- `switch` statements
- `do` / `while` loops

### Before exits

Always place a blank line **before** an exit — `return`, `break` or `continue` — unless the exit is the only statement in its block.

```lpc
// The exit is the only statement in the block — no blank line.
if(!objectp(target))
  return 0;

foreach(object ob in obs) {
  if(!living(ob))
    continue;

  ob->heal(amount);
}

// The exit follows other statements — blank line first.
case ATTACK:
  apply_damage(target, dmg);
  notify(target);

  break;
default:
  break;
```

### General

- No more than 1 consecutive empty line anywhere in a file.
- Use blank lines between logical sections of code (variable groups, setup blocks, etc.).

### Examples

```lpc
void do_work(int value) {
  if(value < 0)
    value = 0;

  string result = process(value);

  if(result) {
    log(result);
    notify(result);
  }

  for(int i = 0; i < sizeof(items); i++)
    handle_item(items[i]);

  return result;
}

// return as only statement — no blank line needed
int query_value() {
  return value;
}
```

## Comments

- File headers use block comments to describe the file's purpose.
- Function documentation is placed directly above the function definition.
- Use line comments (`//`) for inline clarifications.
- Complex algorithms should be explained with comments.
- Comment style should follow LPCDoc conventions for public APIs.

## Error Handling

Prefer returning a value — a message, `undefined`, `0` — when the condition is
ordinary control flow. When you must raise, LPC has two mechanisms and they are
not interchangeable. Choose by whether the condition is a **bug** or an
**outcome**.

- **`error()` — a hard error.** Contract violations and impossible states: a
  bad argument, a missing object the caller promised. Prefer `assert_arg()` for
  argument validation; it is a hard error too. Document with `@errors`.
- **`throw(value)` — a soft error.** Conditions the caller is expected to
  handle: a lookup that misses, a timeout, a race you meant to lose. It carries
  an arbitrary value rather than a message, so **that value is part of your
  API** — prefer a `#define`d constant over a prose string a caller would have
  to match on. Document with `@throws`.

Two consequences decide most cases:

- **A hard error is loud even when caught.** The driver builds a full stack
  trace and hands it to the master's `error_handler()` with `caught = 1`, and
  Oxidus writes it to `/log/catch` *and* notifies every online developer. A
  caught `throw()` never reaches `error_handler()` at all. Raising a routine,
  handled outcome with `error()` therefore pages the whole team.
- **The `*` prefix belongs to the driver.** It prepends one to every `error()`
  — `simulate.cc`, "all system errors get a * at the start" — and it authors
  `*`-prefixed values on paths that are not errors at all, notably the promise
  rejection reasons in `include/driver/promise.h`. So a leading `*` means *the
  driver wrote this*, which is broader than *this was a fault*:
  `PROMISE_REASON_CANCELLED` carries one and never reaches `error_handler()`. Either way the prefix is
  the driver's to write. Never hand-write one onto a thrown value; it
  misrepresents a soft error as a system fault.

Use `catch` to handle either, or `acatch` in code that may suspend, and log with
enough information to debug from. See the `async-promises` skill for how this
plays out across a promise boundary, where the choice is made in the body and
the caller cannot change it.

## Type Handling

- Use explicit type checks where necessary (e.g., `objectp()`, `stringp()`, etc.).
- For array type checks, **prefer `pointerp()` over `arrayp()`** — both work and are aliases in FluffOS, but `pointerp` is the project convention.
- Prefer null-safe code using `nullp()` checks rather than relying on implicit conversions.
- When working with potentially missing or undefined values, check with `nullp()` before use.
- After testing for null, you can then use `intp()` to check if the value is an int, particularly when validating call_other function arguments.

### `0` is not "undefined"

LPC distinguishes between the integer `0` and a genuinely **undefined** value. They're both falsy, but only the latter satisfies `nullp()`:

| Value | `nullp()` returns |
|---|---|
| `0` (integer) | `0` |
| `""` (empty string) | `0` |
| `({})` (empty array) | `0` |
| `undefined` (the macro from `global.h`: `([])[0]`) | `1` |
| An unset/uninitialised local | `1` |

This matters in two places:

1. **When you write a function that has "no answer" to return**, prefer `return undefined;` over letting the function fall through to an implicit `0`. Callers can then test `nullp(result)` reliably to distinguish "no answer" from "the answer is zero". Implicit fall-through returns 0, which is *also* a valid integer, so callers can't tell them apart.

2. **When you write or document a function**, describe the return value as **"returns undefined"** when that's what it does — not "returns 0". They're not interchangeable. A caller doing `if(!result)` accepts both, but `if(nullp(result))` only accepts genuine undefined. Precision in the description sets the right caller expectations.

### Defaults for Undefined

`a ?? b` gives `a` when `a` is defined, and `b` when it is undefined. `b` is
only evaluated when it is needed. `a ??= b` assigns `b` only when `a` is
undefined.

```lpc
int timeout = config.timeout ?? 60;
string title = ob->query_title() ?? "the untitled";

totals.kills ??= 0;
```

| Older form | With `??` |
|---|---|
| `nullp(x) ? fallback : x` | `x ?? fallback` |
| `!nullp(m[key]) ? m[key] : fallback` | `m[key] ?? fallback` |
| `if(nullp(m.count)) m.count = 0;` | `m.count ??= 0;` |

Choose between `??` and `||` by which values count as "no answer":

| Value of `a` | `a \|\| 5` | `a ?? 5` |
|---|---|---|
| undefined | `5` | `5` |
| `0` | `5` | `0` |
| `""` | `""` | `""` |

A stored `0` is an answer, so a setting that may be set to `0` takes `??`.
Use `||` when every falsy value should fall through.

What counts as undefined, beyond a missing mapping key:

- A call to a function the object does not have (`ob->no_such_fn()`).
- A function that ends with `return undefined;`. One that falls off its end
  returns `0`, which `??` keeps.
- A local declared without a value, of any type. `int n;` is undefined until
  it is assigned, so `n ?? 5` is `5`.
- An optional chain that stopped early (`data?.pet?.name ?? "none"`); see
  **Mapping Access**.

`??` binds looser than arithmetic, comparison and `||`, and tighter than
`? :`. `a + b ?? c` is `(a + b) ?? c`. Parenthesise the `??` when it sits
inside a larger expression: `total + (bonus ?? 0)`.

### Numeric Literals

Group the digits of int and float literals with `_` so they're easier to
read. The driver accepts `_` anywhere among the digits, including a float's
fractional part. The convention is groups of three, counted outward from the
decimal point. When you touch a file with ungrouped literals, add the
separators.

```lpc
#define STANDARD_COST 10_000_000

int reserve = 1_500_000;
float ratio = 1_234.567_89;
```

Timestamps are the exception: write them ungrouped, so they read as the
timestamps they are.

```lpc
#define RULES_SINCE 1092288953
```

### Formatting Floats

`sprintf()` has two float formats, and they answer different questions:

| Format | Prints | Use for |
|---|---|---|
| `%g` | the shortest form: `2.5`, `100`, `0.333333` | a float shown as a plain number |
| `%.2f` | a fixed number of decimals: `2.50` | columns, money, anything that must line up |

A bare `%f` always prints six decimals (`2.500000`), which is rarely what a
player should see. Reach for `%g`, or give `%f` a precision. A template
literal interpolates a float through `%g`, so `` `${ratio}` `` needs no
`sprintf()`.

`%g` keeps six significant digits and switches to exponent form outside that
range: `1_500_000.0` prints as `1.5e+06`. For a float that can grow large, use
`%.0f`, or convert it with `to_int()` first. A precision on `%g` counts
significant digits, not decimals (`%.3g` of `1_234.5` is `1.23e+03`).

### Inline Type Annotations for Object Parameters

When a function parameter is typed as `object` but you call methods
specific to a particular class (e.g., `set_env`, `query_pref`), the
LSP cannot resolve those methods. Use an inline `/** @type */`
comment to narrow the type for the LSP:

```lpc
mixed main(/** @type {STD_PLAYER} */ object caller, string str) {
  caller->set_env("colour", "on");   // LSP can resolve this now
}
```

Go shallowest first — pick the shallowest macro the object is known
to be (shallow in the inherit-traversal sense: `STD_PLAYER` is
shallower than `STD_BODY` is shallower than `STD_OBJECT`). Reason
from where the object comes from, not from the methods this function
happens to call: a parameter fed by `main()` in a `cmds/adm/` or
`cmds/dev/` command is a player, whatever the body does with it.
Same principle as LPCDoc `@param` type selection (see the lpcdoc
skill). Common macros: `STD_PLAYER`, `STD_BODY`, `STD_NPC`,
`STD_OBJECT`, `STD_ROOM`, `STD_CONTAINER`.

This annotation is a comment and has no effect on compilation — it
exists solely to give the LSP enough information to validate
`call_other` calls on the parameter.

This is especially useful for ubiquitous functions like `main()` in
commands — `main()` is the only possible entry point and exists in
every command file, so writing an LPCDoc block for it is pointless
boilerplate. The inline `@type` annotation gives the LSP what it
needs without adding a redundant doc comment.

## File Organisation

- Each file should have a header comment describing its purpose and author.
- Header includes come first.
- **Don't include headers that are already auto-included via `<global.h>`** — the driver config sets `<global.h>` as the global include, and `/include/global.h` pulls in `<mudlib.h>`, `<dirs.h>`, `<colour.h>`, `<daemons.h>`, and several others. Re-including any of these is noise. If unsure whether a header is already in scope, grep `/include/global.h`.
- Inherit statements, if necessary, follow header includes.
- Forward declarations come next, in one block (see **Declarations**).
- Global variables follow forward declarations.
- Helper/utility functions placed at the bottom of the file.
- Primary functions should be at the top of the file.
- Related functions should be grouped together.
- Keep file length manageable — consider splitting very large files (>1000 lines) into modules.

## Special LPC Features

### Efuns and Apply Functions

- Driver efuns (built-in functions) are called directly without a namespace.
- Apply functions (like `init()`, `heart_beat()`) are special methods called by the driver — don't rename these.
- Simulated efuns may be provided by the mudlib and called as global functions.

### Function References

A function is a value. Name it bare wherever a function is wanted: as an
argument, in a variable, in an array or mapping.

```lpc
object *livings = filter(obs, living);

call_out(finish_cast, 2, target);
input_to(get_name);

mapping handlers = ([ "attack": do_attack, "defend": do_defend ]);
```

This works for the file's own functions, inherited functions, sefuns, and
efuns. The `(: fn :)` wrapper around a lone name is the older spelling. When
you touch code that uses it, switch it over:

| Older form | Bare reference |
|---|---|
| `filter(obs, (: living :))` | `filter(obs, living)` |
| `filter(obs, (: living($1) :))` | `filter(obs, living)` |
| `call_out((: finish_cast :), 2)` | `call_out(finish_cast, 2)` |
| `evaluate(fn, a, b)` | `fn(a, b)` |

`(: :)` is for the functionals a bare name cannot say:

- **Bound arguments**: `(: finish_cast, target :)`.
- **Expressions**: `(: $1->query_level() > 5 :)`, with `$(value)` to bind a
  local into one.
- **Another object's function**: `(: ob, "query_level" :)`.

Call a function held in a variable directly: `fn(a, b)`. Keep `evaluate()`
for a value that may or may not be a function, such as a property that holds
either a string or a function that builds one.

A bare reference needs the function declared above it. One to a function
defined further down fails to compile with `Undefined variable`, so a file
that passes its functions around carries forward declarations (see
**Declarations**).

**Identity.** A reference to a named function with no bound arguments is one
value per object, however it is spelled and however many times it is
written: `living == (: living :)`. A callback registered by name can be
compared or removed by name, with nothing stored in between. A functional
with bound arguments, or an expression functional, is a new value each time
its expression runs. Store that one in a variable when it has to be compared
or removed later.

### Inheritance and Object References

- Use the available macros when inheriting (e.g., `inherit STD_ROOM;`).
- When inheriting, use standard method calling convention for inherited functions (e.g., `::setup();`).
- For loading objects, prefer `load_object()` for static instances and `clone_object()` for creating new instances.
- Use `this_object()` to refer to the current object and `previous_object()` for the calling object.

### LPC-Specific Data Handling

- Use `copy()` when returning mappings or arrays to avoid reference issues, unless you want to share the reference.
- Prefer explicit casting (e.g., `to_int()`, `to_string()`) over implicit type conversion.
- Use varargs for optional parameters: `varargs void func(int required, int optional)`
- The rest operator `...` on the last parameter collects the remaining arguments into an array. Always declare such a function `varargs`: `varargs void func(int required, mixed rest...)`. The driver accepts `...` without it; the style does not, since the arguments it collects are optional.
- The spread operator `...` can be used to handle variable argument lists, and the syntax is `func(x, arg...)` where `arg` is an array of arguments to be spread by the function.

### Mapping Access

Read and write a mapping's fixed string keys with dot access: `m.key` is
`m["key"]`.

```lpc
string name = data.name;
int hp = data.stats.hp;

data.stats.hp -= damage;
data.last_seen = time();
```

| Bracket form | Dot access |
|---|---|
| `data["name"]` | `data.name` |
| `data["stats"]["hp"]` | `data.stats.hp` |
| `data["count"]++` | `data.count++` |

Brackets stay for every key a bare word cannot say:

- **Computed keys**: `data[key]`, `data[name + "_count"]`.
- **Keys that are not strings**: `data[5]`, `data[tp]`.
- **Keys that are not identifiers**: `data["last seen"]`, `data["pet-name"]`.
- **Keys that match a `#define`**: the preprocessor expands the word before
  the compiler sees it. With `#define level 5` in scope, `data.level` is a
  syntax error. With `#define level rank` it compiles and reads
  `data["rank"]`, with no warning.

The two forms mix freely in one chain: `data.stats[stat]`.

A missing key reads as undefined either way. Stepping *through* a missing or
zero step is an error either way: `data.pet.name` throws when there is no
`"pet"` entry.

**Optional chaining** is for a read where a step may legitimately be absent.
Each `?.` gives undefined when the value to its left is not a mapping. It
guards its own step only: the rest of the chain still runs, so every step
that can receive undefined needs its own `?.`:

```lpc
string pet_name = data?.pet?.name;      // undefined when there is no pet
int count = totals?.[tp]?.kills;        // ?.[ ] for a bracket step

data?.pet.name;                         // still throws when there is no pet
```

A bracket step's key expression is evaluated either way: `data?.[make_key()]`
calls `make_key()` even when `data` is undefined.

Use `?.` only on the steps that can really be missing. It answers undefined
for a step of the wrong type too (a string where a mapping belongs), so a `?.`
on a step that must exist hides the bug a plain `.` would report. It reads
only; a write goes through `.` or brackets.

Class members keep their own `.` and `->` access, unchanged.

### Call Methods

- Use `call_other(obj, "func", args...)` or `obj->func(args...)` for dynamic method calls.

## Defensive Programming

- Validate all inputs, especially those from user input or network sources.
- Check for null with `nullp()` before operations that might fail on null values.
- For user-provided objects, verify they exist with `objectp()` before use.
- When dealing with user input, never trust it — sanitise it first.

## Wrapping Long Calls

When a call is too long for one line, put each argument on its own line
indented one level. The closing `)` drops to its own line only when the final
argument stands alone on a line. When the last argument trails naturally after
other text, close on that same line:

```lpc
tp->simple_action("...message...", fish);  // bare final arg trails -> close here

tp->simple_action("...a long message that "
  "wraps across lines...",
  int_string(distance * 5)
);                                         // final arg stands alone -> ) alone
```

This is for calls. A function's own signature does not wrap (see **Function
Signatures**).

### Strings in Arrays and Mappings

When a string in an array or a mapping wraps, its continuation lines sit
flush with its first line, with no extra indent. That covers array
elements and mapping keys (such as a weighted pool's entries). A mapping
value can also wrap at the same level as its key, and a short value may
trail the key's last line (`"...chimneys.": 10,`) or sit on the next line at
the key's level. A blank line between entries separates them:

```lpc
smells = ({
  "The air carries the smell of woodsmoke and baking bread, drifting up "
  "from the communal ovens.",

  "A salt breeze rolls up from the shore.",
});

weather = ([
  "A thin grey rain settles over the rooftops and beads on the "
  "chimneys.": 10,

  "The wind drops, and the square goes still.": 2,
]);
```

A string that wraps inside a function call, such as `set_long(...)`, is a
call argument. Its continuation lines indent one level, as **Wrapping Long
Calls** describes.

## Line Width

- Lines should be comfortable to read at a glance. Most lines
  naturally fall well under 80 columns; that's fine and normal.
- Don't wrap a line that reads cleanly just because it crosses a
  column threshold. A 90-character line in a block of one-liners
  reads better than an awkwardly broken 78-character one.
- When a line is genuinely hard to parse at a glance, the fix is
  usually structural — extract an intermediate variable, simplify
  the expression, or break a chain of calls into steps. Mechanical
  line-breaking is a last resort.
- If nothing structural helps and you must wrap, somewhere around
  80 columns is a reasonable guide — but use judgment, not a ruler.
- This applies to LPC source files and LPML data files alike.

The guide is mostly about function bodies. A body whose lines are
consistently long is usually asking for its logic to be looked at again —
chopped into steps, or given names that make it readable — and wrapping
those lines only hides that.

Some lines stay whole whatever their length, because each is one unit the
reader takes in at a glance, and splitting it leaves ugly concatenation
that no longer looks like what it produces:

- A function signature, prototype or definition (see **Function
  Signatures**).
- A literal that draws something, like a full-width rule of `=`, or a row of
  a table or sheet laid out to mirror its output.
- A block of lines built as a picture of the output (headers, separators,
  aligned fields). Its lines line up with each other, and wrapping one breaks
  the shape for all of them.
- A `switch` drawn as a lookup table, one aligned `case` per row. The rows
  are the table, so each case stays whole with its columns aligned.

## Performance Considerations

- Avoid expensive operations in frequently called functions.
- Cache results of expensive calculations where appropriate.
- Be mindful of eval cost limits for complex operations.
- Use call_out, or call_out_walltime for delayed execution rather than busy
  loops. For work that must be broken into pieces — a crawl, a sweep, a long
  build — prefer an `async` function with `await async_yield()` over a chain
  of call_outs that re-arm themselves; see the `async-promises` skill.
- Prefer filter/map/member_array over manual iteration where appropriate.

## Async, await, acatch

The full model — promises, the combinators, cancellation, scheduling and the
ways async code fails — lives in the `async-promises` skill. What follows is
only how it is *written*.

`async` is a function modifier and goes where any other modifier goes. It does
not change the declared return type — `async int f()` still checks `return 1;`
against `int` — but every call site receives `promise<int>` instead. A prototype
must agree with its definition about `async`, and an override with the function
it overrides.

```lpc
private async void collect_dir();          // prototype must agree about async
public async int async_act(string action, float delay) {
```

`await` is a prefix unary expression, so it takes a space after it like `return`
does, and binds tighter than binary operators — `await a + b` is `(await a) + b`.
Parenthesise when that is not what you mean.

```lpc
int completed = await tp->async_act("punch", 2.0);
```

`acatch` is `catch` for code that may suspend, with the same value convention
(`0` on success, the error otherwise). It takes an expression or a block; the
block form ends with a semicolon because it is an expression:

```lpc
mixed err = acatch {
  paths = await async_getdir(current);
};

mixed err = acatch(await tp->async_act("punch", 2.0));
```

`await` and `acatch` are legal **only directly inside an `async` body** — never
in a `(: :)` functional or an anonymous function, and never inside `catch(...)`
or `time_expression(...)`. An apply, a command entry point, a verb function or
anything else whose return value a caller reads immediately must **not** be
`async`; have it call an async function instead.

Reach for `async` when a function must suspend without blocking the driver, or
when long work needs a fresh evaluation-cost budget per piece. Sync is the
default, not the fallback — see the `async-promises` skill before writing
either.

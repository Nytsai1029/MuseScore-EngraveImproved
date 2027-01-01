# Code style

Uniform code matters more here than personal style: match the file you are editing, and don't fight the formatter.
If a rule makes a piece of code clearly worse, break it there.

## C++

### Files

- Use 4 spaces, never tabs. Keep lines under 120 characters.
- Headers end in `.h`, sources in `.cpp`. Start every file with the license text; headers then use `#pragma once`.
- Headers hold declarations. Put implementations there only when necessary, as for templates.
- Keep `#include`s minimal and prefer forward declarations in headers. Group includes by category with a blank line
  between groups, in alphabetical order inside each group.
- Order a class file like this: license, guard, includes, forward declarations, namespace, class declaration, Qt macros,
  public API, slots, signals, protected and private sections, members.

### Names and declarations

- Namespaces are lowercase: `muse::*` in `src/framework/`, `mu::*` everywhere else.
- Use `PascalCase` for types, `camelCase` for variables and functions, `UPPER_CASE` for constants, and the prefix `m_`
  for data members. Acronyms follow the same pattern: `XmlReader`, not `XMLReader`.
- Declare one variable per line, initialize it immediately, and give it a meaningful name.
- Use `nullptr`, not `0`, for pointers.

### Formatting and control flow

- Attach the opening brace of control statements (`if (...) {`). Put the opening brace of functions and classes on its
  own line.
- Always use braces, even around a single statement. Write one statement per line.
- Don't write `else` after an early `return`.
- Put the colon of a constructor initializer list on a new line.
- Use single blank lines, sparingly. Put spaces around operators and after commas.
- Add parentheses to make precedence explicit. When an expression wraps, start the next line with the operator.

### Casts and types

- Never use C-style casts.
- Use `static_cast` for fundamental types, and for pointers when the cast is certain to be valid.
- Use `isType()` / `toType()` for engraving objects and `qobject_cast` for `QObject` subclasses. `dynamic_cast` is
  slower; use it only when a check at run time is needed.
- Use `reinterpret_cast` only as a last resort.
- Use `auto` where it removes a repeated or very long type name, such as after a cast or for iterators.

## QML

Follow the C++ rules, and:

- Keep the opening brace on the same line, without exceptions.
- Put private properties and state into a separate internal object.
- Order the contents of an item: `id`, anchors and layout properties, other properties, navigation properties, signal
  handlers.

## CMake

There are no written rules. Match the surrounding file.

## Bash

- Check for Bash 4+ if the script needs it.
- Start with `set -euo pipefail`; add `-x` only while debugging.
- Use `UPPER_CASE` for constants and environment variables, `snake_case` for other variables and functions.
- Declare variables in functions with `local` or `local -r`.
- Prefer `printf` to `echo` when the arguments are not known in advance.

## Python

Use `PascalCase` for classes and `snake_case` for everything else.

## Formatter

C, C++, and Objective-C files in `src/` are formatted with [uncrustify](https://github.com/uncrustify/uncrustify):

```bash
tools/codestyle/uncrustify_run_file.sh <file>
hooks/install.sh   # installs a pre-commit hook that checks staged files
```

Both need `uncrustify` on `PATH`.

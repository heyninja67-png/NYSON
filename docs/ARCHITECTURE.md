# Nyson Architecture — 0.1.0

## Current execution pipeline

`source (.nys) → lexer → tokens → parser → AST → interpreter → output`

- **Lexer:** converts source text into tokens and tracks line numbers.
- **Parser:** validates grammar and creates a small AST.
- **Interpreter:** evaluates statements and expressions in an environment.
- **Environment:** stores variables, constants and lexical parent scopes.
- **CLI:** exposes run, check and repl commands.

## Host implementation

The current interpreter is implemented in Python 3.10+. Python is the implementation language for the prototype runtime, not the language users write. The long-term plan is to ship a standalone runtime so end users do not need to manage Python.

## Safety boundaries

Nyson code does not receive Python `eval`, `exec`, imports or arbitrary host objects. The runtime has basic loop limits, but it is not a hardened sandbox. Untrusted programs must not be run with sensitive privileges.

## Planned evolution

The architecture should keep the language grammar independent from host integrations. Modules for Discord, web, apps, games and databases should be implemented as explicit standard-library packages with documented permissions and stable APIs.

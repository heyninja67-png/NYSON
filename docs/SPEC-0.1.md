# Nyson Language Specification — 0.1.0 (Experimental)

## Scope

This document defines the implemented subset of Nyson 0.1.0. It is a living specification and may change before 1.0.

## Source files

- UTF-8 text.
- Recommended extension: `.nys`.
- Statements may be separated by newlines or semicolons.
- Comments begin with `//` or `#`.

## Lexical elements

Identifiers begin with an ASCII or Latin accented letter or underscore, followed by letters, digits or underscores. Numeric literals are integers or decimal numbers. Strings may use single or double quotes and support basic escaped newline, tab, quote and backslash sequences.

## Bilingual keywords

| English | Portuguese |
|---|---|
| `let`, `var` | — |
| `const` | — |
| `fn`, `function` | `funcao`, `função` |
| `if` | `se` |
| `else` | `senao`, `senão` |
| `while` | `enquanto` |
| `repeat` | `repetir` |
| `return` | `retornar` |
| `true`, `false`, `null` | `verdadeiro`, `falso`, `nulo` |
| `and`, `or`, `not` | `e`, `ou`, `nao`, `não` |
| `say`, `print` | `mostrar`, `diga` |

## Statements

Implemented statements: variable/constant declaration, named function declaration, if/else, while, repeat, return, output, block and expression statement.

## Expressions

Implemented values: number, string, boolean, null, array and object. Implemented operations: unary minus/not; arithmetic; comparisons; logical and/or; function calls; property access; indexing; assignment and compound assignment.

## Functions

Functions are declared with `fn name(parameters) { ... }` or `function`. Functions use lexical closures and return `null` when no explicit return is executed.

## Standard functions

`len`, `str`, `number`, `type_of`, `range`, `input`.

## Runtime limits

The interpreter limits while/repeat/range iteration to 100,000. This is a guardrail, not a complete security sandbox. Do not run untrusted code in a privileged environment.

## Not in 0.1.0

Imports, modules, classes, for-loops, async/await, user-defined exceptions, network APIs, GUI APIs, game engine, package manager, native compiler and standalone runtime.

# Nyson Bytecode Format — NYC v1 (draft)

The `.nyc` format is architecture-independent. It contains a header, constant pool, function table and instruction arrays. The encoding is canonical and must be validated before execution.

## Program record

- `magic`: `NYSC`
- `version`: integer format version (currently 1 in the draft emitter)
- `constants`: immutable constant pool
- `functions`: function records containing name, parameters and code
- `code`: entry-point instruction list

The binary encoding is supplied by `std.bytecode`; it must reject invalid lengths, invalid indices, truncated data and unsupported versions.

## Stack model

Instructions use a value stack and a lexical environment. A function call creates a frame with local parameters and a reference to its closure environment. The VM must enforce stack bounds and call-depth limits.

## Draft opcodes

| Opcode | Stack behavior / meaning |
|---|---|
| `CONST index` | Push constant pool value |
| `LOAD name` | Push variable value |
| `DEFINE descriptor` | Pop value and define variable; descriptor includes name/constant |
| `STORE name` | Store top value in an existing mutable variable and leave assigned value on stack |
| `POP` | Discard top value |
| `PRINT` | Pop and write value to standard output |
| `MAKE_ARRAY count` | Pop count values and push array |
| `MAKE_OBJECT keys` | Pop values and construct object using ordered key list |
| `GET_PROPERTY name` | Replace target with named property |
| `GET_INDEX` | Pop index and target, then push indexed value |
| `CALL count` | Pop arguments and callee, invoke it, push return value |
| `MAKE_FUNCTION index` | Push function with current lexical environment as closure |
| `BINARY_operator` | Pop right/left operands, push result |
| `UNARY_operator` | Apply unary operation to top value |
| `JUMP address` | Set instruction pointer |
| `JUMP_IF_FALSE address` | Pop condition; jump when false |
| `REPEAT_BEGIN end` | Pop repeat count; skip to end if count is zero, otherwise create repeat frame |
| `REPEAT_NEXT begin` | Decrement repeat frame; jump to body while iterations remain |
| `ITER_INIT name` | Pop iterable and create iterator frame |
| `ITER_NEXT end` | Bind next item to name, or jump to end when exhausted |
| `IMPORT descriptor` | Resolve module and bind its alias |
| `RETURN` | Return top stack value from current function |
| `HALT` | End the entry program |

## Status

This is a draft contract matching the current Nyson bytecode emitter direction. It is not yet a stable public VM specification. The Stage 0 implementation must add conformance tests for every opcode before NYC v1 is frozen.

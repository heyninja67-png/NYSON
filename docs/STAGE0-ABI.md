# Stage 0 ABI — Native bootstrap contract

This document is the boundary between a tiny native VM and the Nyson codebase. High-level language behavior belongs in `.nys` modules. The native VM must not contain Discord, web framework, UI, game engine, package manager or other product-level implementations.

## Why a native bootstrap exists

A new language cannot execute its first compiler without an already executable foundation. Stage 0 is that foundation. This is a one-time bootstrap concept shared by self-hosted compilers; it does not mean users write applications in another language.

## Required native primitives

### Text and Unicode
- `native.text_length(text)`
- `native.text_at(text, index)`
- `native.text_slice(text, start, end)`
- `native.text_lower(text)`
- `native.string_to_number(text)`
- `native.unicode_is_letter(char)`
- `native.unicode_is_digit(char)`
- `native.unicode_is_space(char)`
- `native.value_to_string(value)`
- `native.type_of(value)`

### Collections
- `native.collection_length(value)`
- `native.collection_push(array, value)`
- `native.collection_contains(collection, value)`
- `native.collection_index_of(collection, value)`
- `native.collection_slice(collection, start, end)`
- `native.map_has(map, key)`
- `native.map_get(map, key)`
- `native.map_set(map, key, value)`

### Files and terminal
- `native.file_read_text(path)`
- `native.file_write_bytes(path, bytes)`
- `native.console_write(text)`
- `native.console_read_line()`
- `native.raise_error(message)`

### Process and path
- `native.process_arguments()`
- `native.process_exit(code)`
- `native.path_replace_extension(path, extension)`
- `native.platform()`

### Bytecode
- `native.bytecode_encode(program)`
- `native.bytecode_decode(bytes)`
- `native.bytecode_verify(program)`
- `native.bytecode_run(program)`
- `native.abi_version()`

## Runtime requirements

The VM must validate bytecode magic/version, reject malformed operands, bound allocations and recursion, and produce source-aware errors where debug metadata is present. File operations must respect current working directory and operating-system permissions.

## Implementation status

This ABI is a design contract. No Stage 0 executable is currently included or claimed to exist. The `.nys` wrappers in `src/stdlib` are not runnable until a VM implementing this ABI is built and tested.

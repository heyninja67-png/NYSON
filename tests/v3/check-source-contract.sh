#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
lexer="$root/src/v3/compiler/lexer.nys"
parser="$root/src/v3/compiler/parser.nys"
contract="$root/tests/v3/frontend-contract.nys"
studio="$root/apps/studio/studio.nys"
platform="$root/apps/studio/platform.nys"

require_pattern() {
  local file="$1"
  local pattern="$2"
  local label="$3"
  if ! grep -Eq "$pattern" "$file"; then
    echo "FAIL: missing $label in $file" >&2
    exit 1
  fi
  echo "OK: $label"
}

# Lexer vocabulary coverage. This guards the 0.3 source contract; it does not
# claim to execute the 0.3 lexer implementation.
for word in module use record intrinsic proc if else while break; do
  require_pattern "$lexer" "\"$word\"" "lexer keyword $word"
done

# Parser production coverage.
for production in parse_import parse_type parse_parameters parse_fields parse_procedure parse_intrinsic parse_postfix parse_expression; do
  require_pattern "$parser" "proc $production\\(" "parser production $production"
done

# End-to-end source samples must exercise the language constructs the Studio
# project depends on. The Stage 0 compiler intentionally does not parse these.
for word in world event state flow listen emit when otherwise; do
  require_pattern "$contract" "\\b$word\\b" "frontend fixture construct $word"
done
for word in world event state flow listen emit; do
  require_pattern "$studio" "\\b$word\\b" "Studio source construct $word"
done
for word in module intrinsic fs_read_text ui_window_create; do
  require_pattern "$platform" "\\b$word\\b" "platform contract construct $word"
done

echo "Nyson 0.3 source-contract checks: PASS"
echo "Note: these are source integrity checks, not executable parser conformance tests."

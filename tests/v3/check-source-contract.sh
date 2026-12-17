#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
lexer="$root/src/v3/compiler/lexer.nys"
parser="$root/src/v3/compiler/parser.nys"
contract="$root/tests/v3/frontend-contract.nys"
studio="$root/apps/studio/studio.nys"
platform="$root/apps/studio/platform.nys"
host="$root/src/v3/compiler/host.nys"
ast="$root/src/v3/compiler/ast.nys"
frontend="$root/src/v3/compiler/frontend.nys"
workspace="$root/apps/studio/workspace.nys"
shell="$root/apps/studio/shell.nys"
theme="$root/apps/studio/theme.nys"
viewtree="$root/apps/studio/view_tree.nys"
editor="$root/apps/studio/editor.nys"
diagnostics="$root/apps/studio/diagnostics.nys"
commands="$root/apps/studio/commands.nys"
uiruntime="$root/apps/studio/ui_runtime.nys"
app="$root/apps/studio/app.nys"
highlighter="$root/apps/studio/syntax_highlighting.nys"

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

# Shared AST records and public frontend entry points.
require_pattern "$ast" "record Token" "shared Token record"
require_pattern "$ast" "record Node" "shared Node record"
require_pattern "$frontend" "proc tokenize\\(" "frontend tokenize entry point"
require_pattern "$frontend" "proc parse_source\\(" "frontend parse entry point"
require_pattern "$frontend" "lexer.scan" "frontend lexer integration"
require_pattern "$frontend" "parser.parse" "frontend parser integration"

# Lexer vocabulary coverage. This guards the 0.3 source contract; it does not
# claim to execute the 0.3 lexer implementation.
for word in module use record intrinsic proc if else while break; do
  require_pattern "$lexer" "\"$word\"" "lexer keyword $word"
done

# Every reserved word must have a deterministic token kind in Nyson code.
for pair in "world WORLD" "event EVENT" "value VALUE" "state STATE" "derive DERIVE" "flow FLOW" "listen LISTEN" "as AS" "grant GRANT" "emit EMIT" "yield YIELD" "await AWAIT" "spawn SPAWN" "when WHEN" "otherwise OTHERWISE" "true TRUE" "false FALSE" "none NONE" "and AND" "or OR" "not NOT" "proc PROC" "var VAR" "let LET" "return RETURN" "while WHILE" "if IF" "else ELSE" "break BREAK" "module MODULE" "use USE" "record RECORD" "intrinsic INTRINSIC"; do
  read -r word kind <<< "$pair"
  require_pattern "$host" "word == \"$word\" \\{ return \"$kind\" \\}" "keyword mapping $word -> $kind"
done

# Parser production coverage.
for production in parse_import parse_type parse_parameters parse_fields parse_procedure parse_intrinsic parse_postfix parse_expression; do
  require_pattern "$parser" "proc $production\\(" "parser production $production"
done

# Parser must cover constructs used inside its own Nyson implementation.
for feature in LOCAL_IMMUTABLE FIELD_INIT RECORD_INIT OBJECT; do
  require_pattern "$parser" "\"$feature\"" "parser AST feature $feature"
done

# End-to-end source samples must exercise the language constructs the Studio
# project depends on. The Stage 0 compiler intentionally does not parse these.
for word in world event state flow listen emit when otherwise; do
  require_pattern "$contract" "\\b$word\\b" "frontend fixture construct $word"
done
for word in world event state listen emit; do
  require_pattern "$studio" "\\b$word\\b" "Studio source construct $word"
done
for word in module intrinsic fs_read_text ui_window_create; do
  require_pattern "$platform" "\\b$word\\b" "platform contract construct $word"
done

# Studio application modules are authored in Nyson. These checks guard source presence;
# they do not claim that a renderer or Android runtime exists.
require_pattern "$workspace" "world NysonStudioWorkspace" "Studio workspace model"
require_pattern "$workspace" "WorkspaceFilesLoaded" "Studio project file event"
require_pattern "$workspace" "FileFilterChanged" "Studio file filtering event"
require_pattern "$shell" "world NysonStudioShell" "Studio shell model"
require_pattern "$shell" "CommandPaletteToggled" "Studio command palette state"
require_pattern "$shell" "SettingsToggled" "Studio settings state"
require_pattern "$theme" "world NysonStudioTheme" "Studio theme model"
require_pattern "$theme" "colorBackground" "Studio background token"
require_pattern "$theme" "fontCode" "Studio code font token"

require_pattern "$viewtree" "world NysonStudioViewTree" "declarative Studio view tree"
require_pattern "$viewtree" "id: \"application-shell\"" "Studio application shell layout"
require_pattern "$viewtree" "id: \"source-editor\"" "Nyson source editor view"
require_pattern "$viewtree" "id: \"integrated-console\"" "integrated Studio console view"
require_pattern "$viewtree" "action: \"compiler.run\"" "Studio run action"

require_pattern "$parser" "while not at" "parser top-level declaration loop"
require_pattern "$editor" "world NysonStudioEditor" "Studio editor state model"
require_pattern "$highlighter" "proc highlights" "Nyson-native syntax highlighter"
require_pattern "$highlighter" "lexer.scan" "Studio highlighter uses compiler lexer"
require_pattern "$viewtree" "highlighter:" "Studio editor highlighter binding"
require_pattern "$editor" "EditorInsertRequested" "Studio editor insertion event"
require_pattern "$editor" "derive dirty" "Studio editor dirty derivation"
require_pattern "$diagnostics" "record StudioDiagnostic" "structured Studio diagnostics"
require_pattern "$diagnostics" "DiagnosticsReplaced" "Studio diagnostics update event"
require_pattern "$commands" "record StudioCommand" "Studio command registry record"
require_pattern "$commands" "CommandInvoked" "Studio command dispatch event"
require_pattern "$commands" "CommandRejected" "disabled compiler action guard"
require_pattern "$uiruntime" "record UiNode" "declarative UI node model"
require_pattern "$uiruntime" "PlatformRenderTreeRequested" "platform render-tree boundary"
require_pattern "$app" "world NysonStudioApplication" "Studio application entry point"
require_pattern "$app" "platform.ui_render_tree" "Studio app render invocation"
require_pattern "$app" "platform.app_pick_project_directory" "Studio project picker action"
require_pattern "$app" "platform.fs_list" "Studio project explorer filesystem integration"
require_pattern "$app" "platform.fs_read_text" "Studio file open filesystem integration"
require_pattern "$app" "platform.fs_write_text" "Studio file save filesystem integration"
require_pattern "$app" "EditorContentChanged" "Studio editor content event"
require_pattern "$app" "platform.ui_set_binding" "reactive Studio state binding"
require_pattern "$app" 'action.action == "panel-explorer"' "Studio explorer panel action"
require_pattern "$app" 'action.action == "panel-search"' "Studio search panel action"
require_pattern "$app" 'action.action == "panel-extensions"' "Studio extensions panel feedback"
require_pattern "$app" 'ui_set_binding\("dirty", dirty\)' "Studio dirty-state binding"
require_pattern "$viewtree" 'textBinding: "activeFile"' "active editor tab binding"
require_pattern "$viewtree" "project-files" "dynamic Studio project explorer list"
require_pattern "$viewtree" "search-panel" "Studio search panel"
require_pattern "$platform" "intrinsic ui_render_tree" "platform renderer intrinsic"
require_pattern "$platform" "intrinsic ui_input_create" "platform input primitive"
require_pattern "$platform" "intrinsic ui_console_create" "platform console primitive"
require_pattern "$platform" "intrinsic text_slice" "editor text primitive"

echo "Nyson 0.3 source-contract checks: PASS"
echo "Note: these are source integrity checks, not executable parser conformance tests."

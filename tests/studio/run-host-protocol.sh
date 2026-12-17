#!/usr/bin/env bash
set -Eeuo pipefail
trap 'echo "Falha na linha $LINENO: $BASH_COMMAND"; tail -n 100 build/studio-host-protocol.log 2>/dev/null || true' ERR

mkdir -p build
cat <<'EVENTS' | ./build/nyson eval apps/studio/runner.nys > build/studio-host-protocol.log
EVENT	StudioUiAction	{"action":"project.open","value":"","number":0}
EVENT	ProjectDirectorySelected	{"path":"/projects/demo"}
EVENT	ProjectFilesListed	{"path":"/projects/demo","files":[{"name":"main.nys","path":"content://demo/main.nys","directory":false}]}
EVENT	FileOpenRequested	{"path":"content://demo/main.nys"}
EVENT	FileContentsLoaded	{"path":"content://demo/main.nys","contents":"say hello","success":true}
EVENT	EditorSelectionChanged	{"start":4,"finish":9}
EVENT	StudioUiAction	{"action":"editor.content-changed","value":"say world","number":0}
EVENT	EditorCursorMoved	{"offset":9}
EVENT	EditorKeyPressed	{"key":"LEFT","text":"","shift":true,"ctrl":false}
EVENT	EditorKeyPressed	{"key":"BACKSPACE","text":"","shift":false,"ctrl":false}
EVENT	EditorKeyPressed	{"key":"TEXT","text":"d","shift":false,"ctrl":false}
EVENT	EditorKeyPressed	{"key":"UNDO","text":"","shift":false,"ctrl":true}
EVENT	EditorKeyPressed	{"key":"REDO","text":"","shift":false,"ctrl":true}
EVENT	EditorKeyPressed	{"key":"HOME","text":"","shift":false,"ctrl":false}
EVENT	EditorKeyPressed	{"key":"END","text":"","shift":false,"ctrl":false}
EVENT	StudioUiAction	{"action":"file.save","value":"","number":0}
EVENT	FileWriteCompleted	{"path":"content://demo/main.nys","contents":"say world","success":true}
EVENT	StudioUiAction	{"action":"file.new","value":"","number":0}
EVENT	FileCreated	{"path":"content://demo/untitled.nys","success":true}
EVENT	StudioUiAction	{"action":"editor.content-changed","value":"say new","number":0}
EVENT	StudioUiAction	{"action":"file.save","value":"","number":0}
EVENT	FileWriteCompleted	{"path":"content://demo/untitled.nys","contents":"say new","success":true}
EVENT	StudioUiAction	{"action":"editor.content-changed","value":"fn main() { return 42 }\n# note","number":0}
EVENT	EditorCursorMoved	{"offset":29}
EVENT	EditorKeyPressed	{"key":"UP","text":"","shift":false,"ctrl":false}
EVENT	EditorKeyPressed	{"key":"DOWN","text":"","shift":false,"ctrl":false}
EVENT	ApplicationViewportChanged	{"width":960,"height":540}
EVENT	PointerPressed	{"x":300,"y":310}
EVENT	PointerMoved	{"x":324,"y":310}
EVENT	PointerReleased	{"x":324,"y":310}
EVENT	StudioUiAction	{"action":"compiler.build","value":"","number":0}
EVENT	StudioUiAction	{"action":"compiler.run","value":"","number":0}
EVENT	EditorSelectionChanged	{"start":0,"finish":2}
EVENT	EditorKeyPressed	{"key":"COPY","text":"","shift":false,"ctrl":true}
EVENT	EditorKeyPressed	{"key":"PASTE","text":"","shift":false,"ctrl":true}
EVENT	EditorClipboardLoaded	{"contents":"xy"}
EVENT	EditorSelectionChanged	{"start":0,"finish":2}
EVENT	EditorKeyPressed	{"key":"CUT","text":"","shift":false,"ctrl":true}
QUIT
EVENTS

grep -q '^READY$' build/studio-host-protocol.log
grep -q '^FRAME_BEGIN$' build/studio-host-protocol.log
grep -q '^DRAW_RECT' build/studio-host-protocol.log
grep -q '^DRAW_TEXT' build/studio-host-protocol.log
grep -q '^FRAME_END$' build/studio-host-protocol.log
grep -q 'PICK_DIRECTORY' build/studio-host-protocol.log
grep -q 'FS_LIST' build/studio-host-protocol.log
grep -q 'FS_READ' build/studio-host-protocol.log
grep -q 'FS_WRITE' build/studio-host-protocol.log
grep -q 'FS_CREATE' build/studio-host-protocol.log
grep -q '^CLIPBOARD_WRITE' build/studio-host-protocol.log
grep -q '^CLIPBOARD_READ' build/studio-host-protocol.log
grep -q 'untitled.nys' build/studio-host-protocol.log
grep -q 'Arquivo salvo' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -q '^FOCUS' build/studio-host-protocol.log
grep -Fq 'hit_test_visible' apps/studio/app.nys
grep -Fq 'PointerPressed' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'PointerMoved' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'PointerReleased' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'undoAvailable' apps/studio/app.nys
grep -Fq 'redoAvailable' apps/studio/app.nys
! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c

echo "Nyson Studio host protocol: OK"

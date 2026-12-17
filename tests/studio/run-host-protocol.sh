#!/usr/bin/env bash
set -Eeuo pipefail
trap 'echo "Falha na linha $LINENO: $BASH_COMMAND"; tail -n 80 build/studio-host-protocol.log 2>/dev/null || true' ERR

mkdir -p build
printf 'EVENT\tStudioUiAction\t{"action":"project.open","value":"","number":0}\nEVENT\tProjectDirectorySelected\t{"path":"/projects/demo"}\nEVENT\tProjectFilesListed\t{"path":"/projects/demo","files":[{"name":"main.nys","path":"content://demo/main.nys","directory":false}]}\nEVENT\tStudioUiAction\t{"action":"project.file-selected","value":"content://demo/main.nys","number":0}\nEVENT\tFileContentsLoaded\t{"path":"content://demo/main.nys","contents":"say hello","success":true}\nEVENT\tEditorSelectionChanged\t{"start":4,"finish":9}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"say world","number":0}\nEVENT\tEditorCursorMoved\t{"offset":9}\nEVENT\tEditorKeyPressed\t{"key":"LEFT","text":"","shift":true,"ctrl":false}\nEVENT\tEditorKeyPressed\t{"key":"BACKSPACE","text":"","shift":false,"ctrl":false}\nEVENT\tEditorKeyPressed\t{"key":"TEXT","text":"d","shift":false,"ctrl":false}\nEVENT\tEditorKeyPressed\t{"key":"UNDO","text":"","shift":false,"ctrl":true}\nEVENT\tEditorKeyPressed\t{"key":"REDO","text":"","shift":false,"ctrl":true}\nEVENT\tEditorKeyPressed\t{"key":"HOME","text":"","shift":false,"ctrl":false}\nEVENT\tEditorKeyPressed\t{"key":"END","text":"","shift":false,"ctrl":false}\nEVENT\tStudioUiAction\t{"action":"file.save","value":"","number":0}\nEVENT\tFileWriteCompleted\t{"path":"content://demo/main.nys","contents":"say world","success":true}\nEVENT\tStudioUiAction\t{"action":"file.new","value":"","number":0}\nEVENT\tFileCreated\t{"path":"content://demo/untitled.nys","success":true}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"say new","number":0}\nEVENT\tStudioUiAction\t{"action":"file.save","value":"","number":0}\nEVENT\tFileWriteCompleted\t{"path":"content://demo/untitled.nys","contents":"say new","success":true}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"fn main() { return 42 }\\n# note","number":0}\nEVENT\tEditorCursorMoved\t{"offset":29}\nEVENT\tEditorKeyPressed\t{"key":"UP","text":"","shift":false,"ctrl":false}\nEVENT\tEditorKeyPressed\t{"key":"DOWN","text":"","shift":false,"ctrl":false}\nEVENT\tEditorKeyPressed\t{"key":"HOME","text":"","shift":false,"ctrl":false}\nEVENT\tEditorKeyPressed\t{"key":"END","text":"","shift":false,"ctrl":false}\nEVENT\tApplicationViewportChanged\t{"width":960,"height":540}\nEVENT\tPointerPressed\t{"x":300,"y":210}\nEVENT\tStudioUiAction\t{"action":"compiler.build","value":"","number":0}\nEVENT\tStudioUiAction\t{"action":"compiler.run","value":"","number":0}\nQUIT\n' | ./build/nyson eval apps/studio/runner.nys > build/studio-host-protocol.log || { cat build/studio-host-protocol.log; exit 1; }

grep -q '^READY$' build/studio-host-protocol.log
grep -q '^FRAME_BEGIN$' build/studio-host-protocol.log
grep -q '^DRAW_RECT' build/studio-host-protocol.log
grep -q '^DRAW_TEXT' build/studio-host-protocol.log
grep -q '^FRAME_END$' build/studio-host-protocol.log
! grep -q '^NODE' build/studio-host-protocol.log
! grep -q '^LAYOUT' build/studio-host-protocol.log

grep -q 'PICK_DIRECTORY' build/studio-host-protocol.log
grep -q 'FS_LIST' build/studio-host-protocol.log
grep -q 'main.nys' build/studio-host-protocol.log
grep -q 'FS_READ' build/studio-host-protocol.log
grep -q 'FS_WRITE' build/studio-host-protocol.log
grep -q 'FS_CREATE' build/studio-host-protocol.log
grep -q 'untitled.nys' build/studio-host-protocol.log
grep -q 'Arquivo salvo' build/studio-host-protocol.log

grep -Fq $'BIND\teditorBuffer\t"say worl"' build/studio-host-protocol.log
grep -Fq $'BIND\teditorBuffer\t"say world"' build/studio-host-protocol.log
test "$(grep -Fc $'BIND\teditorBuffer\t"say worl"' build/studio-host-protocol.log)" -ge 2
test "$(grep -Fc $'BIND\teditorBuffer\t"say world"' build/studio-host-protocol.log)" -ge 2
grep -Fq $'BIND\teditorCursor\t"9"' build/studio-host-protocol.log
grep -Fq $'BIND\teditorCursor\t"5"' build/studio-host-protocol.log
grep -Fq $'BIND\teditorCursor\t"24"' build/studio-host-protocol.log
grep -Fq grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"29"' build/studio-host-protocol.log
grep -Fq 

grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"1"' build/studio-host-protocol.log

grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"29"' build/studio-host-protocol.log
grep -Fq grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"29"' build/studio-host-protocol.log
grep -Fq 

grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"1"' build/studio-host-protocol.log

grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"1"' build/studio-host-protocol.log

grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"29"' build/studio-host-protocol.log
grep -Fq 

grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java

BIND\teditorCursor\t"1"' build/studio-host-protocol.log

grep -Fq $'BIND\tconsoleOutput\t"Build concluído. Funções: 1"' build/studio-host-protocol.log
grep -Fq $'BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq $'BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log

grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t20\t2\tnumber' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t1\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'FOCUS\tsource-editor' build/studio-host-protocol.log

! grep -Eq 'UiNode|LayoutRect|EditorGlyph|EditorSelectionRect|editor_cursor|editor_selection|find_rect|find_node|set_node_property' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'send_event(h,"PointerPressed",payload)' apps/studio/android/app/src/main/cpp/nyson_native_activity.c
grep -Fq 'DRAW_RECT' apps/studio/runner.nys
grep -Fq 'hit_test_visible' apps/studio/app.nys
! grep -Eq 'resolveFile|currentTreeUri' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java
grep -Fq 'createFile(Activity owner, String parentUri, String name)' apps/studio/android/app/src/main/java/org/nyson/studio/NysonSafBridgeActivity.java


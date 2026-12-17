#!/usr/bin/env bash
set -euo pipefail

mkdir -p build
printf 'EVENT\tStudioUiAction\t{"action":"project.open","value":"","number":0}\nEVENT\tProjectDirectorySelected\t{"path":"/projects/demo"}\nEVENT\tProjectFilesListed\t{"path":"/projects/demo","files":[{"name":"main.nys","path":"content://demo/main.nys","directory":false}]}\nEVENT\tStudioUiAction\t{"action":"project.file-selected","value":"content://demo/main.nys","number":0}\nEVENT\tFileContentsLoaded\t{"path":"content://demo/main.nys","contents":"say hello","success":true}\nEVENT\tEditorSelectionChanged\t{"start":4,"finish":9}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"say world","number":0}\nEVENT\tStudioUiAction\t{"action":"file.save","value":"","number":0}\nEVENT\tFileWriteCompleted\t{"path":"content://demo/main.nys","contents":"say world","success":true}\nEVENT\tStudioUiAction\t{"action":"file.new","value":"","number":0}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"say new","number":0}\nEVENT\tStudioUiAction\t{"action":"file.save","value":"","number":0}\nEVENT\tFileWriteCompleted\t{"path":"/projects/demo/untitled.nys","contents":"say new","success":true}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"say \\"unfinished","number":0}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"world Demo { # note\\n state count: Count = 42\\n}","number":0}\nEVENT\tStudioUiAction\t{"action":"editor.content-changed","value":"module app.main; flow main { yield 42 }","number":0}\nEVENT\tStudioUiAction\t{"action":"compiler.run","value":"","number":0}\nEVENT\tApplicationViewportChanged\t{"width":960,"height":540}\nQUIT\n' | ./build/nyson eval apps/studio/runner.nys > build/studio-host-protocol.log || { cat build/studio-host-protocol.log; exit 1; }

cat build/studio-host-protocol.log
grep -q '^NODE' build/studio-host-protocol.log
grep -q '^LAYOUT' build/studio-host-protocol.log
grep -Fq $'LAYOUT\tnyson-studio\t0\t0\t1280\t720' build/studio-host-protocol.log
grep -Fq $'LAYOUT\tworkspace\t0\t52\t1280\t488' build/studio-host-protocol.log
grep -Fq $'LAYOUT\tnyson-studio\t0\t0\t960\t540' build/studio-host-protocol.log
grep -Fq $'LAYOUT\tworkspace\t0\t52\t960\t308' build/studio-host-protocol.log
grep -q '^READY$' build/studio-host-protocol.log
grep -q 'PICK_DIRECTORY' build/studio-host-protocol.log
grep -q 'FS_LIST' build/studio-host-protocol.log
grep -q 'main.nys' build/studio-host-protocol.log
grep -q 'FS_READ' build/studio-host-protocol.log
grep -q 'FS_WRITE' build/studio-host-protocol.log
grep -q 'untitled.nys' build/studio-host-protocol.log
grep -q 'Arquivo salvo' build/studio-host-protocol.log
grep -Fq $'BIND\teditorBuffer\t"say world"' build/studio-host-protocol.log
grep -Fq grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t5\t11\tstring' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t14\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t23\t2\tnumber' build/studio-host-protocol.log
BIND\teditorCursor\t"9"' build/studio-host-protocol.log
grep -Fq grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t5\t11\tstring' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t14\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t23\t2\tnumber' build/studio-host-protocol.log
BIND\tconsoleOutput\t"Resultado: 42"' build/studio-host-protocol.log
grep -Fq grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t5\t11\tstring' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t14\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t23\t2\tnumber' build/studio-host-protocol.log
BIND\tstatus\t"Execução concluída"' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_BEGIN$' build/studio-host-protocol.log
grep -q '^HIGHLIGHT_END$' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t5\t11\tstring' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t1\t14\t6\tcomment' build/studio-host-protocol.log
grep -Fq $'HIGHLIGHT\t2\t23\t2\tnumber' build/studio-host-protocol.log

#!/usr/bin/env bash
set -euo pipefail

mkdir -p build
printf 'EVENT\tStudioUiAction\t{"action":"project.open","value":"","number":0}\nEVENT\tProjectDirectorySelected\t{"path":"/projects/demo"}\nQUIT\n' \
  | ./build/nyson eval apps/studio/runner.nys \
  > build/studio-host-protocol.log

grep -q '^NODE' build/studio-host-protocol.log
grep -q '^READY$' build/studio-host-protocol.log
grep -q 'PICK_DIRECTORY' build/studio-host-protocol.log
grep -q 'ProjectDirectorySelected' build/studio-host-protocol.log

grep -Fq grep -Fq 
FS_LIST\\t/projects/demo\\tProjectFilesListed' build/studio-host-protocol.log
grep -q $'^BIND\\tprojectRoot\\t' build/studio-host-protocol.log
BIND\\tprojectName\\t' build/studio-host-protocol.log
FS_LIST\\t/projects/demo\\tProjectFilesListed' build/studio-host-protocol.log
grep -q $'^BIND\\tprojectRoot\\t' build/studio-host-protocol.log

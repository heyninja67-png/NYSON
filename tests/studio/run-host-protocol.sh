#!/usr/bin/env bash
set -euo pipefail

mkdir -p build
printf 'EVENT\tStudioUiAction\t{"action":"project.open","value":"","number":0}\nEVENT\tProjectDirectorySelected\t{"path":"/projects/demo"}\nQUIT\n' \
  | ./build/nyson eval apps/studio/runner.nys \
  > build/studio-host-protocol.log

cat build/studio-host-protocol.log
grep -q '^NODE' build/studio-host-protocol.log
grep -q '^READY$' build/studio-host-protocol.log
grep -q 'PICK_DIRECTORY' build/studio-host-protocol.log
grep -q 'FS_LIST' build/studio-host-protocol.log

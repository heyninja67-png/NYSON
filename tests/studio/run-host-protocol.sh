#!/usr/bin/env bash
set -euo pipefail

mkdir -p build
printf 'EVENT\tStudioUiAction\t{"action":"project.open","value":"","number":0}\nQUIT\n' \
  | ./build/nyson eval apps/studio/runner.nys \
  > build/studio-host-protocol.log

grep -q '^NODE' build/studio-host-protocol.log
grep -q '^READY
grep -Fq $'PICK_DIRECTORY\tProjectDirectorySelected' build/studio-host-protocol.log
 build/studio-host-protocol.log
grep -Fq $'PICK_DIRECTORY\tProjectDirectorySelected' build/studio-host-protocol.log

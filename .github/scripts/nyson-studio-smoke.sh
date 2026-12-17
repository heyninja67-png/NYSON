#!/usr/bin/env bash
set -euo pipefail

APK="apps/studio/android/app/build/outputs/apk/debug/app-debug.apk"
mkdir -p build

adb install "$APK"
adb shell am start -n org.nyson.studio/.MainActivity
sleep 12

adb logcat -d > build/emulator-logcat.txt
if ! grep -q "NysonHost: Studio ready" build/emulator-logcat.txt; then
  cat build/emulator-logcat.txt
  echo "Nyson Studio did not report READY" >&2
  exit 1
fi

timeout 45s adb shell uiautomator dump /sdcard/nyson-studio-window.xml
adb pull /sdcard/nyson-studio-window.xml build/nyson-studio-window.xml
grep -q "NYSON" build/nyson-studio-window.xml
grep -q "STUDIO" build/nyson-studio-window.xml
grep -q "Abrir pasta" build/nyson-studio-window.xml
grep -q "Salvar" build/nyson-studio-window.xml
echo "Nyson Studio emulator smoke test passed."

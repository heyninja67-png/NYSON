#!/usr/bin/env bash
set -euo pipefail

APK="apps/studio/android/app/build/outputs/apk/debug/app-debug.apk"
mkdir -p build

adb install "$APK"
adb logcat -c
adb shell am force-stop org.nyson.studio || true
adb shell am start -n org.nyson.studio/.MainActivity

# Runtime extraction and compiler startup are allowed to finish asynchronously.
ready=0
for attempt in $(seq 1 90); do
  if adb logcat -d -s NysonHost:I | grep -q "Studio ready"; then
    ready=1
    break
  fi
  # Android truncates Linux process comm names to 15 characters; pidof
  # with the full applicationId falsely reports a live process as absent.
  sleep 1
done

adb logcat -d > build/emulator-logcat.txt
if [ "$ready" -ne 1 ]; then
  adb shell dumpsys activity activities > build/nyson-studio-activity.txt || true
  grep -E "NysonStudio|NysonRuntime|FATAL EXCEPTION|AndroidRuntime|ANR" build/emulator-logcat.txt | tail -n 160 || true
  echo "Nyson Studio did not report READY within 90 seconds" >&2
  exit 1
fi

timeout 45s adb shell uiautomator dump /sdcard/nyson-studio-window.xml
adb pull /sdcard/nyson-studio-window.xml build/nyson-studio-window.xml
grep -q "NYSON" build/nyson-studio-window.xml
grep -q "STUDIO" build/nyson-studio-window.xml
grep -q "Abrir pasta" build/nyson-studio-window.xml
grep -q "Salvar" build/nyson-studio-window.xml
adb logcat -d -s NysonLayout:D | grep -q "workspace"
echo "Nyson Studio emulator smoke test passed."

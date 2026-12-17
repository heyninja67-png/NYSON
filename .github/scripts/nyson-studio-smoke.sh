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

# Exercise the C/NDK NativeActivity and prove it can launch the real Nyson runner.
adb shell am force-stop org.nyson.studio
adb logcat -c
adb shell am start -n org.nyson.studio/android.app.NativeActivity
native_ready=0
for attempt in $(seq 1 90); do
  if adb logcat -d -s NysonNative:I | grep -q "Nyson runtime READY"; then
    native_ready=1
    break
  fi
  sleep 1
done
adb logcat -d > build/native-emulator-logcat.txt
if [ "$native_ready" -ne 1 ]; then
  grep -E "NysonNative|Nyson:|FATAL EXCEPTION|AndroidRuntime" build/native-emulator-logcat.txt | tail -n 160 || true
  echo "C NativeActivity did not start the Nyson runtime" >&2
  exit 1
fi
adb logcat -d -s NysonNative:I | grep -q "Native surface"
echo "Nyson Studio Kotlin and C/NDK host smoke tests passed."

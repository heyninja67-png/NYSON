#!/usr/bin/env bash
set -euo pipefail

APK="apps/studio/android/app/build/outputs/apk/debug/app-debug.apk"
mkdir -p build

# The hosted AOSP test image can leave package verification enabled and time out
# while verifying a freshly-built local APK. Disable only that emulator check.
adb shell settings put global package_verifier_enable 0 || true
adb shell settings put global verifier_verify_adb_installs 0 || true
adb shell settings put global package_verifier_user_consent -1 || true

# Retry once for transient emulator package-manager stalls; preserve real failures.
if ! adb install -r "$APK"; then
  adb wait-for-device
  sleep 5
  adb install -r "$APK"
fi

adb logcat -c
adb shell am force-stop org.nyson.studio || true
adb shell am start -n org.nyson.studio/android.app.NativeActivity

ready=0
for attempt in $(seq 1 90); do
  if adb logcat -d -s NysonNative:I | grep -q "Nyson runtime READY"; then
    ready=1
    break
  fi
  sleep 1
done

adb logcat -d > build/native-emulator-logcat.txt
if [ "$ready" -ne 1 ]; then
  adb shell dumpsys activity activities > build/nyson-studio-activity.txt || true
  grep -E "NysonNative|Nyson:|FATAL EXCEPTION|AndroidRuntime|ANR" build/native-emulator-logcat.txt | tail -n 180 || true
  echo "C NativeActivity did not start the Nyson runner within 90 seconds" >&2
  exit 1
fi

adb logcat -d -s NysonNative:I | grep -q "Native surface"
adb logcat -d -s NysonNative:I | grep -q "Nyson bootstrap runner started"
echo "Nyson NativeActivity installed and launched the Nyson bootstrap runner."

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
failed=0
for attempt in $(seq 1 90); do
  current_log="$(adb logcat -d -s NysonNative:I)"
  if grep -q "Nyson runtime READY" <<<"$current_log"; then
    ready=1
    break
  fi
  if grep -Eq "RUNNER_EXITED|RUNNER_SIGNALED|Nyson runtime: ERROR|CHDIR_FAILED|FATAL EXCEPTION" <<<"$current_log"; then
    failed=1
    break
  fi
  sleep 1
done

adb logcat -d > build/emulator-logcat.txt
if [ "$ready" -ne 1 ]; then
  adb shell dumpsys activity activities > build/nyson-studio-activity.txt || true
  grep -E "NysonNative|Nyson:|FATAL EXCEPTION|AndroidRuntime|ANR" build/emulator-logcat.txt | tail -n 180 || true
  if [ "$failed" -eq 1 ]; then
    echo "Nyson runner exited before sending READY." >&2
  else
    echo "C NativeActivity did not start the Nyson runner within 90 seconds." >&2
  fi
  exit 1
fi

adb logcat -d -s NysonNative:I | grep -q "Native surface"
adb logcat -d -s NysonNative:I | grep -q "Nyson runtime library loaded"
echo "Nyson NativeActivity installed and launched the Nyson bootstrap runner."

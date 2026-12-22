#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

"$ROOT/scripts/build-debug.sh"

if ! command -v adb >/dev/null 2>&1; then
  echo "adb не найден. Добавьте \$ANDROID_HOME/platform-tools в PATH." >&2
  exit 1
fi

adb devices
adb install -r "$ROOT/app/build/outputs/apk/debug/app-debug.apk"
echo "Установлен debug APK. Дальше: Android Studio → Attach Debugger to Android Process → com.cppandroid.app → Dual или Native."

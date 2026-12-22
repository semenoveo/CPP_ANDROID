#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

if [[ -z "${ANDROID_HOME:-}" && -z "${ANDROID_SDK_ROOT:-}" && ! -f "$ROOT/local.properties" ]]; then
  echo "Задайте ANDROID_HOME или создайте local.properties с sdk.dir=..." >&2
  exit 1
fi

./gradlew :app:assembleDebug

APK="$ROOT/app/build/outputs/apk/debug/app-debug.apk"
echo
echo "Debug APK: $APK"
echo "Native symbols: $ROOT/app/build/intermediates/cxx/Debug/"

#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

find_adb() {
  if command -v adb >/dev/null 2>&1; then
    command -v adb
    return
  fi
  local sdk="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
  if [[ -z "$sdk" && -f "$ROOT/local.properties" ]]; then
    sdk="$(sed -n 's/^sdk.dir=//p' "$ROOT/local.properties" | tail -n 1)"
  fi
  if [[ -n "$sdk" && -x "$sdk/platform-tools/adb" ]]; then
    echo "$sdk/platform-tools/adb"
    return
  fi
  echo "adb не найден. Добавьте \$ANDROID_HOME/platform-tools в PATH." >&2
  exit 1
}

./gradlew :app:assembleDebug --no-daemon

APK="$ROOT/app/build/outputs/apk/debug/app-debug.apk"
if [[ ! -f "$APK" ]]; then
  echo "Debug APK не найден: $APK" >&2
  exit 1
fi
if ! unzip -p "$APK" assets/gnss-explorer-build.txt | grep -q "GNSS_EXPLORER_MVP"; then
  echo "Отказ ставить $APK: это не APK GNSS Explorer. Пересоберите :app:assembleDebug." >&2
  exit 1
fi

ADB="$(find_adb)"
"$ADB" devices
# Тот же applicationId, что у стартера: сначала снимаем старый пакет.
"$ADB" uninstall com.cppandroid.app || true
"$ADB" install -r "$APK"
echo "Установлен GNSS Explorer 0.1.1 (2). На экране должны быть GNSS Explorer и кнопка «Начать»."
echo "Если видно Hello from C++, на телефоне всё ещё стоит стартовый APK."

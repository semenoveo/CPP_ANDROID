# CPP_ANDROID

Учебный Android-проект: Kotlin `MainActivity` загружает native-библиотеку `cppandroid` и показывает строку из C++.

Пакет: `com.cppandroid.app`  
JNI: `Java_com_cppandroid_app_MainActivity_nativeMessage`

## Сборка debug APK

Нужны JDK 17+, Android SDK, NDK `27.0.12077973` и CMake `3.22.1`.

```bash
export ANDROID_HOME="$HOME/Android/Sdk"
./scripts/build-debug.sh
```

APK: `app/build/outputs/apk/debug/app-debug.apk`

## Установка debug APK

Windows:

```bat
scripts\install-debug.bat
```

или:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install-debug.ps1
```

Linux/macOS:

```bash
./scripts/install-debug.sh
```

Либо в Android Studio: Gradle → app → Tasks → install → `installDebug`.

## Отладка C++

Живая отладка — в Android Studio на компьютере с телефоном или эмулятором.

Общая конфигурация **Debug app Dual** в этом проекте может не найти APK у модуля `CPP_ANDROID.app`, даже если `:app:assembleDebug` завершился успешно. Надёжный путь:

1. Удалить приложение `CPP Android` с телефона, если оно уже стояло.
2. Поставить debug APK: конфигурация **Install debug**, Gradle `installDebug` или скрипт выше.
3. Запустить приложение на телефоне.
4. **Run → Attach Debugger to Android Process**, процесс `com.cppandroid.app`, тип **Dual** или **Native**.
5. Breakpoint в `app/src/main/cpp/native-lib.cpp`.

Если нужна обычная Android App конфигурация: **Run → Edit Configurations → + → Android App**, модуль `CPP_ANDROID.app`, Debugger Dual. Не используйте старые shared-конфиги Dual/Native, если Studio пишет `APK path is not specified`.

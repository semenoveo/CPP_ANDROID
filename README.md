# CPP_ANDROID

## GNSS Explorer (MVP v0.1)

Инженерный монитор встроенного GNSS-приёмника. Kotlin работает с `LocationManager` и `GnssStatus`, вычислительное ядро — переносимый C++ (`GnssEngine`, агрегация спутников, история C/N₀, проекция Sky Plot). Координаты на экране — системное решение Android, не собственный решатель.

Сборка debug APK: `./scripts/build-debug.sh`  
Host-тесты ядра: `./scripts/run-gnss-core-tests.sh`  
APK: `app/build/outputs/apk/debug/app-debug.apk`

`applicationId` остаётся `com.cppandroid.app`, как у стартера. Если на телефоне уже стоит стартовый APK, запуск иконки или Attach Debugger откроет старый экран `Hello from C++`. Смена ветки сама телефон не обновляет. Не ставьте старый `app-debug.apk` из каталога сборки без пересборки.

Windows PowerShell, из корня репозитория на ветке `cursor/gnss-explorer-mvp-8069`:

```powershell
git checkout cursor/gnss-explorer-mvp-8069
git pull origin cursor/gnss-explorer-mvp-8069
.\gradlew.bat :app:assembleDebug --no-daemon
powershell -ExecutionPolicy Bypass -File scripts\install-debug.ps1
```

Скрипт пересобирает APK, проверяет маркер GNSS Explorer, удаляет `com.cppandroid.app` и ставит новый пакет. На экране должны быть **GNSS Explorer**, строка **Сборка 0.1.1 (2)** и кнопка **Начать**.

Проверка на телефоне: включить геолокацию, выдать точное местоположение, выйти под открытое небо, нажать «Начать», дождаться кадра/Fix, проверить вкладки Обзор / Небо / Спутники / Сигналы, нажать «Остановить». Наличие Fix зависит от устройства и условий. Эмуляторные координаты не доказывают приём спутников.

JNI: `com.cppandroid.app.gnss.NativeGnssBridge`, библиотека `cppandroid`. Кадр `GnssStatus` передаётся одним батчем параллельных массивов.

Ниже сохранены заметки учебного стартера.

---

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

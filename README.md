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

Установка на телефон или локальный эмулятор:

```bash
./scripts/install-debug.sh
```

## Отладка C++

Живая отладка — в Android Studio на компьютере с телефоном или эмулятором.

1. Открыть корень репозитория и дождаться Gradle Sync.
2. Выбрать конфигурацию **Debug app Dual** или **Debug app Native**. Модуль должен быть `CPP_ANDROID.app`, не `CPP_ANDROID.app.main`.
3. **Build → Select Build Variant**: `debug`.
4. Удалить приложение `CPP Android` с телефона, если оно уже стояло.
5. Поставить breakpoint в `app/src/main/cpp/native-lib.cpp`.
6. Нажать Debug.

Подробности: точки входа, JNI и символы описаны в комментариях исходников и в конфигурациях `.run/`.

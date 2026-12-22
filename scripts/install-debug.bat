@echo off
setlocal
cd /d "%~dp0\.."

if not exist "local.properties" if "%ANDROID_HOME%"=="" if "%ANDROID_SDK_ROOT%"=="" (
  echo Create local.properties with sdk.dir=... or set ANDROID_HOME.
  exit /b 1
)

call gradlew.bat :app:installDebug
if errorlevel 1 exit /b 1

echo.
echo Debug APK installed. In Android Studio: Run - Attach Debugger to Android Process
echo Select com.cppandroid.app and debugger type Dual or Native.

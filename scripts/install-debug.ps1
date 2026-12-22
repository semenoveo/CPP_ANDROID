$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

if (-not (Test-Path "local.properties") -and -not $env:ANDROID_HOME -and -not $env:ANDROID_SDK_ROOT) {
    Write-Error "Create local.properties with sdk.dir=... or set ANDROID_HOME."
}

& .\gradlew.bat :app:installDebug
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host ""
Write-Host "Debug APK installed. In Android Studio: Run -> Attach Debugger to Android Process"
Write-Host "Select com.cppandroid.app and debugger type Dual or Native."

$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")

if (-not (Test-Path "local.properties") -and -not $env:ANDROID_HOME -and -not $env:ANDROID_SDK_ROOT) {
    Write-Error "Create local.properties with sdk.dir=... or set ANDROID_HOME."
}

function Find-Adb {
    $candidates = @()
    if ($env:ANDROID_HOME) { $candidates += (Join-Path $env:ANDROID_HOME "platform-tools\adb.exe") }
    if ($env:ANDROID_SDK_ROOT) { $candidates += (Join-Path $env:ANDROID_SDK_ROOT "platform-tools\adb.exe") }
    if (Test-Path "local.properties") {
        $sdkLine = Get-Content "local.properties" | Where-Object { $_ -match "^sdk.dir=" } | Select-Object -First 1
        if ($sdkLine) {
            $sdkDir = $sdkLine.Substring(8).Replace("\\", "\").Replace("\:", ":")
            $candidates += (Join-Path $sdkDir "platform-tools\adb.exe")
        }
    }
    $cmd = Get-Command adb -ErrorAction SilentlyContinue
    if ($cmd) { $candidates += $cmd.Source }
    foreach ($path in $candidates) {
        if ($path -and (Test-Path $path)) { return $path }
    }
    throw "adb not found. Add Android SDK platform-tools to PATH."
}

function Assert-GnssApk([string]$apkPath) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [System.IO.Compression.ZipFile]::OpenRead((Resolve-Path $apkPath))
    try {
        $entry = $zip.GetEntry("assets/gnss-explorer-build.txt")
        if (-not $entry) {
            throw "Refusing to install $apkPath because it is not the GNSS Explorer APK. Rebuild with :app:assembleDebug."
        }
        $reader = New-Object System.IO.StreamReader($entry.Open())
        try {
            $marker = $reader.ReadToEnd()
        } finally {
            $reader.Dispose()
        }
        if ($marker -notmatch "GNSS_EXPLORER_MVP") {
            throw "Refusing to install $apkPath because the GNSS Explorer marker is missing."
        }
    } finally {
        $zip.Dispose()
    }
}

& .\gradlew.bat :app:assembleDebug --no-daemon
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

$apk = "app\build\outputs\apk\debug\app-debug.apk"
if (-not (Test-Path $apk)) {
    throw "Debug APK not found: $apk"
}
Assert-GnssApk $apk

$adb = Find-Adb
& $adb devices
# Same applicationId as the starter, so replace the old package instead of launching it.
& $adb uninstall com.cppandroid.app | Out-Host
& $adb install -r $apk
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

Write-Host ""
Write-Host "Installed GNSS Explorer 0.1.1 (2). The screen must show GNSS Explorer and the Start button."
Write-Host "If the phone still shows Hello from C++, the starter APK is still installed."
Write-Host "Then in Android Studio: Run -> Attach Debugger to Android Process, com.cppandroid.app, Dual or Native."

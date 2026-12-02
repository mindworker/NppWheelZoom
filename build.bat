@echo off
rem Baut WheelZoom.dll und packt die Release-ZIPs nach dist\
rem   build.bat              -> x64, x86, arm64 (arm64 wird uebersprungen, wenn die Tools fehlen)
rem   build.bat x64 arm64    -> nur die angegebenen Architekturen
setlocal enabledelayedexpansion
cd /d "%~dp0"
set VERSION=1.0.5

set VSDIR=
set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSDIR=%%I
)
if not defined VSDIR set VSDIR=C:\Program Files\Microsoft Visual Studio\2022\Community
set VCVARS=%VSDIR%\VC\Auxiliary\Build\vcvarsall.bat
if not exist "%VCVARS%" (
    echo vcvarsall.bat nicht gefunden: %VCVARS%
    exit /b 1
)

set ARCHS=%*
set STRICT=1
if "%ARCHS%"=="" (
    set ARCHS=x64 x86 arm64
    set STRICT=0
)

if exist build rmdir /s /q build
if exist dist rmdir /s /q dist
mkdir dist

for %%A in (%ARCHS%) do (
    mkdir build\%%A
    call :build %%A
    if errorlevel 1 (
        set SKIP=0
        if /i "%%A"=="arm64" if "!STRICT!"=="0" set SKIP=1
        if "!SKIP!"=="0" exit /b 1
        echo WARNUNG: arm64 uebersprungen - ARM64-Build-Tools fehlen in Visual Studio.
    ) else (
        powershell -NoProfile -Command "Compress-Archive -Path 'build\%%A\WheelZoom.dll' -DestinationPath 'dist\WheelZoom_%VERSION%_%%A.zip' -Force" || exit /b 1
        echo OK: dist\WheelZoom_%VERSION%_%%A.zip
    )
)
exit /b 0

:build
setlocal
set VCARCH=%1
if /i "%1"=="arm64" set VCARCH=x64_arm64
call "%VCVARS%" %VCARCH% >nul 2>&1 || exit /b 1
where cl >nul 2>&1 || exit /b 1
rc /nologo /c65001 /fo build\%1\WheelZoom.res WheelZoom.rc || exit /b 1
cl /nologo /O2 /EHsc /MT /utf-8 /DUNICODE /D_UNICODE /LD WheelZoom.cpp build\%1\WheelZoom.res /Fo:build\%1\ /Fe:build\%1\WheelZoom.dll user32.lib comctl32.lib shell32.lib || exit /b 1
endlocal
exit /b 0

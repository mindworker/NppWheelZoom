@echo off
rem Baut WheelZoom.dll fuer x64 und x86 und packt die Release-ZIPs nach dist\
setlocal
cd /d "%~dp0"
set VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat
if exist build rmdir /s /q build
if exist dist rmdir /s /q dist
mkdir dist

for %%A in (x64 x86) do (
    mkdir build\%%A
    call :build %%A || exit /b 1
    powershell -NoProfile -Command "Compress-Archive -Path 'build\%%A\WheelZoom.dll' -DestinationPath 'dist\WheelZoom_1.0.5_%%A.zip' -Force" || exit /b 1
)
exit /b 0

:build
setlocal
call "%VCVARS%" %1 >nul 2>&1
rc /nologo /c65001 /fo build\%1\WheelZoom.res WheelZoom.rc || exit /b 1
cl /nologo /O2 /EHsc /MT /utf-8 /DUNICODE /D_UNICODE /LD WheelZoom.cpp build\%1\WheelZoom.res /Fo:build\%1\ /Fe:build\%1\WheelZoom.dll || exit /b 1
endlocal
exit /b 0

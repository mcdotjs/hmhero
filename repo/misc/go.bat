@echo off
rem Builds and runs the game. Works from any directory.

call "%~dp0shell.bat" || exit /b 1

set "EXE=%~dp0..\..\build\win32_handmade.exe"

rem Remove the old exe so a failed build can't launch a stale one
if exist "%EXE%" del "%EXE%" 2>nul
if exist "%EXE%" (
    echo Can't replace win32_handmade.exe - is the game still running?
    exit /b 1
)

rem build.bat uses paths relative to code\, so it has to run from there
pushd "%~dp0..\code"
call "%~dp0..\code\build.bat"
popd

if not exist "%EXE%" (
    echo Build failed
    exit /b 1
)

start "" "%EXE%"

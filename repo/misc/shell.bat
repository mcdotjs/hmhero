@echo off
rem Sets up the MSVC x64 compiler for this console and puts misc\ on PATH.
rem Safe to call repeatedly - setup only happens once per console.

if defined HANDMADE_SHELL exit /b 0

where cl >nul 2>nul && goto :misc_path

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSINSTALL="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSINSTALL=%%i"
if not defined VSINSTALL (
    echo Visual Studio not found
    exit /b 1
)

rem vcvarsall.bat expects vswhere.exe on PATH, otherwise it prints an error
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%VSINSTALL%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul
where cl >nul 2>nul || (
    echo vcvarsall.bat failed - cl.exe still not on PATH
    exit /b 1
)

:misc_path
set "PATH=%~dp0;%PATH%"
set "HANDMADE_SHELL=1"
exit /b 0

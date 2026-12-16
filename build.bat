@echo off
rem Builds VI-Presence.dll. Set VODKA_DIR to your VODKA folder to also install it into VODKA_DIR\mods.
rem   example:  set VODKA_DIR=C:\Games\VODKA  then  build.bat
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo Visual Studio C++ build tools not found & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
rem /MT links the C++ runtime in, so the DLL works on PCs without the VC++ redistributable
cl /nologo /O2 /MT /EHsc /std:c++17 /LD VI-Presence.cpp /link /OUT:VI-Presence.dll kernel32.lib || exit /b 1
del VI-Presence.obj VI-Presence.exp VI-Presence.lib 2>nul
if defined VODKA_DIR copy /y VI-Presence.dll "%VODKA_DIR%\mods\" >nul && echo Installed to %VODKA_DIR%\mods

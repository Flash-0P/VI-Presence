@echo off
rem Builds VI-Presence.dll and copies it into VODKA's mods folder.
cd /d "%~dp0"
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
rem /MT links the C++ runtime in, so the DLL works on PCs without the VC++ redistributable
cl /nologo /O2 /MT /EHsc /std:c++17 /LD VI-Presence.cpp /link /OUT:VI-Presence.dll kernel32.lib || exit /b 1
del VI-Presence.obj VI-Presence.exp VI-Presence.lib 2>nul
copy /y VI-Presence.dll "C:\Users\brian\Desktop\VODKA\mods\" >nul && echo Installed to VODKA\mods

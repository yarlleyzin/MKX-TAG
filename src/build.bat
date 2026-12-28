@echo off
rem Compila MKXTag.asi (Release x64). Nao instala nada e nao toca na pasta do jogo.
setlocal
cd /d "%~dp0"
if not defined VCVARS set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
call "%VCVARS%" >nul || exit /b 1
if not exist ..\cache\obj mkdir ..\cache\obj
start /low /wait /b cl /nologo /utf-8 /std:c++17 /O2 /MT /W4 /WX /GS /EHsc /DNDEBUG /D_CRT_SECURE_NO_WARNINGS /LD main.cpp support.cpp tag.cpp select.cpp menu.cpp hud_native.cpp ui_view.cpp ui_gfx.cpp perf.cpp ^
 /Fo..\cache\obj\ /Fe..\dist\MKXTag.asi ^
 /link /RELEASE /DYNAMICBASE /HIGHENTROPYVA /NXCOMPAT /OPT:REF /OPT:ICF /INCREMENTAL:NO /IMPLIB:..\cache\obj\MKXTag.lib bcrypt.lib user32.lib gdi32.lib dxguid.lib
exit /b %errorlevel%

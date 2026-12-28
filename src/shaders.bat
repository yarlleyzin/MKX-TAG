@echo off
rem Gera ui_vs.inc e ui_ps.inc a partir de ui.hlsl (so e preciso se o shader mudar).
cd /d "%~dp0"
if not defined FXC set "FXC=%ProgramFiles(x86)%\Windows Kits\10\bin\10.0.26100.0\x64\fxc.exe"
"%FXC%" /nologo /O3 /T vs_4_0 /E vs /Vn ui_vs /Fh ui_vs.inc ui.hlsl || exit /b 1
"%FXC%" /nologo /O3 /T ps_4_0 /E ps /Vn ui_ps /Fh ui_ps.inc ui.hlsl || exit /b 1

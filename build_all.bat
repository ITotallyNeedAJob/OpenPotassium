@echo off
rem Link coverage for the DrawingAPI surface. drawing_link.cpp instantiates and
rem destroys every concrete type, so each vtable slot has to resolve -- this is
rem the check the header banner says the tree never had. Before this was fixed,
rem the file built six unrelated units and ended in a findstr piped into find,
rem which resolved to Git's find.exe and walked the whole filesystem.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "%~dp0"
where cl >nul 2>&1 || (echo Cannot find cl.exe - vcvars64 failed & exit /b 1)

if not exist build\linktest mkdir build\linktest

cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD /Iinclude ^
  tools\selftest\drawing_link.cpp src\render\drawing.cpp ^
  /Fe:build\drawing_link.exe /Fo:build\linktest\ ^
  d3d11.lib d3dcompiler.lib dxgi.lib dxguid.lib user32.lib
echo BUILD=%ERRORLEVEL%
if errorlevel 1 exit /b 1

build\drawing_link.exe
echo RUN=%ERRORLEVEL%
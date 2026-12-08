@echo off
rem Builds build\potassium_core.lib from the eight units that link.
rem
rem This is the largest artifact the tree can currently produce. It is a static
rem library, not a DLL: src\net\comms.cpp and src\net\socket.cpp are excluded
rem because they need libcurl and ixwebsocket bodies, and Drawing.h's 43 methods
rem have no definitions anywhere, so nothing that instantiates them can link.
rem
rem See docs/verification.md for the full matrix.
rem
rem Run build_units.bat first -- this consumes build\units\*.obj.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\admin\Downloads\potass\potassium-src

set OBJS=build\units\registry.obj build\units\guard.obj build\units\session.obj build\units\platform.obj build\units\input.obj build\units\hwid.obj build\units\bootstrap.obj build\units\drawing.obj

if not exist build\units\registry.obj (
  echo Missing objects. Run build_units.bat first.
  exit /b 1
)

if exist build\potassium_core.lib del build\potassium_core.lib
lib /nologo /OUT:build\potassium_core.lib %OBJS%
echo LIB=%ERRORLEVEL%

for %%f in (build\potassium_core.lib) do echo %%f  %%~zf bytes

@echo off
rem Compiles one unit without linking, for a fast syntax and warning pass.
rem   build_check.bat src\render\drawing.cpp
rem Defaults to registry.cpp. Under /W4 /permissive- a warning here is a
rem warning, not a suggestion -- build_units.bat runs the same flags.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d "%~dp0"
where cl >nul 2>&1 || (echo Cannot find cl.exe - vcvars64 failed & exit /b 1)

set UNIT=%1
if "%UNIT%"=="" set UNIT=src\executor\registry.cpp
set LUAU=third_party\luau
set INC=/Iinclude /Ithird_party\include /Ithird_party\curl\include /Ithird_party\ixwebsocket /I%LUAU%\VM\include /I%LUAU%\Common\include /I%LUAU%\Ast\include /I%LUAU%\Compiler\include /I%LUAU%\Bytecode\include /I%LUAU%\Config\include
if not exist build\check mkdir build\check

echo checking %UNIT%
cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD /c %INC% %UNIT% /Fo:build\check\
echo CHECK=%ERRORLEVEL%
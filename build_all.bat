setlocal enabledelayedexpansion
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\admin\Downloads\potass\potassium-src
set LUAU=third_party\luau
set INC=/Iinclude /Ithird_party\include /I%LUAU%\VM\include /I%LUAU%\Common\include /I%LUAU%\Ast\include /I%LUAU%\Compiler\include /I%LUAU%\Bytecode\include /I%LUAU%\Config\include
if not exist build\unit mkdir build\unit
set FAIL=
for %%f in (src\win\hwid.cpp src\win\bootstrap.cpp src\net\comms.cpp src\net\socket.cpp src\render\drawing.cpp src\executor\registry.cpp) do (
  cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD /c %INC% /Fo:build\unit\ %%f >> build\unit.log 2>&1
  if errorlevel 1 ( echo FAIL %%f & set FAIL=1 )
)
if defined FAIL (echo UNIT=FAIL) else (echo UNIT=ALL-OK)
findstr /C:"warning" build\unit.log | find /c /v ""
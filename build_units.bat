@echo off
rem Compiles every reconstructed unit under the strict flags, one at a time, so a
rem failure names the file instead of the batch.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\admin\Downloads\potass\potassium-src
set LUAU=third_party\luau
set INC=/Iinclude /Ithird_party\include /I%LUAU%\VM\include /I%LUAU%\Common\include /I%LUAU%\Ast\include /I%LUAU%\Compiler\include /I%LUAU%\Bytecode\include /I%LUAU%\Config\include
set FLAGS=/nologo /std:c++20 /W4 /permissive- /EHsc /MD /c
set OUT=build\units

if not exist %OUT% mkdir %OUT%

for %%f in (
  src\win\hwid.cpp
  src\win\bootstrap.cpp
  src\win\platform.cpp
  src\win\input.cpp
  src\net\comms.cpp
  src\net\socket.cpp
  src\render\drawing.cpp
  src\crypto\session.cpp
  src\executor\guard.cpp
  src\executor\registry.cpp
  src\win\attach.cpp
) do (
  cl %FLAGS% %INC% %%f /Fo:%OUT%\ >nul 2>&1
  if errorlevel 1 (
    echo FAIL  %%f
    cl %FLAGS% %INC% %%f /Fo:%OUT%\
  ) else (
    echo OK    %%f
  )
)
echo DONE

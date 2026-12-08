setlocal enabledelayedexpansion
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\admin\Downloads\potass\potassium-src
set LUAU=third_party\luau
set INC=/I%LUAU%\VM\include /I%LUAU%\Common\include /I%LUAU%\Ast\include /I%LUAU%\Compiler\include /I%LUAU%\Bytecode\include /I%LUAU%\Config\include
if exist build\probe2 rmdir /s /q build\probe2
mkdir build\probe2
cl /nologo /std:c++20 /O2 /EHsc /MD %INC% /Fo:build\probe2\ /c %LUAU%\VM\src\*.cpp %LUAU%\Common\src\StringUtils.cpp %LUAU%\Common\src\TimeTrace.cpp > build\probe2.log 2>&1
echo VM=%ERRORLEVEL%
cl /nologo /std:c++20 /O2 /EHsc /MD %INC% tools\probe.cpp /Fe:build\probe2.exe /Fo:build\probe2\ build\probe2\*.obj >> build\probe2.log 2>&1
echo LINK=%ERRORLEVEL%
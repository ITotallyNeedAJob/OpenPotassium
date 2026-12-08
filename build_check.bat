@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\admin\Downloads\potass\potassium-src
cl /nologo /std:c++20 /W4 /permissive- /EHsc /c /Iinclude /Ithird_party\luau\VM\include /Ithird_party\luau\Common\include src\executor\registry.cpp /Fo:build\ 2>&1
echo DONE
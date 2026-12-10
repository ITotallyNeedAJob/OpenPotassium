@echo off
rem Builds the selftest: Luau's bytecode/common objects, then the eight units that
rem can link, then the harness. See docs/verification.md for why comms.cpp and
rem socket.cpp are not in this list.
rem
rem Import libraries, and why each is here:
rem   user32       clipboard, MessageBox
rem   shell32      ShellExecuteA          (NOT user32)
rem   advapi32     CryptAcquireContext / CryptImportKey / CryptEncrypt
rem                (NOT crypt32 -- that one is certificates only)
rem   ole32        CoTaskMemFree, via SHGetKnownFolderPath
rem   d3d11        ID3D11VertexShader and friends
rem   d3dcompiler  D3DCompile, D3DReflect
rem   dxgi         IDXGI* interfaces
rem   dxguid       IID_ID3D11ShaderReflection -- one GUID; without it drawing.cpp
rem                fails to link with a single unresolved external
rem   psapi        K32GetModuleInformation
rem
rem If your toolchain lives under a path with spaces, pass these as full quoted
rem paths: PowerShell drops "C:\Program Files (x86)\..." from an argument array
rem without an error, and the link then reports unresolved __imp_ symbols that
rem look like a missing library rather than a quoting bug.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\admin\Downloads\potass\potassium-src
set LUAU=third_party\luau
set INC=/Iinclude /Ithird_party\include /I%LUAU%\VM\include /I%LUAU%\Common\include /I%LUAU%\Ast\include /I%LUAU%\Compiler\include /I%LUAU%\Bytecode\include /I%LUAU%\Config\include

if not exist build\selftest mkdir build\selftest
if not exist build\selftest\vm mkdir build\selftest\vm

rem The executor units call into the Luau VM (lua_close, lua_newthread, the
rem whole lua_* surface), so the VM objects have to be on the link line. They
rem go in their own directory: StringUtils is in both trees and one flat object
rem directory produces LNK2005 against a file that appears once in the source.
rem Ast and Compiler come along too: luau_compile lives in Compiler, and the
rem bytecode builder references FFlag values that Ast defines.
cl /nologo /std:c++20 /O2 /MD /EHsc /c %INC% /Fo:build\selftest\vm\ %LUAU%\VM\src\*.cpp %LUAU%\Ast\src\*.cpp %LUAU%\Compiler\src\*.cpp >> build\compiler.log 2>&1
echo VM=%ERRORLEVEL%

cl /nologo /std:c++20 /O2 /MD /EHsc /c %INC% /Fo:build\selftest\ %LUAU%\Bytecode\src\BytecodeBuilder.cpp %LUAU%\Bytecode\src\BytecodeDump.cpp %LUAU%\Bytecode\src\Sccp.cpp >> build\compiler.log 2>&1
echo BYTECODE=%ERRORLEVEL%

cl /nologo /std:c++20 /O2 /MD /EHsc /c %INC% /Fo:build\selftest\ %LUAU%\Common\src\StringUtils.cpp %LUAU%\Common\src\TimeTrace.cpp >> build\compiler.log 2>&1
echo COMMON=%ERRORLEVEL%

cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD %INC% src\executor\registry.cpp src\executor\autoexec.cpp src\executor\guard.cpp src\game\walker.cpp src\game\api.cpp src\win\platform.cpp src\win\input.cpp src\win\hwid.cpp src\win\bootstrap.cpp src\win\attach.cpp src\render\drawing.cpp src\render\frame.cpp src\render\atlas.cpp src\render\hook.cpp src\crypto\session.cpp tools\selftest\main.cpp /Fo:build\selftest\ /Fe:build\selftest.exe build\selftest\*.obj build\selftest\vm\*.obj user32.lib shell32.lib advapi32.lib ole32.lib d3d11.lib d3dcompiler.lib dxgi.lib dxguid.lib windowscodecs.lib gdi32.lib psapi.lib > build\link.log 2>&1
echo LINK=%ERRORLEVEL%

@echo off
rem Builds build\Potassium.dll from the thirteen payload units plus Luau.
rem
rem Self-contained: it compiles Luau into its own object directory, so it does
rem not depend on a previous build_selftest.bat run. The previous version did,
rem and the check it used (build\selftest\VM.obj) matched a filename that no
rem longer exists, so a clean checkout could not build the DLL at all.
rem
rem Object directories are kept separate -- build\dll for the reconstructed
rem units, build\luau for the vendored VM. Linking them as one wildcard tree
rem puts two copies of guard/input/platform/registry/session on the command
rem line and the linker stops with LNK2005.
rem
rem Two defines matter and both are easy to miss:
rem   CURL_STATICLIB   without it the curl headers declare __declspec(dllimport)
rem                    and the link fails with unresolved __imp_curl_* even
rem                    though libcurl.lib is right there on the command line.
rem   CURL_USE_SCHANNEL is a curl build option, not a define here.
rem
rem Import libraries, and the ones that are not where you would guess:
rem   crypt32    schannel's CertOpenStore / CertFindCertificateInStore
rem   advapi32   CryptAcquireContext / CryptImportKey / CryptEncrypt
rem   bcrypt     BCryptGenRandom / BCryptOpenAlgorithmProvider (curl RNG + SHA-256)
rem   secur32    InitSecurityInterfaceA
rem   iphlpapi   if_nametoindex
rem   dxguid     IID_ID3D11ShaderReflection -- one GUID drawing.cpp needs
rem
rem ixwebsocket links WITHOUT TLS: the vendored copy was built USE_TLS=OFF
rem because its backends are OpenSSL or mbedTLS and neither is vendored. The
rem DLL links and loads; wss:// fails at runtime, ws:// works. comms.cpp is
rem unaffected -- libcurl was built with schannel and handles its own TLS.
setlocal
set ROOT=%~dp0
cd /d "%ROOT%"

rem vcvars shells out to reg.exe; under a restricted token it can fail quietly,.
rem in which case cl is simply not on PATH and every step below returns 9009.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
where cl >nul 2>&1 || (echo Cannot find cl.exe - vcvars64 failed & exit /b 1)

set LUAU=third_party\luau
set INC=/Iinclude /Ithird_party\include /Ithird_party\curl\include /Ithird_party\ixwebsocket /I%LUAU%\VM\include /I%LUAU%\Common\include /I%LUAU%\Ast\include /I%LUAU%\Compiler\include /I%LUAU%\Bytecode\include /I%LUAU%\Config\include
set OUT=build\dll
set LUAU_OUT=build\luau
if not exist %OUT% mkdir %OUT%
if not exist %LUAU_OUT% mkdir %LUAU_OUT%

rem Stale objects are how this build fails in the most confusing way. An older
rem script put Luau objects next to the units, so build\dll\*.obj and
rem build\luau\*.obj both held StringUtils.obj and the linker reported LNK2005
rem against a file that looks like it appears exactly once in the source tree.
del /q %OUT%\*.obj 2>nul
del /q %LUAU_OUT%\*.obj 2>nul

if not exist third_party\curl\build-win\lib\libcurl.lib (
  echo Missing libcurl. Run build_deps.bat first.
  exit /b 1
)
if not exist third_party\ixwebsocket\build-win\ixwebsocket.lib (
  echo Missing ixwebsocket. Run build_deps.bat first.
  exit /b 1
)

rem comms.cpp alone: CURL_STATICLIB must not leak onto units that never see curl.
cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD /DCURL_STATICLIB %INC% /c src\net\comms.cpp /Fo:%OUT%\comms.obj >> build\dll.log 2>&1
echo COMMS=%ERRORLEVEL%

cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD %INC% /c ^
  src\executor\registry.cpp src\executor\autoexec.cpp src\executor\guard.cpp src\game\walker.cpp src\game\api.cpp ^
  src\win\platform.cpp src\win\input.cpp src\win\hwid.cpp src\win\bootstrap.cpp ^
  src\render\drawing.cpp src\render\frame.cpp src\render\atlas.cpp src\render\hook.cpp src\crypto\session.cpp src\net\socket.cpp ^
  /Fo:%OUT%\ >> build\dll.log 2>&1
echo UNITS=%ERRORLEVEL%

rem Luau: VM plus Common for execution, AST and Compiler for loadstring.
rem registry.cpp calls luau_compile, which lives in the Compiler tree and
rem parses through Ast -- linking VM alone leaves it unresolved.
cl /nologo /std:c++20 /O2 /MD /EHsc /c %INC% /Fo:%LUAU_OUT%\ ^
  %LUAU%\VM\src\*.cpp %LUAU%\Common\src\*.cpp %LUAU%\Ast\src\*.cpp %LUAU%\Compiler\src\*.cpp %LUAU%\Bytecode\src\*.cpp %LUAU%\Config\src\*.cpp >> build\dll.log 2>&1
echo LUAU=%ERRORLEVEL%

del /q build\Potassium.dll 2>nul
link /nologo /DLL /OUT:build\Potassium.dll /IMPLIB:build\Potassium.lib ^
  %OUT%\*.obj %LUAU_OUT%\*.obj ^
  third_party\curl\build-win\lib\libcurl.lib ^
  third_party\ixwebsocket\build-win\ixwebsocket.lib ^
  user32.lib shell32.lib advapi32.lib ole32.lib psapi.lib ws2_32.lib ^
  crypt32.lib bcrypt.lib secur32.lib iphlpapi.lib normaliz.lib wldap32.lib ^
  d3d11.lib d3dcompiler.lib dxgi.lib dxguid.lib windowscodecs.lib gdi32.lib >> build\dll.log 2>&1
echo DLL=%ERRORLEVEL%

if exist build\Potassium.dll (
  for %%A in (build\Potassium.dll) do echo SIZE=%%~zA
) else (
  echo SIZE=missing -- see build\dll.log
)
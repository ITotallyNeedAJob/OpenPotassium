@echo off
rem Builds build\Potassium.dll from all ten reconstructed units.
rem
rem Prerequisites, in order:
rem   build_deps.bat    third_party\curl and third_party\ixwebsocket
rem   (this script)      compiles the units, then links
rem
rem Two defines matter and both are easy to miss:
rem   CURL_STATICLIB   without it the curl headers declare __declspec(dllimport)
rem                    and the link fails with unresolved __imp_curl_* even
rem                    though libcurl.lib is right there on the command line.
rem   CURL_USE_SCHANNEL is a curl build option, not a define here -- noted so
rem                    nobody goes looking for it in this file.
rem
rem Import libraries, and the three that are not where you would guess:
rem   crypt32    schannel's CertOpenStore / CertFindCertificateInStore
rem   advapi32   CryptAcquireContext / CryptImportKey / CryptEncrypt
rem   bcrypt     BCryptGenRandom / BCryptOpenAlgorithmProvider (curl's RNG + SHA-256)
rem   secur32    InitSecurityInterfaceA
rem   iphlpapi   if_nametoindex
rem
rem ixwebsocket is linked WITHOUT TLS: the vendored copy was built with
rem USE_TLS=OFF because its backends are OpenSSL or mbedTLS and neither is
rem vendored. The DLL links and loads; wss:// would fail at runtime, ws:// works.
rem comms.cpp is unaffected -- libcurl was built with schannel and handles its
rem own TLS.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cd /d C:\Users\admin\Downloads\potass\potassium-src
set LUAU=third_party\luau
set INC=/Iinclude /Ithird_party\include /Ithird_party\curl\include /Ithird_party\ixwebsocket /I%LUAU%\VM\include /I%LUAU%\Common\include /I%LUAU%\Ast\include /I%LUAU%\Compiler\include /I%LUAU%\Bytecode\include /I%LUAU%\Config\include
set OUT=build\dll
if not exist %OUT% mkdir %OUT%

if not exist third_party\curl\build-win\lib\libcurl.lib (
  echo Missing libcurl. Run build_deps.bat first.
  exit /b 1
)

rem comms.cpp alone: CURL_STATICLIB must not leak onto units that never see curl.
cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD /DCURL_STATICLIB %INC% /c src\net\comms.cpp /Fo:%OUT%\comms.obj >> build\dll.log 2>&1
echo COMMS=%ERRORLEVEL%

cl /nologo /std:c++20 /W4 /permissive- /EHsc /MD %INC% /c ^
  src\executor\registry.cpp src\executor\guard.cpp ^
  src\win\platform.cpp src\win\input.cpp src\win\hwid.cpp src\win\bootstrap.cpp ^
  src\render\drawing.cpp src\crypto\session.cpp src\net\socket.cpp ^
  /Fo:%OUT%\ >> build\dll.log 2>&1
echo UNITS=%ERRORLEVEL%

rem Luau: the VM, compiler, bytecode and common sources, plus the AST.
cl /nologo /std:c++20 /O2 /MD /EHsc /c %INC% /Fo:%OUT%\ ^
  %LUAU%\Bytecode\src\BytecodeBuilder.cpp %LUAU%\Bytecode\src\BytecodeDump.cpp %LUAU%\Bytecode\src\Sccp.cpp ^
  %LUAU%\Common\src\StringUtils.cpp %LUAU%\Common\src\TimeTrace.cpp >> build\dll.log 2>&1
echo LUAU_EXTRA=%ERRORLEVEL%

rem The rest of Luau's objects are reused from the selftest build tree. If that
rem tree is absent, build_selftest.bat produces it.
if not exist build\selftest\VM.obj (
  echo Missing Luau objects. Run build_selftest.bat once first.
  exit /b 1
)

link /nologo /DLL /OUT:build\Potassium.dll /IMPLIB:build\Potassium.lib ^
  %OUT%\*.obj build\selftest\VM.obj build\selftest\*.obj ^
  third_party\curl\build-win\lib\libcurl.lib ^
  third_party\ixwebsocket\build-win\ixwebsocket.lib ^
  user32.lib shell32.lib advapi32.lib ole32.lib psapi.lib ws2_32.lib ^
  crypt32.lib bcrypt.lib secur32.lib iphlpapi.lib normaliz.lib wldap32.lib ^
  d3d11.lib d3dcompiler.lib dxgi.lib dxguid.lib >> build\dll.log 2>&1
echo DLL=%ERRORLEVEL%

if exist build\Potassium.dll for %%f in (build\Potassium.dll) do echo %%f  %%~zf bytes

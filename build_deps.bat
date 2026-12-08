@echo off
rem Builds the two vendored dependencies into static libraries.
rem
rem   third_party\curl\build-win\lib\libcurl.lib
rem   third_party\ixwebsocket\build-win\ixwebsocket.lib
rem
rem The dependency trees are git clones, not vendored copies, and .gitignore
rem keeps them out of this repository. This script clones them if they are
rem missing, so a fresh checkout works with no manual setup.
rem
rem If you need to match the shipped DLL exactly, check out the tag whose version
rem string appears in .rdata -- libcurl 8.13.0-DEV and mbedTLS 3.6.2 per
rem docs/module-map.md -- before building. HEAD is 8.24.0-DEV and will differ.
rem
rem Ninja, not the Visual Studio generator: the VS generator queries the
rem registry to discover toolchains, which fails in restricted environments and
rem is slower anyway.
rem
rem rc.exe and mt.exe live in the SDK bin, NOT next to cl.exe. Without them the
rem compiler check fails with "RC Pass 1 ... no such file or directory", which
rem reads like a broken toolchain rather than a PATH problem.
setlocal

set ROOT=%~dp0
cd /d "%ROOT%"

echo === dependencies ===
if not exist third_party\curl\.git (
  echo cloning curl...
  git clone --depth 1 https://github.com/curl/curl third_party\curl
  if errorlevel 1 exit /b 1
)
if not exist third_party\ixwebsocket\.git (
  echo cloning ixwebsocket...
  git clone --depth 1 https://github.com/machinezone/IXWebSocket third_party\ixwebsocket
  if errorlevel 1 exit /b 1
)
if not exist third_party\luau\.git (
  echo cloning luau...
  git clone --depth 1 https://github.com/luau-lang/luau third_party\luau
  if errorlevel 1 exit /b 1
)

set VSDIR=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools
for /f "delims=" %%d in ('dir /b /ad /o-n "%VSDIR%\VC\Tools\MSVC"') do (
  set MSVC=%VSDIR%\VC\Tools\MSVC\%%d
  goto :found
)
:found
for /f "delims=" %%d in ('dir /b /ad /o-n "C:\Program Files (x86)\Windows Kits\10\Include"') do (
  set SDKDIR=C:\Program Files (x86)\Windows Kits\10\Include\%%d
  set SDKLIB=C:\Program Files (x86)\Windows Kits\10\Lib\%%d
  set SDKBIN=C:\Program Files (x86)\Windows Kits\10\bin\%%d\x64
  goto :found2
)
:found2

set PATH=%MSVC%\bin\Hostx64\x64;%SDKBIN%;%PATH%
set INCLUDE=%MSVC%\include;%SDKDIR%\ucrt;%SDKDIR%\um;%SDKDIR%\shared;%SDKDIR%\winrt;%SDKDIR%\cppwinrt
set LIB=%MSVC%\lib\x64;%SDKLIB%\ucrt\x64;%SDKLIB%\um\x64

cd /d C:\Users\admin\Downloads\potass\potassium-src

echo === curl (schannel, no zlib) ===
pushd third_party\curl
if exist build-win rmdir /s /q build-win
cmake -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl ^
  -DCURL_USE_SCHANNEL=ON -DCURL_ZLIB=OFF -DBUILD_SHARED_LIBS=OFF ^
  -DBUILD_CURL_EXE=OFF -DBUILD_TESTING=OFF ^
  -DCURL_USE_LIBPSL=OFF -DUSE_LIBIDN2=OFF ^
  -DCURL_DISABLE_LDAP=ON -DCURL_BROTLI=OFF -DCURL_ZSTD=OFF -DUSE_NGHTTP2=OFF
if errorlevel 1 (popd & exit /b 1)
cmake --build build-win --parallel
if errorlevel 1 (popd & exit /b 1)
popd

echo === ixwebsocket (no TLS) ===
pushd third_party\ixwebsocket
if exist build-win rmdir /s /q build-win
cmake -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl ^
  -DUSE_TLS=OFF -DUSE_ZLIB=OFF -DBUILD_TESTING=OFF -DUSE_TEST=OFF
if errorlevel 1 (popd & exit /b 1)
cmake --build build-win --parallel
if errorlevel 1 (popd & exit /b 1)
popd

echo === done ===
for %%f in (third_party\curl\build-win\lib\libcurl.lib third_party\ixwebsocket\build-win\ixwebsocket.lib) do (
  echo %%f  %%~zf bytes
)
endlocal

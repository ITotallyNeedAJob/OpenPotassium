cmake_minimum_required(VERSION 3.20)
project(potassium_stub LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W4 /permissive- /EHsc)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

add_executable(potassium_stub
  src/main.cpp
  src/loader.cpp
  src/export_resolver.cpp
  src/anti_debug.cpp
)

target_include_directories(potassium_stub PRIVATE src)
target_link_libraries(potassium_stub PRIVATE psapi)

# Roll the obfuscator's section names back to something readable. The original
# ships .Ht: / .I%: / .U[: because the packer rewrote the section table after
# linking; none of those names are load-bearing.
if(MSVC)
  target_link_options(potassium_stub PRIVATE /SUBSYSTEM:CONSOLE)
  if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    target_link_options(potassium_stub PRIVATE /OPT:REF /OPT:ICF)
  endif()
endif()
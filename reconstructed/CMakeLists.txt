cmake_minimum_required(VERSION 3.20)
project(potassium_stub LANGUAGES CXX)

# The stub embeds its payload rather than linking it: tools/make_payload.py
# turns the DLL into a ciphertext array, and the loader maps that array itself.
# Point this at the payload you want embedded.
set(POTASSIUM_PAYLOAD "" CACHE FILEPATH "Payload DLL to embed")
if(NOT POTASSIUM_PAYLOAD)
  message(FATAL_ERROR "Pass -DPOTASSIUM_PAYLOAD=<path to payload dll>")
endif()
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
  add_compile_options(/W4 /permissive- /EHsc)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# The units are flat: an earlier version pointed at src/, which never existed,
# so the project could not configure.
add_executable(potassium_stub
  main.cpp
  loader.cpp
  export_resolver.cpp
  anti_debug.cpp
  payloads.cpp
)

add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/payloads.cpp
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../tools/make_payload.py
          --payload ${POTASSIUM_PAYLOAD}
          --out ${CMAKE_CURRENT_BINARY_DIR}/payloads.cpp
  DEPENDS ${POTASSIUM_PAYLOAD} ${CMAKE_CURRENT_SOURCE_DIR}/../tools/make_payload.py
  COMMENT "Embedding payload"
)
set_source_files_properties(payloads.cpp PROPERTIES GENERATED TRUE
  GENERATED_SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}")

target_include_directories(potassium_stub PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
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

# Compilare Stunts Redux per Windows x86-64 da Linux, con llvm-mingw (clang, libc++, UCRT) e la SDL3 per MinGW.
#   LLVM_MINGW   cartella di llvm-mingw                                     https://github.com/mstorsjo/llvm-mingw/releases
#   SDL3_MINGW   cartella x86_64-w64-mingw32 di SDL3-devel-…-mingw          https://github.com/libsdl-org/SDL/releases
# Senza le due variabili si guarda in tools/deps/windows/llvm-mingw e tools/deps/windows/sdl3.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
foreach(v LLVM_MINGW:llvm-mingw SDL3_MINGW:sdl3)
  string(REGEX REPLACE ":.*" "" nome "${v}")
  string(REGEX REPLACE ".*:" "" posto "${v}")
  if(DEFINED ENV{${nome}})
    set(${nome} "$ENV{${nome}}")
  else()
    set(${nome} "${CMAKE_CURRENT_LIST_DIR}/deps/windows/${posto}")
  endif()
  if(NOT EXISTS "${${nome}}")
    message(FATAL_ERROR "manca ${nome}: vedi tools/windows.cmake")
  endif()
endforeach()
set(tripla x86_64-w64-mingw32)
set(CMAKE_C_COMPILER "${LLVM_MINGW}/bin/${tripla}-clang")
set(CMAKE_CXX_COMPILER "${LLVM_MINGW}/bin/${tripla}-clang++")
set(CMAKE_RC_COMPILER "${LLVM_MINGW}/bin/${tripla}-windres")
set(CMAKE_FIND_ROOT_PATH "${LLVM_MINGW}/${tripla}" "${SDL3_MINGW}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
set(SDL3_DIR "${SDL3_MINGW}/lib/cmake/SDL3" CACHE PATH "SDL3 per MinGW")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")         # il runtime del C++ dentro l'eseguibile: accanto resta solo SDL3.dll

file(REMOVE_RECURSE "${SDK_ROOT}")
set(_prefix "${SDK_ROOT}/arm-vita-eabi")
file(MAKE_DIRECTORY "${_prefix}/include/SDL2" "${_prefix}/lib/cmake/SDL2")
file(WRITE "${_prefix}/include/SDL2/SDL.h" "/* fixture */\n")
file(WRITE "${_prefix}/lib/libSDL2.a" "fixture archive placeholder\n")
file(WRITE "${_prefix}/lib/cmake/SDL2/SDL2Config.cmake" "# fixture\n")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_PORTLIB_MANIFEST=${PORTLIB_MANIFEST}"
    "${PROTEUS_EXE}" port-check vita --sdk "${SDK_ROOT}" --name sdl2
  RESULT_VARIABLE _present OUTPUT_VARIABLE _present_out ERROR_VARIABLE _present_err)
if(NOT _present EQUAL 0 OR NOT _present_out MATCHES "required files found")
  message(FATAL_ERROR "port-check did not recognize fixture package: ${_present_out}${_present_err}")
endif()
file(REMOVE "${_prefix}/lib/libSDL2.a")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env
    "PROTEUS_PORTLIB_MANIFEST=${PORTLIB_MANIFEST}"
    "${PROTEUS_EXE}" port-check vita --sdk "${SDK_ROOT}" --name sdl2
  RESULT_VARIABLE _missing OUTPUT_VARIABLE _missing_out ERROR_VARIABLE _missing_err)
if(_missing EQUAL 0 OR NOT "${_missing_out}${_missing_err}" MATCHES "libSDL2.a")
  message(FATAL_ERROR "port-check did not report missing archive: ${_missing_out}${_missing_err}")
endif()
file(REMOVE_RECURSE "${SDK_ROOT}")

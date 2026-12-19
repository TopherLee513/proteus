cmake_minimum_required(VERSION 3.20)
project(ProteusEcsPortabilityProbe LANGUAGES C CXX)

foreach(required IN ITEMS FLECS_SOURCE_DIR ENTT_SOURCE_DIR)
  if(NOT DEFINED ${required} OR NOT IS_DIRECTORY "${${required}}")
    message(FATAL_ERROR "Set ${required} to the pinned upstream source checkout")
  endif()
endforeach()

add_library(probe-flecs STATIC "${FLECS_SOURCE_DIR}/distr/flecs.c")
target_include_directories(probe-flecs PUBLIC
  "${FLECS_SOURCE_DIR}/distr"
  "${FLECS_SOURCE_DIR}/include")
if(PROTEUS_PLATFORM MATCHES "^(wii|wiiu|gamecube|ps3)$")
  # Upstream 4.2 platform detection does not classify the supported PPC
  # console ABIs as POSIX, although their SDK libc exposes the required calls.
  target_compile_definitions(probe-flecs PUBLIC ECS_TARGET_POSIX=1)
endif()
set_target_properties(probe-flecs PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED YES)

add_executable(probe-flecs-consumer consumer.cpp)
target_compile_definitions(probe-flecs-consumer PRIVATE PROTEUS_ECS_FLECS=1)
target_link_libraries(probe-flecs-consumer PRIVATE probe-flecs)
target_compile_features(probe-flecs-consumer PRIVATE cxx_std_17)

add_executable(probe-entt-consumer consumer.cpp)
target_compile_definitions(probe-entt-consumer PRIVATE PROTEUS_ECS_ENTT=1)
target_include_directories(probe-entt-consumer PRIVATE
  "${ENTT_SOURCE_DIR}/single_include")
target_compile_features(probe-entt-consumer PRIVATE cxx_std_17)


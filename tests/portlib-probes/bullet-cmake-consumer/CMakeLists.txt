cmake_minimum_required(VERSION 3.21)
project(ProteusBulletConsumer LANGUAGES CXX)

set(PROTEUS_BULLET_SOURCE_DIR "" CACHE PATH "Bullet 2.88 source checkout")
set(PROTEUS_BULLET_LIBRARY_DIR "" CACHE PATH "Directory containing built Bullet archives")
if(NOT EXISTS "${PROTEUS_BULLET_SOURCE_DIR}/src/btBulletDynamicsCommon.h")
  message(FATAL_ERROR "Set PROTEUS_BULLET_SOURCE_DIR to a Bullet 2.88 source checkout")
endif()
foreach(_archive libBulletDynamics.a libBulletCollision.a libLinearMath.a)
  if(NOT EXISTS "${PROTEUS_BULLET_LIBRARY_DIR}/${_archive}")
    message(FATAL_ERROR "Missing ${PROTEUS_BULLET_LIBRARY_DIR}/${_archive}")
  endif()
endforeach()

add_executable(proteus-bullet-consumer main.cpp)
target_compile_features(proteus-bullet-consumer PRIVATE cxx_std_17)
target_include_directories(proteus-bullet-consumer PRIVATE "${PROTEUS_BULLET_SOURCE_DIR}/src")
if(PROTEUS_PLATFORM STREQUAL "ps3")
  target_include_directories(proteus-bullet-consumer PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../../engine/compat/ps3")
endif()
target_link_libraries(proteus-bullet-consumer PRIVATE
  "${PROTEUS_BULLET_LIBRARY_DIR}/libBulletDynamics.a"
  "${PROTEUS_BULLET_LIBRARY_DIR}/libBulletCollision.a"
  "${PROTEUS_BULLET_LIBRARY_DIR}/libLinearMath.a")

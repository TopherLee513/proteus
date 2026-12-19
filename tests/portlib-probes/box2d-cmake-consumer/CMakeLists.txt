cmake_minimum_required(VERSION 3.21)
project(ProteusBox2DConsumer LANGUAGES CXX)

find_package(box2d 2.4 CONFIG REQUIRED)

add_executable(proteus-box2d-consumer main.cpp)
target_compile_features(proteus-box2d-consumer PRIVATE cxx_std_17)
target_link_libraries(proteus-box2d-consumer PRIVATE box2d::box2d)

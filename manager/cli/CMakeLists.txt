add_executable(proteus main.cpp)
target_link_libraries(proteus PRIVATE proteus-core)
install(TARGETS proteus RUNTIME DESTINATION bin)

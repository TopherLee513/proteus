add_executable(proteus main.cpp project_commands.cpp)
target_link_libraries(proteus PRIVATE proteus-core)
install(TARGETS proteus RUNTIME DESTINATION bin)

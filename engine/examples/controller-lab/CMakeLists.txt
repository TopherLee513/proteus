add_executable(proteus-controller-lab main.c)
target_compile_features(proteus-controller-lab PRIVATE c_std_99)
target_link_libraries(proteus-controller-lab PRIVATE proteus-sdl2 ${SDL2_TARGET})
install(TARGETS proteus-controller-lab RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

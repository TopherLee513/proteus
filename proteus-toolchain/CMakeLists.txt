cmake_minimum_required(VERSION 3.21)
project(ProteusToolchain VERSION 0.1.0 LANGUAGES NONE)

# This project has no host executable or SDK dependency. Its install tree is a
# relocatable set of CMake toolchains, modules, and platform metadata.
set(PROTEUS_TOOLCHAIN_INSTALL_DIR
    "share/proteus-toolchain"
    CACHE STRING "Relative install directory for the Proteus Toolchain bundle")

install(FILES platform-registry.json
    DESTINATION "${PROTEUS_TOOLCHAIN_INSTALL_DIR}")
install(DIRECTORY toolchains modules
    DESTINATION "${PROTEUS_TOOLCHAIN_INSTALL_DIR}"
    PATTERN "__pycache__" EXCLUDE
    PATTERN "*.pyc" EXCLUDE)

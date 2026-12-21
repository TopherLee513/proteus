if(NOT UNIX)
  message(FATAL_ERROR "Proteus manager currently requires POSIX")
endif()
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
get_filename_component(PROTEUS_REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
find_package(Threads REQUIRED)
include("${PROTEUS_REPOSITORY_ROOT}/cmake/EnsureNativeDependencies.cmake")
include("${PROTEUS_REPOSITORY_ROOT}/cmake/NativeDependencyPins.cmake")
proteus_ensure_native_dependencies()
set(jsoncpp_DIR "${PROTEUS_NATIVE_DEPS_PREFIX}/lib/cmake/jsoncpp" CACHE PATH "Fetched jsoncpp config" FORCE)
set(nlohmann_json_DIR "${PROTEUS_NATIVE_DEPS_PREFIX}/share/cmake/nlohmann_json" CACHE PATH "Fetched nlohmann-json config" FORCE)
find_package(jsoncpp REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
find_package(nlohmann_json REQUIRED CONFIG NO_DEFAULT_PATH PATHS "${PROTEUS_NATIVE_DEPS_PREFIX}")
if(TARGET jsoncpp_static)
  set(proteus_jsoncpp jsoncpp_static)
elseif(TARGET JsonCpp::JsonCpp)
  set(proteus_jsoncpp JsonCpp::JsonCpp)
else()
  message(FATAL_ERROR "Fetched jsoncpp has no static target")
endif()
add_library(proteus-sdk-discovery STATIC core/sdk_discovery.cpp)
add_library(Proteus::sdk-discovery ALIAS proteus-sdk-discovery)
target_compile_features(proteus-sdk-discovery PUBLIC cxx_std_17)
set_target_properties(proteus-sdk-discovery PROPERTIES EXPORT_NAME sdk-discovery)
target_include_directories(proteus-sdk-discovery PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(proteus-sdk-discovery PUBLIC ${proteus_jsoncpp})
target_compile_definitions(proteus-sdk-discovery PRIVATE
  "PROTEUS_SOURCE_DIR=\"${PROTEUS_REPOSITORY_ROOT}\""
  "PROTEUS_INSTALL_DATA_DIR=\"${CMAKE_INSTALL_FULL_DATADIR}/proteus\"")
add_library(proteus-core STATIC core/host.cpp core/repos.cpp core/tools.cpp core/project.cpp core/export.cpp core/portlib_build.cpp core/portlib_promote.cpp core/portlib_uninstall.cpp core/content_hash.cpp)
add_library(Proteus::manager ALIAS proteus-core)
target_compile_features(proteus-core PUBLIC cxx_std_17)
set_target_properties(proteus-core PROPERTIES EXPORT_NAME manager)
target_include_directories(proteus-core PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(proteus-core PUBLIC Proteus::sdk-discovery Threads::Threads ${proteus_jsoncpp} nlohmann_json::nlohmann_json)
add_library(proteus-project-library STATIC core/project_library.cpp)
add_library(Proteus::project-library ALIAS proteus-project-library)
target_compile_features(proteus-project-library PUBLIC cxx_std_17)
set_target_properties(proteus-project-library PROPERTIES EXPORT_NAME project-library)
target_include_directories(proteus-project-library PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(proteus-project-library PUBLIC proteus-core)
target_compile_definitions(proteus-core PUBLIC
  "PROTEUS_JSONCPP_VERSION=\"${PROTEUS_JSONCPP_TAG}\""
  "PROTEUS_NLOHMANN_JSON_VERSION=\"${PROTEUS_NLOHMANN_JSON_TAG}\"")
target_compile_definitions(proteus-core PRIVATE
  "PROTEUS_NATIVE_DEPS_ID=\"${PROTEUS_NATIVE_DEPS_ID}\""
  "PROTEUS_NATIVE_C_COMPILER=\"${CMAKE_C_COMPILER}\""
  "PROTEUS_NATIVE_CXX_COMPILER=\"${CMAKE_CXX_COMPILER}\""
  "PROTEUS_RELEASE_VERSION=\"${PROJECT_VERSION}\""
  "PROTEUS_GITHUB_REPOSITORY=\"TopherLee513/proteus\""
  "PROTEUS_ENGINE_VERSION=\"${PROJECT_VERSION}\"")
install(TARGETS proteus-sdk-discovery proteus-core proteus-project-library
  EXPORT ProteusManagerTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES core/host.hpp core/project.hpp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/proteus)
install(DIRECTORY
  "${PROTEUS_REPOSITORY_ROOT}/cmake"
  "${PROTEUS_REPOSITORY_ROOT}/engine"
  "${PROTEUS_REPOSITORY_ROOT}/dependencies"
  "${PROTEUS_REPOSITORY_ROOT}/proteus-toolchain"
  "${PROTEUS_REPOSITORY_ROOT}/recipes"
  "${PROTEUS_REPOSITORY_ROOT}/resources"
  "${PROTEUS_REPOSITORY_ROOT}/schemas"
  "${PROTEUS_REPOSITORY_ROOT}/templates"
  "${PROTEUS_REPOSITORY_ROOT}/tests"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/proteus"
  PATTERN ".git" EXCLUDE
  PATTERN "build" EXCLUDE
  PATTERN "CMakeFiles" EXCLUDE
  PATTERN "_build" EXCLUDE)
install(EXPORT ProteusManagerTargets NAMESPACE Proteus::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ProteusManager)
configure_package_config_file(cmake/ProteusManagerConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/ProteusManagerConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ProteusManager)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/ProteusManagerConfigVersion.cmake
  VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/ProteusManagerConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/ProteusManagerConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ProteusManager)
if(PROTEUS_BUILD_CLI)
  add_subdirectory(cli)
endif()
if(PROTEUS_BUILD_GUI)
  add_subdirectory(gui)
endif()

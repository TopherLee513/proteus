cmake_policy(SET CMP0054 NEW)

if(NOT DEFINED PROTEUS_EXE OR NOT DEFINED PROJECT_ROOT OR NOT DEFINED TEST_ROOT)
  message(FATAL_ERROR "PROTEUS_EXE, PROJECT_ROOT, and TEST_ROOT are required")
endif()

execute_process(
  COMMAND "${PROTEUS_EXE}" project inspect --project "${PROJECT_ROOT}" --platform linux --json
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Project inspection failed (${result}): ${error}")
endif()
string(JSON schema_version ERROR_VARIABLE json_error GET "${output}" schema_version)
if(json_error OR NOT schema_version EQUAL 1)
  message(FATAL_ERROR "Project inspection output has an invalid schema: ${json_error}")
endif()
string(JSON valid GET "${output}" valid)
string(JSON title GET "${output}" project title)
string(JSON scene_root GET "${output}" scene root type)
string(JSON node_count GET "${output}" scene node_count)
string(JSON cmake_present GET "${output}" cmake_present)
string(JSON build_verified GET "${output}" build_verified)
if(NOT valid OR NOT title STREQUAL "Proteus Project Manager" OR
   NOT scene_root STREQUAL "Control" OR node_count LESS 2 OR
   NOT cmake_present OR build_verified)
  message(FATAL_ERROR "Project inspection returned inconsistent metadata, scene, or build status")
endif()
string(JSON feature_count LENGTH "${output}" features)
if(feature_count LESS 1)
  message(FATAL_ERROR "Project inspection omitted optional platform feature status")
endif()

file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}")
file(COPY "${PROJECT_ROOT}/" DESTINATION "${TEST_ROOT}")
file(WRITE "${TEST_ROOT}/proteus.project" "{ malformed manifest\n")
execute_process(
  COMMAND "${PROTEUS_EXE}" project inspect --project "${TEST_ROOT}" --json
  RESULT_VARIABLE invalid_result
  OUTPUT_VARIABLE invalid_output
  ERROR_VARIABLE invalid_error)
if(invalid_result EQUAL 0)
  message(FATAL_ERROR "Malformed project manifest unexpectedly passed inspection")
endif()
string(JSON invalid_valid GET "${invalid_output}" valid)
string(JSON diagnostic_code GET "${invalid_output}" diagnostics 0 code)
if(invalid_valid OR NOT diagnostic_code STREQUAL "project_inspection_failed")
  message(FATAL_ERROR "Invalid project did not return structured diagnostics: ${invalid_error}")
endif()

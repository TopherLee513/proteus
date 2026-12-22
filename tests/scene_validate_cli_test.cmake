cmake_policy(SET CMP0054 NEW)

if(NOT DEFINED PROTEUS_EXE OR NOT DEFINED PROJECT_ROOT OR NOT DEFINED TEST_ROOT)
  message(FATAL_ERROR "PROTEUS_EXE, PROJECT_ROOT, and TEST_ROOT are required")
endif()

execute_process(
  COMMAND "${PROTEUS_EXE}" scene validate --project "${PROJECT_ROOT}" --json
  RESULT_VARIABLE valid_result
  OUTPUT_VARIABLE valid_output
  ERROR_VARIABLE valid_error)
if(NOT valid_result EQUAL 0)
  message(FATAL_ERROR "Valid scene failed validation (${valid_result}): ${valid_error}")
endif()
string(JSON schema_version ERROR_VARIABLE json_error GET "${valid_output}" schema_version)
if(json_error OR NOT schema_version EQUAL 1)
  message(FATAL_ERROR "Scene validation output has an invalid schema: ${json_error}")
endif()
string(JSON valid GET "${valid_output}" valid)
string(JSON node_count GET "${valid_output}" node_count)
string(JSON root_type GET "${valid_output}" root type)
if(NOT valid OR node_count LESS 2 OR NOT root_type STREQUAL "Control")
  message(FATAL_ERROR "Valid scene report omitted the scene hierarchy summary")
endif()

file(REMOVE_RECURSE "${TEST_ROOT}")
file(MAKE_DIRECTORY "${TEST_ROOT}")
file(COPY "${PROJECT_ROOT}/" DESTINATION "${TEST_ROOT}")
file(WRITE "${TEST_ROOT}/scenes/project-manager.scene.json" "{ invalid json\n")
execute_process(
  COMMAND "${PROTEUS_EXE}" scene validate --project "${TEST_ROOT}" --json
  RESULT_VARIABLE invalid_result
  OUTPUT_VARIABLE invalid_output
  ERROR_VARIABLE invalid_error)
if(invalid_result EQUAL 0)
  message(FATAL_ERROR "Malformed scene unexpectedly passed validation")
endif()
string(JSON invalid_valid GET "${invalid_output}" valid)
string(JSON diagnostic_code GET "${invalid_output}" diagnostics 0 code)
if(invalid_valid OR NOT diagnostic_code STREQUAL "project_or_scene_invalid")
  message(FATAL_ERROR "Malformed scene did not produce the structured invalid-scene result: ${invalid_error}")
endif()

file(WRITE "${TEST_ROOT}/scenes/project-manager.scene.json" [=[
{"schema_version":1,"root":{"type":"Control","name":"Root","children":[
  {"type":"Button","name":"Start"}
]},"connections":[
  {"source":"Start","signal":"text_changed","target":".","method":"start_game"}
]}
]=])
execute_process(
  COMMAND "${PROTEUS_EXE}" scene validate --project "${TEST_ROOT}" --json
  RESULT_VARIABLE semantic_result
  OUTPUT_VARIABLE semantic_output
  ERROR_VARIABLE semantic_error)
if(semantic_result EQUAL 0)
  message(FATAL_ERROR "Unsupported scene signal unexpectedly passed validation")
endif()
string(JSON semantic_valid GET "${semantic_output}" valid)
string(JSON semantic_diagnostic GET "${semantic_output}" diagnostics 0 code)
if(semantic_valid OR NOT semantic_diagnostic STREQUAL "project_or_scene_invalid")
  message(FATAL_ERROR "Invalid scene connection did not produce structured diagnostics: ${semantic_error}")
endif()

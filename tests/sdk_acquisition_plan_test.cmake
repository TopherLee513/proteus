set(_workspace "${TEST_WORKSPACE}")
file(REMOVE_RECURSE "${_workspace}")

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env "PROTEUS_WORKSPACE=${_workspace}"
    "${PROTEUS_EXE}" sdk-plan psp
  RESULT_VARIABLE _psp_result OUTPUT_VARIABLE _psp_out ERROR_VARIABLE _psp_err)
if(NOT _psp_result EQUAL 0 OR
   NOT "${_psp_out}${_psp_err}" MATCHES "aggregate SDK with host-specific prebuilt releases" OR
   NOT "${_psp_out}${_psp_err}" MATCHES "--kind archive --url URL --sha256 HASH")
  message(FATAL_ERROR "PSPDEV manual release plan failed: ${_psp_out}${_psp_err}")
endif()
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env "PROTEUS_WORKSPACE=${_workspace}"
    "${PROTEUS_EXE}" sdk-catalog-install psp
  RESULT_VARIABLE _psp_install_result OUTPUT_VARIABLE _psp_install_out ERROR_VARIABLE _psp_install_err)
if(_psp_install_result EQUAL 0 OR
   NOT "${_psp_install_out}${_psp_install_err}" MATCHES "aggregate release; select a reviewed host-specific release archive")
  message(FATAL_ERROR "PSPDEV source install did not fail with the manual release guidance: ${_psp_install_out}${_psp_install_err}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -E env "PROTEUS_WORKSPACE=${_workspace}"
    "${PROTEUS_EXE}" sdk-plan vita
  RESULT_VARIABLE _vita_result OUTPUT_VARIABLE _vita_out ERROR_VARIABLE _vita_err)
if(NOT _vita_result EQUAL 0 OR
   NOT "${_vita_out}${_vita_err}" MATCHES "74112e6d2c8d120f4e8fe3dc9e1df88d214537f7" OR
   NOT "${_vita_out}${_vita_err}" MATCHES "VITASDK_CHANNEL=2026.08" OR
   NOT "${_vita_out}${_vita_err}" MATCHES "bootstrap-vitasdk.sh" OR
   NOT "${_vita_out}${_vita_err}" MATCHES "sources/vita-sdk")
  message(FATAL_ERROR "VitaSDK bootstrap plan failed: ${_vita_out}${_vita_err}")
endif()
if(EXISTS "${_workspace}/sdks/psp" OR EXISTS "${_workspace}/sources/psp-sdk" OR
   EXISTS "${_workspace}/sdks/vita" OR EXISTS "${_workspace}/sources/vita-sdk")
  message(FATAL_ERROR "SDK plan unexpectedly created an SDK destination or source checkout")
endif()
file(REMOVE_RECURSE "${_workspace}")

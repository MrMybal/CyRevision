# Exercise the real example entry point, including session lifetime and failure fallback.
set(capture "${WORK}/insight-example.cytrace")
file(REMOVE "${capture}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env "CYMCP_TRACE_FILE=${capture}"
  "${EXAMPLE}" invoke sum "${SOURCE}/examples/sum.json"
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "Example failed: ${result}: ${error}")
endif()
string(JSON value GET "${output}" value)
if(NOT value EQUAL 5)
  message(FATAL_ERROR "Tracing changed the example result: ${output}")
endif()
if(ENABLED)
  execute_process(COMMAND "${READER}" "${capture}" "CyMCP.Example/Main"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "Invalid application capture: ${error}")
  endif()
  message(STATUS "${output}")
elseif(EXISTS "${capture}")
  message(FATAL_ERROR "Disabled instrumentation created a capture")
endif()
# A file used as a parent is guaranteed to reject a child path.
set(invalid_parent "${WORK}/insight-invalid-parent.txt")
file(WRITE "${invalid_parent}" "Not a directory")
execute_process(COMMAND "${CMAKE_COMMAND}" -E env "CYMCP_TRACE_FILE=${invalid_parent}/trace.cytrace"
  "${EXAMPLE}" invoke sum "${SOURCE}/examples/sum.json"
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "A capture failure prevented application work: ${result}: ${error}")
endif()
string(JSON value GET "${output}" value)
if(NOT value EQUAL 5)
  message(FATAL_ERROR "Capture failure changed the result: ${output}")
endif()
if(ENABLED AND NOT error MATCHES "CyInsightLib:")
  message(FATAL_ERROR "Capture failure was not reported")
endif()

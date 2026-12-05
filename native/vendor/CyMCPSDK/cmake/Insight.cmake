option(CYMCP_ENABLE_INSIGHT "Instrument the SDK and examples with CyInsightLib" OFF)
option(CYMCP_INSIGHT_FETCH "Fetch pinned CyInsightLib sources if no package or target is available" ON)

add_library(cymcp_insight INTERFACE)
add_library(CyMCP::Insight ALIAS cymcp_insight)
set_target_properties(cymcp_insight PROPERTIES EXPORT_NAME Insight)
target_include_directories(cymcp_insight INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_definitions(cymcp_insight INTERFACE CYMCP_INSIGHT_ENABLED=$<BOOL:${CYMCP_ENABLE_INSIGHT}>)

if(CYMCP_ENABLE_INSIGHT)
  # An explicit local checkout must win over an older installed package. The
  # standard FetchContent override also permits offline builds with FETCH=OFF.
  set(cymcp_insight_local_source "${FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB}")
  if(NOT TARGET CyInsightLib::CyInsightLib AND cymcp_insight_local_source AND
      NOT EXISTS "${cymcp_insight_local_source}/CMakeLists.txt")
    message(FATAL_ERROR "FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB must name a CyInsightLib source checkout.")
  endif()
  if(NOT TARGET CyInsightLib::CyInsightLib AND NOT cymcp_insight_local_source)
    find_package(CyInsightLib 0.1.1 CONFIG QUIET)
  endif()
  if(NOT TARGET CyInsightLib::CyInsightLib)
    if(NOT CYMCP_INSIGHT_FETCH AND NOT cymcp_insight_local_source)
      message(FATAL_ERROR "Tracing requires CyInsightLib. Supply local sources with FETCHCONTENT_SOURCE_DIR_CYINSIGHTLIB, its shared package in CMAKE_PREFIX_PATH, or enable CYMCP_INSIGHT_FETCH.")
    endif()
    include(FetchContent)
    FetchContent_Declare(CyInsightLib
      GIT_REPOSITORY https://github.com/MrMybal/CyInsightLib.git
      GIT_TAG bc844721f2c1be0d037cc506be4f7d0d921329a4
      GIT_SUBMODULES "")
    # Keep dependency options local: the SDK modules remain static libraries.
    function(cymcp_provide_insight)
      set(BUILD_SHARED_LIBS ON)
      set(CYINSIGHTLIB_ENABLED ON)
      set(CYINSIGHTLIB_BUILD_TESTS OFF)
      set(CYINSIGHTLIB_BUILD_EXAMPLE OFF)
      set(CYINSIGHTLIB_BUILD_BENCHMARK OFF)
      # Make an installed instrumented SDK usable with the same shared runtime.
      set(CYINSIGHTLIB_INSTALL ON)
      FetchContent_MakeAvailable(CyInsightLib)
    endfunction()
    cymcp_provide_insight()
    if(cymcp_insight_local_source)
      message(STATUS "CyMCPSDK tracing: local CyInsightLib sources at ${cymcp_insight_local_source}")
    endif()
  endif()
  get_target_property(cymcp_insight_type CyInsightLib::CyInsightLib TYPE)
  if(NOT cymcp_insight_type STREQUAL "SHARED_LIBRARY" OR NOT TARGET CyInsightLib::Headers)
    message(FATAL_ERROR "CyMCPSDK tracing requires a shared CyInsightLib runtime and its Headers target. Rebuild CyInsightLib with BUILD_SHARED_LIBS=ON and CYINSIGHTLIB_ENABLED=ON.")
  endif()
  target_link_libraries(cymcp_insight INTERFACE CyInsightLib::Headers CyInsightLib::CyInsightLib)
  if(WIN32)
    # Also deploy a runtime supplied by find_package or by the parent project.
    install(FILES $<TARGET_FILE:CyInsightLib::CyInsightLib> DESTINATION ${CMAKE_INSTALL_BINDIR})
  endif()
  install(FILES "${PROJECT_SOURCE_DIR}/third_party/cyinsightlib/LICENSE"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/CyMCPSDK/licenses RENAME CyInsightLib-MIT.txt)
endif()

function(cymcp_insight_application target)
  target_link_libraries(${target} PRIVATE CyMCP::Insight)
  if(WIN32 AND CYMCP_ENABLE_INSIGHT)
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:CyInsightLib::CyInsightLib> $<TARGET_FILE_DIR:${target}>
      VERBATIM)
  elseif(UNIX AND CYMCP_ENABLE_INSIGHT)
    if(APPLE)
      set_property(TARGET ${target} APPEND PROPERTY INSTALL_RPATH "@loader_path" "@loader_path/../${CMAKE_INSTALL_LIBDIR}")
    else()
      set_property(TARGET ${target} APPEND PROPERTY INSTALL_RPATH "$ORIGIN" "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
    endif()
  endif()
endfunction()

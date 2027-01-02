add_executable( TacTests
  tac_tests.h
  tac_tests_main.cpp
  tac_test_components.cpp
  tac_test_containers.cpp
  tac_test_entity.cpp
  tac_test_frame_memory.cpp
  tac_test_math.cpp
  tac_test_mesh.cpp
  tac_test_meta.cpp
  tac_test_prefab.cpp
  tac_test_rhi.cpp
  tac_test_scene_bvh.cpp
  tac_test_serialization.cpp
  tac_test_string.cpp
  tac_test_wavefront_obj.cpp
)
set_target_properties( TacTests PROPERTIES FOLDER "Tests" )
target_link_libraries( TacTests PRIVATE TacStdLib TacRHI TacECS )
if( WIN32 )
  target_link_libraries( TacTests PRIVATE TacWin32 TacDesktopApp ) # TacECS needs a platform implementation
endif()
target_compile_definitions( TacTests PRIVATE TAC_TESTS_ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets" )

set( tacTestsExeFile ${CMAKE_CURRENT_BINARY_DIR}/TacTests_exe )
file( GENERATE
  OUTPUT  ${tacTestsExeFile}-$<CONFIG>.cmake
  CONTENT "set( TAC_TESTS_EXE [==[$<TARGET_FILE:TacTests>]==] )\n" )
file( WRITE ${CMAKE_CURRENT_BINARY_DIR}/TacTests_include.cmake
  "set( TAC_TESTS_EXE_FILE [==[${tacTestsExeFile}]==] )\n"
  "include( [==[${CMAKE_CURRENT_SOURCE_DIR}/tac_tests_discover.cmake]==] )\n" )
set_property( DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES
  ${CMAKE_CURRENT_BINARY_DIR}/TacTests_include.cmake )

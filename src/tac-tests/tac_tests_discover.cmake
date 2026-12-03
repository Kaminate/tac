# Included by ctest (see CMakeLists.txt). Adds one test per name that `TacTests --list` prints.
# TAC_TESTS_EXE_FILE is set by the includer.

if( NOT CTEST_CONFIGURATION_TYPE )
  # Multi-config build, so there's one TacTests.exe per config. Fails as a test named after the fix
  add_test( TacTests_pass_-C_Debug_or_Release TacTests_pass_-C_Debug_or_Release )
  return()
endif()

include( "${TAC_TESTS_EXE_FILE}-${CTEST_CONFIGURATION_TYPE}.cmake" ) # Sets TAC_TESTS_EXE

if( NOT EXISTS "${TAC_TESTS_EXE}" )
  # Shows up as a failing test instead of silently running nothing
  add_test( TacTests_NOT_BUILT "${TAC_TESTS_EXE}" )
  return()
endif()

execute_process(
  COMMAND "${TAC_TESTS_EXE}" --list
  OUTPUT_VARIABLE tacTestNames
  RESULT_VARIABLE tacTestResult )
if( NOT tacTestResult EQUAL 0 )
  message( FATAL_ERROR "${TAC_TESTS_EXE} --list failed: ${tacTestResult}" )
endif()

string( REPLACE "\r" "" tacTestNames "${tacTestNames}" )
string( REPLACE "\n" ";" tacTestNames "${tacTestNames}" )
foreach( tacTestName IN LISTS tacTestNames )
  if( tacTestName )
    add_test( ${tacTestName} "${TAC_TESTS_EXE}" ${tacTestName} )
  endif()
endforeach()

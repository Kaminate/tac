add_executable( TacTests
  tac_tests.h
  tac_tests_main.cpp
  tac_test_containers.cpp
  tac_test_math.cpp
  tac_test_meta.cpp
  tac_test_rhi.cpp
  tac_test_string.cpp
)
set_target_properties( TacTests PROPERTIES FOLDER "Tests" )
target_link_libraries( TacTests PRIVATE TacStdLib TacRHI )

add_test( NAME TacTests COMMAND TacTests )

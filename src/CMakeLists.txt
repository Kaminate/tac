add_subdirectory( tac-engine-core )
add_subdirectory( tac-ecs )
add_subdirectory( tac-desktop-app )
add_subdirectory( tac-level-editor )
# add_subdirectory( tac-jppt )
add_subdirectory( game )
add_subdirectory( tac-examples )

# Projects outside this repo that build against tac, such as private games.
# Set it once with -D, or every configure with a preset in CMakeUserPresets.json (see README.md)
set( TAC_EXTRA_PROJECT_DIRS "" CACHE STRING
     "Folders of projects outside this repo to build with tac, separated by ;" )
foreach( extraDir ${TAC_EXTRA_PROJECT_DIRS} )
  if( NOT EXISTS ${extraDir}/CMakeLists.txt )
    message( FATAL_ERROR "TAC_EXTRA_PROJECT_DIRS: no CMakeLists.txt in ${extraDir}" )
  endif()

  cmake_path( GET extraDir FILENAME extraName )
  add_subdirectory( ${extraDir} ${CMAKE_BINARY_DIR}/extra/${extraName} )
endforeach()

add_subdirectory( tac-tests )

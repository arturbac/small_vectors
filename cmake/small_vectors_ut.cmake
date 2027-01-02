
function( add_unittest name )
  add_executable(${name})
  target_sources(${name} PRIVATE ${name}.cc)
  target_link_libraries( ${name} PRIVATE small_vectors_ut_core )

  add_dependencies(unit_tests ${name} )
  add_test( NAME ${name}_test COMMAND ${name} )
  if(SMALL_VECTORS_COVERAGE)
    set_tests_properties(${name}_test PROPERTIES ENVIRONMENT
                                                 "LLVM_PROFILE_FILE=${CMAKE_BINARY_DIR}/coverage/profraw/${name}-%m.profraw")
    set_property(GLOBAL APPEND PROPERTY SMALL_VECTORS_COVERAGE_TARGETS ${name})
  endif()
endfunction()


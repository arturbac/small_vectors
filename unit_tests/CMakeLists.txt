include(${PROJECT_SOURCE_DIR}/cmake/get_cpm.cmake)
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "Clang")
  option(
    SMALL_VECTORS_ENABLE_LLD_LINKER
    "enable lld linker for linking unit tests"
    ON)
  add_feature_info(
    "SMALL_VECTORS_ENABLE_LLD_LINKER"
    SMALL_VECTORS_ENABLE_LLD_LINKER
    "enable lld linker for linking unit tests")

  set(SMALL_VECTORS_COMPILE_OPTIONS
      -Weverything
      -Werror
      -Wno-c++98-compat
      -Wno-c++98-compat-pedantic
      -Wno-pre-c++14-compat
      -Wno-pre-c++17-compat
      -Wno-pre-c++20-compat-pedantic
      -Wno-c++20-compat
      -Wno-unused-parameter
      -Wno-padded
      -Wno-unused-command-line-argument)
  check_cxx_compiler_flag(-Wunsafe-buffer-usage WUNSAFE_BUFFER_USAGE)
  if(WUNSAFE_BUFFER_USAGE)
    list(
      APPEND
      SMALL_VECTORS_COMPILE_OPTIONS
      -Wunsafe-buffer-usage)
  endif()
  check_cxx_compiler_flag(-Wswitch-default WNO_SWITCH_DEFAULT)
  if(WNO_SWITCH_DEFAULT)
    list(
      APPEND
      SMALL_VECTORS_COMPILE_OPTIONS
      -Wno-switch-default)
  endif()

  if(SMALL_VECTORS_ENABLE_LLD_LINKER)
    add_link_options(-fuse-ld=lld)
  endif()
endif()
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "GNU")
  set(SMALL_VECTORS_COMPILE_OPTIONS
      -Wall
      -Wextra
      -Werror)
endif()

# ----------------------------------------------------------------
# boost-ext/ut
# ----------------------------------------------------------------
cpmaddpackage(
  ut
  GITHUB_REPOSITORY
  arturbac/ut-ext
  GIT_TAG
  master)
# -Weverything is for the code of this library
set_target_properties(ut PROPERTIES SYSTEM ON)

if(SMALL_VECTORS_FETCH_EXPECTED)
  cpmaddpackage(
    cxx23_expected
    GITHUB_REPOSITORY
    arturbac/cxx23_expected
    GIT_TAG
    v1.0.0)
endif()
add_custom_target(unit_tests)
add_library(small_vectors_ut_core)
target_sources(small_vectors_ut_core PRIVATE unit_test_core.cc)
target_link_libraries(small_vectors_ut_core PUBLIC small_vectors Boost::ut)
target_include_directories(small_vectors_ut_core PUBLIC ut_core)
target_compile_options(small_vectors_ut_core PUBLIC ${SMALL_VECTORS_COMPILE_OPTIONS})
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "Clang"
   OR CMAKE_CXX_COMPILER_ID
      STREQUAL
      "AppleClang")
  target_compile_options(
    small_vectors_ut_core
    PUBLIC -Wno-disabled-macro-expansion
           -Wno-used-but-marked-unused
           -Wno-global-constructors
           -Wno-exit-time-destructors
           -Wno-ctad-maybe-unsupported
           -Wno-weak-vtables
           -fconstexpr-backtrace-limit=0
           -Wno-misleading-indentation
           # a copy that is not elided in a constexpr function of the tests
           -Wno-nrvo)
endif()
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "GNU")
  target_compile_options(
    small_vectors_ut_core
    PUBLIC -Wno-misleading-indentation
           -Wno-attributes
           -Wno-unused-parameter
           -Wno-unknown-pragmas)
endif()

include(small_vectors_ut)
set(COMPILER_ID "${CMAKE_CXX_COMPILER_ID}")
set(COMPILER_VERSION "${CMAKE_CXX_COMPILER_VERSION}")
set(COMPILER_INFO "${COMPILER_ID} ${COMPILER_VERSION}")
message(STATUS "Compiler Info: ${COMPILER_INFO}")

get_filename_component(
  LAST_PATH_ELEMENT
  "${CMAKE_BINARY_DIR}"
  NAME)
set(COMPILER_INFO "${COMPILER_INFO}_at_${LAST_PATH_ELEMENT}")
message(STATUS "Compiler and Standard Library Info: ${COMPILER_INFO}")

add_unittest(unaligned_ut)
target_compile_options(unaligned_ut PRIVATE -Wno-float-equal)

add_unittest(uninitialized_constexpr_ut)
add_unittest(exceptdecl_ut)
add_unittest(static_vector_ut)
target_compile_options(static_vector_ut PRIVATE -Wno-float-equal)

add_unittest(small_vector_ut)
# a test allocates 2^62 bytes; AddressSanitizer by default ends the program instead of returning nullptr
set_tests_properties(small_vector_ut_test PROPERTIES ENVIRONMENT_MODIFICATION "ASAN_OPTIONS=string_append:,allocator_may_return_null=1")
# cases found by the review of the test coverage; a test allocates 2^62 bytes, as in small_vector_ut
add_unittest(vector_coverage_ut)
set_tests_properties(vector_coverage_ut_test PROPERTIES ENVIRONMENT_MODIFICATION "ASAN_OPTIONS=string_append:,allocator_may_return_null=1")
add_unittest(composed_pointer_with_data_ut)
add_unittest(meta_packed_struct_ut)
add_unittest(strong_type_ut)
add_unittest(string_ut)
# erase with an index past the end ends the program with the report of the handler (a contract violation)
add_executable(string_erase_contract)
target_sources(string_erase_contract PRIVATE contract/string_erase_out_of_range.cc)
target_link_libraries(string_erase_contract PRIVATE small_vectors)
target_compile_options(string_erase_contract PRIVATE ${SMALL_VECTORS_COMPILE_OPTIONS})
add_dependencies(unit_tests string_erase_contract)
add_test(
  NAME string_erase_contract_test
  COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:string_erase_contract> -DEXPECTED=invalid_element_access -P
          ${CMAKE_CURRENT_SOURCE_DIR}/contract/expect_abort.cmake)
if(SMALL_VECTORS_COVERAGE)
  set_tests_properties(string_erase_contract_test
                       PROPERTIES ENVIRONMENT
                                  "LLVM_PROFILE_FILE=${CMAKE_BINARY_DIR}/coverage/profraw/string_erase_contract-%m.profraw")
endif()
# replaces the global nothrow aligned operator new, so it has its own executable
add_unittest(string_alloc_ut)
add_unittest(ranges_ut)
if(SMALL_VECTORS_FETCH_EXPECTED)
  add_unittest(expected_relocation_ut)
  target_link_libraries(expected_relocation_ut PRIVATE cxx23_expected::cxx23_expected)
endif()

add_unittest(inclass_storage_ut)
add_unittest(lifetime_ut)

# A value tied by small_vectors::tied_to to a temporary owner and returned from a function: clang has to report it.
if(CMAKE_CXX_COMPILER_ID
   STREQUAL
   "Clang"
   AND NOT MSVC)
  separate_arguments(
    tied_to_compiler_flags
    NATIVE_COMMAND
    "${CMAKE_CXX_FLAGS}")
  add_test(
    NAME tied_to_dangling
    COMMAND
      ${CMAKE_CXX_COMPILER} ${tied_to_compiler_flags} -std=c++${CMAKE_CXX_STANDARD} -fsyntax-only
      -I${PROJECT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/tied_to_dangling.cc)
  set_tests_properties(tied_to_dangling PROPERTIES PASS_REGULAR_EXPRESSION
                                                   "tied_to_dangling\\.cc:7:[^\n]*(Wreturn-stack-address|Wlifetime-safety-)")
endif()

# Only headers: newer versions of Boost have no library system
find_package(Boost 1.74)
if(Boost_FOUND)
  add_unittest(bwt_ut)
  target_link_libraries(bwt_ut PRIVATE Boost::headers)

  add_unittest(shared_mem_util_ut)
  target_link_libraries(shared_mem_util_ut PRIVATE Boost::headers)
  target_compile_definitions(shared_mem_util_ut PRIVATE SMALL_VECTORS_COMPILER_INFO="${COMPILER_INFO}")
  # add_unittest(ring_queue_ut) target_link_libraries(ring_queue_ut PRIVATE Boost::system )

  # add_unittest(stack_buffer_ut) target_link_libraries(stack_buffer_ut PRIVATE Boost::system )
  # target_compile_definitions(stack_buffer_ut PRIVATE SMALL_VECTORS_COMPILER_INFO="${COMPILER_INFO}")
endif()

if(SMALL_VECTORS_COVERAGE)
  string(
    REGEX MATCH
          "^[0-9]+"
          clang_major
          "${CMAKE_CXX_COMPILER_VERSION}")
  find_program(
    SMALL_VECTORS_LLVM_PROFDATA
    NAMES llvm-profdata-${clang_major} llvm-profdata
    REQUIRED)
  find_program(
    SMALL_VECTORS_LLVM_COV
    NAMES llvm-cov-${clang_major} llvm-cov
    REQUIRED)
  get_property(coverage_targets GLOBAL PROPERTY SMALL_VECTORS_COVERAGE_TARGETS)
  set(coverage_objects)
  foreach(target IN LISTS coverage_targets)
    list(APPEND coverage_objects "$<TARGET_FILE:${target}>")
  endforeach()
  add_custom_target(
    coverage-report
    COMMAND
      ${CMAKE_COMMAND} -DPROFDATA=${SMALL_VECTORS_LLVM_PROFDATA} -DLLVM_COV=${SMALL_VECTORS_LLVM_COV}
      -DCOVERAGE_DIR=${CMAKE_BINARY_DIR}/coverage "-DOBJECTS=$<JOIN:${coverage_objects},|>"
      -DSOURCES=${PROJECT_SOURCE_DIR}/include/small_vectors -P ${PROJECT_SOURCE_DIR}/cmake/coverage_report.cmake
    VERBATIM)
endif()

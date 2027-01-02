# As a subproject the library needs CMake 4.3; a standalone build needs 4.4 (below, after project()).
cmake_minimum_required(VERSION 4.3...4.5)

include(cmake/extract_version.cmake)
project(
  small_vectors
  VERSION ${small_vectors_version}
  LANGUAGES CXX
  HOMEPAGE_URL "https://github.com/arturbac/small_vectors")

if(PROJECT_IS_TOP_LEVEL)
  cmake_minimum_required(VERSION 4.4...4.5)
endif()

# The library has no modules
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

include(CheckCXXCompilerFlag)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(PROJECT_IS_TOP_LEVEL)
  include(FeatureSummary)
endif()
if(PROJECT_IS_TOP_LEVEL)
  message(STATUS "small_vectors v${small_vectors_version}")
endif()
if(PROJECT_SOURCE_DIR
   STREQUAL
   PROJECT_BINARY_DIR)
  message(
    FATAL_ERROR
      "In-source builds not allowed. Please make a new directory (called a build directory) and run CMake from there.")
endif()

set(CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

# -----------------------------------------------------------------------------
# options
# -----------------------------------------------------------------------------
if(PROJECT_IS_TOP_LEVEL)
  option(
    SMALL_VECTORS_ENABLE_UNIT_TESTS
    "unit tests available from CTest"
    ON)
  add_feature_info(
    "SMALL_VECTORS_ENABLE_UNIT_TESTS"
    SMALL_VECTORS_ENABLE_UNIT_TESTS
    "unit test available from CTest")
else()
  set(SMALL_VECTORS_ENABLE_UNIT_TESTS OFF)
endif()

# Options of the unit tests exist only in a standalone build: a project above gets no cache entries from them, and its
# own variables of the same names do not change the build of the library.
if(PROJECT_IS_TOP_LEVEL)
  # The library does not use cxx23_expected; the unit tests take it to check that the containers relocate its objects
  # by copying the memory.
  option(
    SMALL_VECTORS_FETCH_EXPECTED
    "fetch cxx23_expected through CPM for the unit tests"
    ON)
  add_feature_info(
    "SMALL_VECTORS_FETCH_EXPECTED"
    SMALL_VECTORS_FETCH_EXPECTED
    "fetch cxx23_expected through CPM for the unit tests")

  # Measurement of the test coverage (clang source-based coverage); the preset clang-23-coverage turns it on.
  option(
    SMALL_VECTORS_COVERAGE
    "build the unit tests with clang coverage instrumentation and add the target coverage-report"
    OFF)
  add_feature_info(
    "SMALL_VECTORS_COVERAGE"
    SMALL_VECTORS_COVERAGE
    "build the unit tests with clang coverage instrumentation and add the target coverage-report")
else()
  set(SMALL_VECTORS_FETCH_EXPECTED OFF)
  set(SMALL_VECTORS_COVERAGE OFF)
endif()
if(SMALL_VECTORS_COVERAGE)
  if(NOT
     CMAKE_CXX_COMPILER_ID
     STREQUAL
     "Clang")
    message(FATAL_ERROR "SMALL_VECTORS_COVERAGE needs clang (llvm-cov), the compiler is ${CMAKE_CXX_COMPILER_ID}")
  endif()
  add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
  add_link_options(-fprofile-instr-generate)
endif()

if(NOT
   DEFINED
   CMAKE_CXX_STANDARD
   OR CMAKE_CXX_STANDARD
      LESS
      23)
  set(CMAKE_CXX_STANDARD 23)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

option(
  SMALL_VECTORS_EXPORT_CMAKE_TARGETS
  "Enable cmake targets"
  ON)

add_library(small_vectors)
target_compile_features(small_vectors PUBLIC cxx_std_23)
# gcc warns about every attribute of clang in the headers
target_compile_options(small_vectors PUBLIC $<$<CXX_COMPILER_ID:GNU>:-Wno-attributes=clang::$<SEMICOLON>-Wno-attributes=gsl::>)
target_sources(
  small_vectors
  PRIVATE source/safe_buffers.cc
  PUBLIC FILE_SET
         HEADERS
         BASE_DIRS
         $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
         $<INSTALL_INTERFACE:include>)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/ DESTINATION include)
install(
  TARGETS small_vectors
  EXPORT small_vectors_targets
  INCLUDES
  DESTINATION include
  FILE_SET HEADERS)

# The package files include small_vectorsTargets.cmake, so they are installed only together with it
if(SMALL_VECTORS_EXPORT_CMAKE_TARGETS)
  configure_package_config_file(
    cmake/small_vectorsConfig.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/small_vectorsConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/small_vectors)
  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/small_vectorsConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

  install(FILES ${CMAKE_CURRENT_BINARY_DIR}/small_vectorsConfig.cmake
                ${CMAKE_CURRENT_BINARY_DIR}/small_vectorsConfigVersion.cmake
          DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/small_vectors)
  install(
    EXPORT small_vectors_targets
    FILE small_vectorsTargets.cmake
    NAMESPACE small_vectors::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/small_vectors)
endif()

if(SMALL_VECTORS_ENABLE_UNIT_TESTS AND PROJECT_IS_TOP_LEVEL)
  enable_testing()
  add_subdirectory(unit_tests)
endif()

if(PROJECT_IS_TOP_LEVEL)
  feature_summary(WHAT ALL)
endif()

cmake_minimum_required(VERSION 3.14) # Require at least CMake 3.14 for string(PREPEND ...)

cmake_path(SET small_vectors_version_h NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../include/small_vectors/version.h")
# a change of the version in version.h configures the project again in an existing build directory
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${small_vectors_version_h}")
file(READ "${small_vectors_version_h}" version_file_contents)

# Extract the version number
string(REGEX MATCH "SMALL_VECTORS_VERSION \"([0-9]+\\.[0-9]+\\.[0-9]+)\"" _ ${version_file_contents})
set(small_vectors_version ${CMAKE_MATCH_1})


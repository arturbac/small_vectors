#include <small_vectors/utils/expected.h>

namespace cxx23
  {
char const * bad_expected_access<void>::what() const noexcept { return "access to expected value without value"; }
  }  // namespace cxx23

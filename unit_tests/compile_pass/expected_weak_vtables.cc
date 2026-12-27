// The class bad_expected_access<void> has no out-of-line virtual function: the pragma around it in expected.h has to
// keep clang quiet with -Werror=weak-vtables. Without the pragma clang reports the class and the test fails.
#include <small_vectors/utils/expected.h>

auto value_or_error(cxx23::expected<int, int> const & result) -> int
  {
  try
    {
    return result.value();
    }
  catch(cxx23::bad_expected_access<int> const & failure)
    {
    return failure.error();
    }
  }

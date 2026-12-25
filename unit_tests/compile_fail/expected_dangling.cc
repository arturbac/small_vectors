// A reference to a part of a temporary object: clang has to report both lines.
#include <small_vectors/utils/expected.h>

auto make() -> cxx23::expected<int, int>;

auto main() -> int
  {
  int const & value{make().value()};
  int const & error{make().error()};
  return value + error;
  }

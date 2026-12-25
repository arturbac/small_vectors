// The test expected_ignored compiles this file: the compiler has to report both ignored results.
#include <small_vectors/utils/expected.h>

auto save() -> cxx23::expected<int, int>;
auto store() -> cxx23::expected<void, int>;

void ignore_results()
  {
  save();
  store();
  }

#include <small_vectors/basic_string.h>
#include <small_vectors/safe_buffers_error_handler.h>
#include <cstdio>
#include <print>
#include <string_view>

// erase with an index past the end of the string is a contract violation: the program ends after the report of the
// handler, test contract/expect_abort.cmake checks the exit and the report
auto main() -> int
  {
  small_vectors::set_error_report_handler([](std::string_view error) { std::print(stderr, "{}\n", error); });
  small_vectors::static_string<32> text{std::string_view{"abc"}};
  text.erase(5u);
  std::print(stderr, "erase returned, size {}\n", text.size());
  return 0;
  }

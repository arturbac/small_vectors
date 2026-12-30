// The view does not point into the temporary owner, only tied_to binds them: clang has to report the returned view.
#include <small_vectors/lifetime.h>
#include <string>
#include <string_view>

auto tied_to_temporary(char const * text) -> std::string_view
  { return small_vectors::tied_to(std::string{text}, std::string_view{text}); }

auto main() -> int { return static_cast<int>(tied_to_temporary("text").size()); }

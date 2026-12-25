#pragma once
#include <small_vectors/version.h>

namespace small_vectors::inline v3_3::detail
  {
///\brief returns \p value and ties its lifetime to \p owner
/// For storage that the lifetime analysis of clang can not follow: std::launder, memory from the heap, a view built
/// from a pointer and a size. It is the only place where the analysis is told instead of asked.
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunknown-warning-option"
#pragma clang diagnostic ignored "-Wlifetime-safety-lifetimebound-violation"
#endif
template<typename value_type, typename owner_type>
[[nodiscard]]
constexpr auto
  tied_to(owner_type const & owner [[clang::lifetimebound]], value_type value [[clang::lifetimebound]]) noexcept
  -> value_type
  {
  static_cast<void>(owner);
  return value;
  }
#ifdef __clang__
#pragma clang diagnostic pop
#endif
  }  // namespace small_vectors::inline v3_3::detail

#pragma once
#include <type_traits>

namespace small_vectors::inline v3_3::exceptdecl
  {
///\brief emplace_back in the free space only constructs the new element from Args at the end; the reallocation path
/// also relocates the elements and has its own condition
template<typename T, typename... Args>
concept nothrow_emplace_back = std::is_nothrow_constructible_v<T, Args...>;
  }  // namespace small_vectors::inline v3_3::exceptdecl

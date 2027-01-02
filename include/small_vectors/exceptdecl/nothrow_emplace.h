#pragma once
#include <type_traits>

namespace small_vectors::inline v5_0::exceptdecl
  {
///\brief emplace in the free space constructs the new element from Args, move constructs the last element into the free
/// space and move assigns the shifted elements; the reallocation path only constructs
template<typename T, typename... Args>
concept nothrow_emplace = std::is_nothrow_constructible_v<T, Args...> and std::is_nothrow_move_constructible_v<T>
                          and std::is_nothrow_move_assignable_v<T>;
  }  // namespace small_vectors::inline v5_0::exceptdecl

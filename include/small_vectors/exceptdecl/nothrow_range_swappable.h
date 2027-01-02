#pragma once
#include <type_traits>

namespace small_vectors::inline v5_0::exceptdecl
  {
///\brief two ranges of different lengths swap without exception: the common part by swap of the elements, the rest of
/// the longer range by move construction
template<typename T>
concept nothrow_range_swappable = std::is_nothrow_move_constructible_v<T> and std::is_nothrow_swappable_v<T>;
  }  // namespace small_vectors::inline v5_0::exceptdecl

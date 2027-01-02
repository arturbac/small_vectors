#pragma once
#include <small_vectors/exceptdecl/nothrow_range_swappable.h>

#include <cstdint>

namespace small_vectors::inline v3_3::exceptdecl
  {
///\brief swap of two small_vector without an exception: without the buffer (N == 0) only the pointers and the sizes are
/// swapped, so every element type satisfies it; with the buffer the ranges of the elements can be swapped
template<typename T, uint64_t N>
concept nothrow_small_vector_swappable = (N == 0) or nothrow_range_swappable<T>;
  }  // namespace small_vectors::inline v3_3::exceptdecl

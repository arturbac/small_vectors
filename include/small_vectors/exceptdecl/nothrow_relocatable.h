#pragma once
#include <small_vectors/concepts/concepts.h>
#include <type_traits>

namespace small_vectors::inline v5_0::exceptdecl
  {
///\brief the elements move to new storage without exception: by copying the memory for trivially relocatable types,
/// otherwise by the move constructor; false means the containers relocate by copy with unwinding
template<typename T>
concept nothrow_relocatable = concepts::is_trivially_relocatable<T> or std::is_nothrow_move_constructible_v<T>;
  }  // namespace small_vectors::inline v5_0::exceptdecl

#pragma once
#include <type_traits>

namespace small_vectors::inline v3_3::exceptdecl
  {
///\brief appending of default constructed elements with the context of the vector: the move construction and the
/// default construction of the element do not throw
template<typename T>
concept nothrow_move_default_constructible
  = std::is_nothrow_move_constructible_v<T> and std::is_nothrow_default_constructible_v<T>;
  }  // namespace small_vectors::inline v3_3::exceptdecl

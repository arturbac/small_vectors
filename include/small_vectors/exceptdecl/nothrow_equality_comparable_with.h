#pragma once
#include <utility>

namespace small_vectors::inline v5_0::exceptdecl
  {
///\brief iterators of the two types compare for equality without exception; false also for types without operator==
template<typename Lhs, typename Rhs>
concept nothrow_equality_comparable_with = noexcept(std::declval<Lhs const &>() == std::declval<Rhs const &>());
  }  // namespace small_vectors::inline v5_0::exceptdecl

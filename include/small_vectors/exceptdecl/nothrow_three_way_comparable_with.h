#pragma once
#include <compare>
#include <utility>

namespace small_vectors::inline v5_0::exceptdecl
  {
///\brief iterators of the two types compare with operator<=> without exception; false also for types without it
template<typename Lhs, typename Rhs>
concept nothrow_three_way_comparable_with = noexcept(std::declval<Lhs const &>() <=> std::declval<Rhs const &>());
  }  // namespace small_vectors::inline v5_0::exceptdecl

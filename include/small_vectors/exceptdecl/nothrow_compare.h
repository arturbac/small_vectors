#pragma once
#include <iterator>
#include <type_traits>
#include <utility>

namespace small_vectors::inline v3_3::exceptdecl
  {
///\brief the search dereferences the iterator and calls the comparison with the element and the searched value without
/// exception
template<typename Compare, typename Iterator, typename Value>
concept nothrow_compare = noexcept(*std::declval<Iterator &>())
                          and std::is_nothrow_invocable_v<Compare &, std::iter_reference_t<Iterator>, Value const &>;
  }  // namespace small_vectors::inline v3_3::exceptdecl

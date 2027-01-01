#pragma once
#include <small_vectors/exceptdecl/nothrow_emplace.h>
#include <type_traits>

namespace small_vectors::inline v3_3::exceptdecl
  {
///\brief insert from iterators in the free space does what emplace does and also assigns the new elements from the
/// reference of the source iterator
template<typename T, typename Reference>
concept nothrow_insert = nothrow_emplace<T, Reference> and std::is_nothrow_assignable_v<T &, Reference>;
  }  // namespace small_vectors::inline v3_3::exceptdecl

#pragma once
#include <small_vectors/exceptdecl/nothrow_relocatable.h>
#include <type_traits>

namespace small_vectors::inline v3_3::exceptdecl
  {
///\brief the move assignment of the storage does not throw: the elements relocate without exception or the fallback
/// copy does not throw
template<typename T>
concept nothrow_relocatable_or_copyable = nothrow_relocatable<T> or std::is_nothrow_copy_constructible_v<T>;
  }  // namespace small_vectors::inline v3_3::exceptdecl

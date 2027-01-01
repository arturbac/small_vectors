#pragma once
#include <small_vectors/exceptdecl/nothrow_relocatable.h>
#include <type_traits>

namespace small_vectors::inline v3_3::exceptdecl
  {
///\brief resize and appending of default constructed elements: the old elements relocate without exception and the
/// new ones are default constructed without exception
template<typename T>
concept nothrow_relocatable_default_constructible
  = nothrow_relocatable<T> and std::is_nothrow_default_constructible_v<T>;
  }  // namespace small_vectors::inline v3_3::exceptdecl

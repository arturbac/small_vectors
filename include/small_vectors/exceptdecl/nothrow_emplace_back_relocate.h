#pragma once
#include <small_vectors/exceptdecl/nothrow_emplace_back.h>
#include <small_vectors/exceptdecl/nothrow_relocatable.h>

namespace small_vectors::inline v5_0::exceptdecl
  {
///\brief emplace_back that can reallocate: constructs the new element from Args and relocates the old elements to the
/// new storage
template<typename T, typename... Args>
concept nothrow_emplace_back_relocate = nothrow_emplace_back<T, Args...> and nothrow_relocatable<T>;
  }  // namespace small_vectors::inline v5_0::exceptdecl

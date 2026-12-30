// SPDX-FileCopyrightText: 2026 Artur Bać
// SPDX-License-Identifier: MIT
// SPDX-PackageHomePage: https://github.com/arturbac/small_vectors

#pragma once

#include <small_vectors/version.h>
#include <type_traits>

namespace small_vectors::inline v3_3
  {
///\brief function object type of small_vectors::tied_to
/// An object, not a function: argument dependent lookup never finds it, so an unqualified tied_to of another library
/// called with arguments of small_vectors types is not ambiguous with it.
struct tied_to_fn
  {
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunknown-warning-option"
#pragma clang diagnostic ignored "-Wlifetime-safety-lifetimebound-violation"
#endif
  template<typename value_type, typename owner_type>
  [[nodiscard]]
  constexpr auto operator()(
    owner_type const & owner [[clang::lifetimebound]], value_type value [[clang::lifetimebound]]
  ) const noexcept(std::is_nothrow_move_constructible_v<value_type>) -> value_type
    {
    static_cast<void>(owner);
    return value;
    }
#ifdef __clang__
#pragma clang diagnostic pop
#endif
  };

///\brief returns \p value and ties its lifetime to \p owner
/// For storage that the lifetime analysis of clang can not follow: std::launder, memory from the heap, a view built
/// from a pointer and a size. The caller guarantees that \p value lives no longer than \p owner: the analysis is told,
/// not asked. Call it qualified, as small_vectors::tied_to.
inline constexpr tied_to_fn tied_to{};
  }  // namespace small_vectors::inline v3_3

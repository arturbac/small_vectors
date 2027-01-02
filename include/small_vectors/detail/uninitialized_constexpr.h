#pragma once
#include <small_vectors/version.h>
#include <small_vectors/utils/utility_cxx20.h>
#include <small_vectors/concepts/concepts.h>
#include <small_vectors/exceptdecl/nothrow_range_swappable.h>
#include <memory>
#include <concepts>
#include <iterator>
#include <cstddef>
#include <cstring>
#include <cassert>
#include <algorithm>

namespace small_vectors::inline v5_0::detail
  {
template<typename iterator_type>
using iterator_value_type_t = std::iter_value_t<iterator_type>;

///\return distance for growing valid range of iterator pair
template<concepts::unsigned_arithmetic_integral size_type, typename iterator>
inline constexpr auto udistance(iterator first, iterator last) noexcept
  {
  return static_cast<size_type>(std::distance(first, last));
  }

template<concepts::unsigned_arithmetic_integral size_type, typename iterator>
  requires(not concepts::unsigned_arithmetic_integral<iterator>)
inline constexpr auto unext(iterator ptr [[clang::lifetimebound]], size_type offset) noexcept
  {
  std::advance(ptr, static_cast<ptrdiff_t>(offset));
  return ptr;
  }

/// std::move_iterator is not known to the lifetime analysis of clang, so its result can not be tied to the argument
template<concepts::unsigned_arithmetic_integral size_type, typename iterator>
inline constexpr auto unext(std::move_iterator<iterator> ptr, size_type offset) noexcept
  { return std::next(ptr, static_cast<ptrdiff_t>(offset)); }

template<concepts::unsigned_arithmetic_integral size_type, typename iterator>
  requires(not concepts::unsigned_arithmetic_integral<iterator>)
inline constexpr auto uprev(iterator ptr [[clang::lifetimebound]], size_type offset) noexcept
  {
  std::advance(ptr, -static_cast<ptrdiff_t>(offset));
  return ptr;
  }

///\brief no implicit convertion sum
template<concepts::unsigned_arithmetic_integral size_type, concepts::unsigned_arithmetic_integral... Args>
inline constexpr auto nic_sum(size_type first, Args... args) noexcept -> size_type
  {
  if constexpr(sizeof...(Args) != 0u)
    return static_cast<size_type>(first + nic_sum(args...));
  return static_cast<size_type>(first);
  }

///\brief no implicit convertion sub
template<concepts::unsigned_arithmetic_integral size_type, concepts::unsigned_arithmetic_integral osize_type>
inline constexpr auto nic_sub(size_type first, osize_type second) noexcept -> size_type
  {
  return static_cast<size_type>(first - second);
  }

template<concepts::iterator InputIterator, typename size_type>
  requires requires {
    requires std::is_nothrow_destructible_v<typename std::iterator_traits<InputIterator>::value_type>;
    requires concepts::unsigned_arithmetic_integral<size_type>;
    requires not std::is_trivially_destructible_v<typename std::iterator_traits<InputIterator>::value_type>;
  }
inline constexpr void destroy_range(InputIterator data, size_type first, size_type last) noexcept
  {
  std::destroy(unext(data, first), unext(data, last));
  }

///\brief used for unwinding already moved/copied range after exeption is throw in used move/copy operator
template<bool use_nothrow, typename InputIt>
struct range_unwinder
  {
  using value_type = typename std::iterator_traits<InputIt>::value_type;
  static constexpr bool skip_unwind = use_nothrow or std::is_trivially_destructible_v<value_type>;
  InputIt first_res_, last_;

  constexpr range_unwinder(InputIt first_res [[clang::lifetimebound]]) noexcept :
      first_res_{first_res},
      last_{first_res}
    {
    }

  constexpr void release() noexcept
    {
    if constexpr(not skip_unwind)
      first_res_ = last_;
    }

  constexpr ~range_unwinder() noexcept
    {
    if constexpr(not skip_unwind)
      if(first_res_ != last_)
        std::destroy(first_res_, last_);
    }
  };

template<typename value_type>
constexpr void
  uninitialized_default_construct(value_type * store) noexcept(std::is_nothrow_default_constructible_v<value_type>)
  {
  if(std::is_constant_evaluated())
    std::construct_at(store);
  else
    ::new(store) value_type;
  }

template<typename value_type>
constexpr void
  uninitialized_value_construct(value_type * store) noexcept(std::is_nothrow_default_constructible_v<value_type>)
  {
  std::construct_at(store);
  }

template<typename iterator>
inline constexpr void uninitialized_default_construct(
  iterator first, iterator last
) noexcept(std::is_nothrow_constructible_v<iterator_value_type_t<iterator>>)
  {
  if(std::is_constant_evaluated())
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(; first != last; ++first) std::construct_at(std::addressof(*first));
    small_vectors_clang_unsafe_buffer_usage_end  //
    }
  else
    std::uninitialized_default_construct(first, last);
  }

template<typename iterator, typename size_type>
inline constexpr void uninitialized_value_construct_n(
  iterator first, size_type count
) noexcept(std::is_nothrow_constructible_v<iterator_value_type_t<iterator>>)
  {
  if(std::is_constant_evaluated())
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(size_type ix{}; ix != count; ++ix) std::construct_at(std::addressof(first[ix]));
    small_vectors_clang_unsafe_buffer_usage_end  //
    }
  else
    std::uninitialized_value_construct_n(first, count);
  }

template<typename iterator>
inline constexpr auto uninitialized_value_construct(
  iterator first, iterator last [[clang::lifetimebound]]
) noexcept(std::is_nothrow_constructible_v<iterator_value_type_t<iterator>>)
  {
  if(std::is_constant_evaluated())
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(; first != last; ++first) std::construct_at(std::addressof(*first));
    small_vectors_clang_unsafe_buffer_usage_end  //
    }
  else
    std::uninitialized_value_construct(first, last);
  return last;
  }

/// each element is a copy of the lvalue fill_value, so noexcept comes from the copy, not from the default constructor
template<typename iterator>
inline constexpr auto uninitialized_fill(
  iterator first, iterator last, iterator_value_type_t<iterator> fill_value
) noexcept(std::is_nothrow_constructible_v<iterator_value_type_t<iterator>, iterator_value_type_t<iterator> &>)
  -> iterator
  {
  constexpr bool use_nothrow
    = std::is_nothrow_constructible_v<iterator_value_type_t<iterator>, iterator_value_type_t<iterator> &>;
  using unwind = range_unwinder<use_nothrow, iterator>;
  unwind cur{first};
  small_vectors_clang_unsafe_buffer_usage_begin  //
    for(; cur.last_ != last; (void)++cur.last_) std::construct_at(std::addressof(*cur.last_), fill_value);
  small_vectors_clang_unsafe_buffer_usage_end  //
    cur.release();
  return cur.last_;
  }

template<typename InputIterator>
inline constexpr decltype(auto) deref_iter(InputIterator iter) noexcept
  {
  return *iter;
  }

template<typename InputIterator>
inline constexpr auto && deref_iter(std::move_iterator<InputIterator> iter) noexcept
  {
  return std::move(*iter);
  }

template<typename Iter>
concept contiguous_iterator_with_trivialy_copy_constructible
  = std::contiguous_iterator<Iter> && std::is_trivially_copy_constructible_v<std::iter_value_t<Iter>>;

template<concepts::iterator InputIterator, std::integral size_type, concepts::forward_iterator ForwardIterator>
inline auto uninitialized_trivial_memcpy(InputIterator first, size_type count, ForwardIterator result)
  -> ForwardIterator
  {
  static constexpr auto elem_size{sizeof(std::iter_value_t<InputIterator>)};
  if constexpr(std::contiguous_iterator<InputIterator> and std::contiguous_iterator<ForwardIterator>)
    {
    if(count > 0)
      {
      small_vectors_clang_unsafe_buffer_usage_begin  //
        assert(std::addressof(*first) != nullptr);
      assert(std::addressof(*result) != nullptr);
      std::memcpy(
        static_cast<void *>(std::addressof(*result)),
        static_cast<void const *>(std::addressof(*first)),
        elem_size * std::size_t(count)
      );
      small_vectors_clang_unsafe_buffer_usage_end  //
      }
    return std::next(result, ptrdiff_t(count));
    }
  else
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(; count > 0; --count, (void)++first, ++result)
        std::memcpy(std::addressof(*result), std::addressof(*first), elem_size);
    small_vectors_clang_unsafe_buffer_usage_end  //
      return result;
    }
  }

// -------------------------------
// -- uninitialized_copy --

/// an element of the destination is constructed from *source, which can be of another type (char const * into
/// std::string), so noexcept and the unwinding come from that construction, not from the copy of the source type
template<typename InputIterator, typename OutputIterator>
inline constexpr bool is_nothrow_constructible_from_iter_v
  = std::is_nothrow_constructible_v<std::iter_value_t<OutputIterator>, std::iter_reference_t<InputIterator>>;

// memmove copies bytes, so it is only for the same value type of the source and the destination;
// a source of another type (uint8_t into uint32_t) needs the conversion of each element
template<typename InputIterator, typename OutputIterator>
concept trivially_copy_constructible_same_type
  = contiguous_iterator_with_trivialy_copy_constructible<InputIterator>
    && contiguous_iterator_with_trivialy_copy_constructible<OutputIterator>
    && std::same_as<std::iter_value_t<InputIterator>, std::iter_value_t<OutputIterator>>;

template<
  contiguous_iterator_with_trivialy_copy_constructible InputIterator,
  std::integral Size,
  contiguous_iterator_with_trivialy_copy_constructible OutputIterator>
  requires std::same_as<std::iter_value_t<InputIterator>, std::iter_value_t<OutputIterator>>
inline auto uninitialized_copy_n_impl(InputIterator first, Size count, OutputIterator out) -> OutputIterator
  {
  static constexpr auto elem_size{sizeof(std::iter_value_t<InputIterator>)};
  if(count > 0)
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      assert(std::addressof(*first) != nullptr);
    assert(std::addressof(*out) != nullptr);
    std::memmove(
      static_cast<void *>(std::addressof(*out)),
      static_cast<void const *>(std::addressof(*first)),
      elem_size * std::size_t(count)
    );
    small_vectors_clang_unsafe_buffer_usage_end  //
    }
  return std::next(out, ptrdiff_t(count));
  }

template<concepts::input_iterator InputIterator, std::integral Size, concepts::forward_iterator ForwardIterator>
inline auto uninitialized_copy_n_impl(InputIterator first, Size count, ForwardIterator result)
  {
  static_assert(not trivially_copy_constructible_same_type<InputIterator, ForwardIterator>);
  constexpr bool use_nothrow = is_nothrow_constructible_from_iter_v<InputIterator, ForwardIterator>;
  using unwind = range_unwinder<use_nothrow, ForwardIterator>;
  unwind cur{result};
  small_vectors_clang_unsafe_buffer_usage_begin  //
    for(; count > 0; --count, (void)++first, ++cur.last_) std::construct_at(std::addressof(*cur.last_), *first);
  small_vectors_clang_unsafe_buffer_usage_end  //
    cur.release();
  return cur.last_;
  }

template<
  contiguous_iterator_with_trivialy_copy_constructible InputIterator,
  contiguous_iterator_with_trivialy_copy_constructible OutputIterator>
inline auto uninitialized_copy_impl(InputIterator first, InputIterator last, OutputIterator out)
  {
  std::size_t const number_of_elems{std::size_t(last - first)};
  return uninitialized_copy_n_impl(first, number_of_elems, out);
  }

template<concepts::input_iterator InputIterator, concepts::forward_iterator ForwardIterator>
inline auto uninitialized_copy_impl(InputIterator first, InputIterator last, ForwardIterator result)
  {
  static_assert(!(
    contiguous_iterator_with_trivialy_copy_constructible<InputIterator>
    && contiguous_iterator_with_trivialy_copy_constructible<ForwardIterator>
  ));
  constexpr bool use_nothrow = is_nothrow_constructible_from_iter_v<InputIterator, ForwardIterator>;
  using unwind = range_unwinder<use_nothrow, ForwardIterator>;
  unwind cur{result};
  small_vectors_clang_unsafe_buffer_usage_begin  //
    for(; first != last; ++first, (void)++cur.last_) std::construct_at(std::addressof(*cur.last_), *first);
  small_vectors_clang_unsafe_buffer_usage_end  //
    cur.release();
  return cur.last_;
  }

template<concepts::input_iterator InputIterator, concepts::forward_iterator ForwardIterator>
inline constexpr auto uninitialized_copy(
  InputIterator first, InputIterator last, ForwardIterator result
) noexcept(is_nothrow_constructible_from_iter_v<InputIterator, ForwardIterator>) -> ForwardIterator
  {
  if(std::is_constant_evaluated())
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(; first != last; ++first, (void)++result) std::construct_at(std::addressof(*result), *first);
    small_vectors_clang_unsafe_buffer_usage_end  //
      return result;
    }
  else
    return uninitialized_copy_impl(first, last, result);
  }

template<concepts::input_iterator InputIterator, std::integral Size, concepts::forward_iterator ForwardIterator>
inline constexpr void uninitialized_copy_n(
  InputIterator first, Size count, ForwardIterator result
) noexcept(is_nothrow_constructible_from_iter_v<InputIterator, ForwardIterator>)
  {
  if(std::is_constant_evaluated())
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(; count > 0; --count, (void)++first, ++result) std::construct_at(std::addressof(*result), *first);
    small_vectors_clang_unsafe_buffer_usage_end  //
    }
  else
    uninitialized_copy_n_impl(first, count, result);
  }

// -------------------------------
// -- uninitialized_move --

template<typename Iter>
concept contiguous_iterator_with_trivialy_move_constructible
  = std::contiguous_iterator<Iter> && std::is_trivially_move_constructible_v<std::iter_value_t<Iter>>;

template<
  contiguous_iterator_with_trivialy_move_constructible InputIterator,
  contiguous_iterator_with_trivialy_move_constructible OutputIterator>
inline auto uninitialized_move_impl(InputIterator first, InputIterator last, OutputIterator out)
  {
  std::size_t const number_of_elems{std::size_t(last - first)};
  return uninitialized_copy_n_impl(first, number_of_elems, out);
  }

template<concepts::input_iterator InputIterator, concepts::forward_iterator ForwardIterator>
inline auto uninitialized_move_impl(InputIterator first, InputIterator last, ForwardIterator result)
  {
  static_assert(!(
    contiguous_iterator_with_trivialy_move_constructible<InputIterator>
    && contiguous_iterator_with_trivialy_move_constructible<ForwardIterator>
  ));
  constexpr bool use_nothrow = std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>;
  using unwind = range_unwinder<use_nothrow, ForwardIterator>;
  unwind cur{result};
  small_vectors_clang_unsafe_buffer_usage_begin  //
    for(; first != last; ++first, (void)++cur.last_) std::construct_at(std::addressof(*cur.last_), std::move(*first));
  small_vectors_clang_unsafe_buffer_usage_end  //
    cur.release();
  return cur.last_;
  }

template<
  contiguous_iterator_with_trivialy_move_constructible InputIterator,
  std::integral Size,
  contiguous_iterator_with_trivialy_move_constructible OutputIterator>
inline auto uninitialized_move_n_impl(InputIterator first, Size count, OutputIterator out)
  {
  return uninitialized_copy_n_impl(first, count, out);
  }

template<concepts::input_iterator InputIterator, std::integral Size, concepts::forward_iterator ForwardIterator>
auto uninitialized_move_n_impl(InputIterator first, Size count, ForwardIterator result)
  {
  static_assert(!(
    contiguous_iterator_with_trivialy_move_constructible<InputIterator>
    && contiguous_iterator_with_trivialy_move_constructible<ForwardIterator>
  ));
  constexpr bool use_nothrow = std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>;
  using unwind = range_unwinder<use_nothrow, ForwardIterator>;
  unwind cur{result};
  small_vectors_clang_unsafe_buffer_usage_begin  //
    for(; count > 0; --count, (void)++first, ++cur.last_)
      std::construct_at(std::addressof(*cur.last_), std::move(*first));
  small_vectors_clang_unsafe_buffer_usage_end  //
    cur.release();
  return cur.last_;
  }

template<concepts::input_iterator InputIterator, concepts::forward_iterator ForwardIterator>
inline constexpr void uninitialized_move(
  InputIterator first, InputIterator last, ForwardIterator result
) noexcept(std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>)
  {
  if(std::is_constant_evaluated())
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(; first != last; ++first, (void)++result) std::construct_at(std::addressof(*result), std::move(*first));
    small_vectors_clang_unsafe_buffer_usage_end  //
    }
  else
    uninitialized_move_impl(first, last, result);
  }

template<concepts::input_iterator InputIterator, std::integral Size, concepts::forward_iterator ForwardIterator>
inline constexpr void uninitialized_move_n(
  InputIterator first, Size count, ForwardIterator result
) noexcept(std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>)
  {
  if(std::is_constant_evaluated())
    {
    small_vectors_clang_unsafe_buffer_usage_begin  //
      for(; count > 0; --count, (void)++first, ++result) std::construct_at(std::addressof(*result), std::move(*first));
    small_vectors_clang_unsafe_buffer_usage_end  //
    }
  else
    uninitialized_move_n_impl(first, count, result);
  }

template<typename iterator>
inline constexpr bool move_if_noexcept_cond
  = std::is_nothrow_move_constructible_v<iterator> || !std::is_copy_constructible_v<iterator>;

template<typename iterator>
inline constexpr auto make_move_if_noexcept_iterator(iterator it)
  {
  using value_type = typename std::iterator_traits<iterator>::value_type;
  using return_type = std::conditional_t<move_if_noexcept_cond<value_type>, std::move_iterator<iterator>, iterator>;
  return return_type(it);
  }

template<typename value_type>
inline constexpr auto make_move_if_noexcept_iterator(value_type * it)
  {
  using return_type
    = std::conditional_t<move_if_noexcept_cond<value_type>, std::move_iterator<value_type *>, value_type const *>;
  return return_type(it);
  }

// for strong exception guarantee
// https://en.cppreference.com/w/cpp/utility/move_if_noexcept
template<concepts::input_iterator InputIterator, std::integral size_type, concepts::forward_iterator ForwardIterator>
inline constexpr void uninitialized_move_if_noexcept_n(
  InputIterator first, size_type count, ForwardIterator result
) noexcept(std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>)
  {
  constexpr bool use_nothrow = std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>;
  if constexpr(use_nothrow)
    uninitialized_move_n(first, count, result);
  else
    uninitialized_copy_n(first, count, result);
  }

// -------------------------------
// -- uninitialized_relocate --

template<concepts::iterator InputIterator, std::integral size_type, concepts::forward_iterator ForwardIterator>
  requires(
    concepts::is_trivially_relocatable<iterator_value_type_t<InputIterator>>
    or std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>
  )
inline constexpr void uninitialized_relocate_n(InputIterator first, size_type count, ForwardIterator result) noexcept
  {
  using value_type = iterator_value_type_t<InputIterator>;
  if(std::is_constant_evaluated())
    {
    uninitialized_move_n(first, count, result);
    if constexpr(not concepts::trivially_destructible_after_move<value_type>)
      destroy_range(first, size_type(0u), count);
    }
  else
    {
    if constexpr(concepts::is_trivially_relocatable<value_type>)
      uninitialized_trivial_memcpy(first, count, result);
    else
      {
      uninitialized_move_n(first, count, result);
      if constexpr(not concepts::trivially_destructible_after_move<value_type>)
        destroy_range(first, size_type(0u), count);
      }
    }
  }

///\brief relocation of a type without a nothrow relocation: a copyable type is copied, so a throw leaves the sources
/// unchanged (strong guarantee); a move only type is moved, so a throw leaves valid moved-from sources (basic
/// guarantee), as std::vector does with std::move_if_noexcept
template<concepts::iterator InputIterator, std::integral size_type, concepts::forward_iterator ForwardIterator>
inline constexpr void
  uninitialized_relocate_with_copy_n(InputIterator first, size_type count, ForwardIterator result) noexcept(
    move_if_noexcept_cond<iterator_value_type_t<InputIterator>>
      ? std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>
      : std::is_nothrow_copy_constructible_v<iterator_value_type_t<InputIterator>>
  )
  {
  using value_type = iterator_value_type_t<InputIterator>;
  if constexpr(move_if_noexcept_cond<value_type>)
    uninitialized_move_n(first, count, result);
  else
    uninitialized_copy_n(first, count, result);
  if constexpr(!std::is_trivially_destructible_v<value_type>)
    destroy_range(first, size_type(0u), count);
  }

template<concepts::iterator InputIterator, std::integral size_type, concepts::forward_iterator ForwardIterator>
inline constexpr void uninitialized_relocate_if_noexcept_n(
  InputIterator first, size_type count, ForwardIterator result
) noexcept(std::is_nothrow_move_constructible_v<iterator_value_type_t<InputIterator>>)
  {
  using value_type = iterator_value_type_t<InputIterator>;

  constexpr bool use_nothrow
    = concepts::is_trivially_relocatable<value_type> or std::is_nothrow_move_constructible_v<value_type>;
  if constexpr(use_nothrow)
    uninitialized_relocate_n(first, count, result);
  else
    uninitialized_relocate_with_copy_n(first, count, result);
  }

template<concepts::forward_iterator iterator, std::integral size_type>
inline constexpr void uninitialized_uneven_range_swap(
  iterator iter1, size_type size1, iterator iter2, size_type size2
) noexcept(exceptdecl::nothrow_range_swappable<iterator_value_type_t<iterator>>)
  {
  if(size1 > size2)
    {
    std::swap(iter1, iter2);
    std::swap(size1, size2);
    }
  small_vectors_clang_unsafe_buffer_usage_begin  //
    std::swap_ranges(iter1, iter1 + size1, iter2);
  uninitialized_relocate_if_noexcept_n(iter2 + size1, size_type(size2 - size1), iter1 + size1);
  small_vectors_clang_unsafe_buffer_usage_end  //
  }
  }  // namespace small_vectors::inline v5_0::detail


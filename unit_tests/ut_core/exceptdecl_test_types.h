#pragma once
#include <compare>
#include <cstddef>
#include <iterator>
#include <stdexcept>

// test types of the noexcept conditions (exceptdecl); each type can throw in exactly one operation, all other
// operations are noexcept
namespace exceptdecl_test_types
  {
struct throwing_move_t
  {
  int value{};
  throwing_move_t() noexcept = default;
  throwing_move_t(throwing_move_t const &) noexcept = default;
  throwing_move_t(throwing_move_t &&);
  auto operator=(throwing_move_t const &) noexcept -> throwing_move_t & = default;
  auto operator=(throwing_move_t &&) noexcept -> throwing_move_t & = default;
  ~throwing_move_t() = default;
  };

struct throwing_move_assign_t
  {
  int value{};
  throwing_move_assign_t() noexcept = default;
  throwing_move_assign_t(throwing_move_assign_t const &) noexcept = default;
  throwing_move_assign_t(throwing_move_assign_t &&) noexcept = default;
  auto operator=(throwing_move_assign_t const &) noexcept -> throwing_move_assign_t & = default;
  auto operator=(throwing_move_assign_t &&) -> throwing_move_assign_t &;
  ~throwing_move_assign_t() = default;
  };

struct throwing_copy_assign_t
  {
  int value{};
  throwing_copy_assign_t() noexcept = default;
  throwing_copy_assign_t(throwing_copy_assign_t const &) noexcept = default;
  throwing_copy_assign_t(throwing_copy_assign_t &&) noexcept = default;
  auto operator=(throwing_copy_assign_t const &) -> throwing_copy_assign_t &;
  auto operator=(throwing_copy_assign_t &&) noexcept -> throwing_copy_assign_t & = default;
  ~throwing_copy_assign_t() = default;
  };

struct throwing_copy_t
  {
  int value{};
  throwing_copy_t() noexcept = default;
  throwing_copy_t(throwing_copy_t const &);
  throwing_copy_t(throwing_copy_t &&) noexcept = default;
  auto operator=(throwing_copy_t const &) noexcept -> throwing_copy_t & = default;
  auto operator=(throwing_copy_t &&) noexcept -> throwing_copy_t & = default;
  ~throwing_copy_t() = default;
  };

// the only type with two throwing operations: the fallback of a throwing move is the copy, so the copy has to throw too
struct throwing_move_and_copy_t
  {
  int value{};
  throwing_move_and_copy_t() noexcept = default;
  throwing_move_and_copy_t(throwing_move_and_copy_t const &);
  throwing_move_and_copy_t(throwing_move_and_copy_t &&);
  auto operator=(throwing_move_and_copy_t const &) noexcept -> throwing_move_and_copy_t & = default;
  auto operator=(throwing_move_and_copy_t &&) noexcept -> throwing_move_and_copy_t & = default;
  ~throwing_move_and_copy_t() = default;
  };

struct throwing_default_t
  {
  int value{};
  throwing_default_t();
  throwing_default_t(throwing_default_t const &) noexcept = default;
  throwing_default_t(throwing_default_t &&) noexcept = default;
  auto operator=(throwing_default_t const &) noexcept -> throwing_default_t & = default;
  auto operator=(throwing_default_t &&) noexcept -> throwing_default_t & = default;
  ~throwing_default_t() = default;
  };

// swap found by argument dependent lookup throws
struct throwing_swap_t
  {
  int value{};
  throwing_swap_t() noexcept = default;
  throwing_swap_t(throwing_swap_t const &) noexcept = default;
  throwing_swap_t(throwing_swap_t &&) noexcept = default;
  auto operator=(throwing_swap_t const &) noexcept -> throwing_swap_t & = default;
  auto operator=(throwing_swap_t &&) noexcept -> throwing_swap_t & = default;
  ~throwing_swap_t() = default;
  friend void swap(throwing_swap_t &, throwing_swap_t &);
  };

// the move throws, but the type is declared trivially relocatable, so the containers relocate it by memory
struct relocatable_throwing_move_t
  {
  int value{};
  relocatable_throwing_move_t() noexcept = default;
  relocatable_throwing_move_t(relocatable_throwing_move_t const &) noexcept = default;
  relocatable_throwing_move_t(relocatable_throwing_move_t &&);
  auto operator=(relocatable_throwing_move_t const &) noexcept -> relocatable_throwing_move_t & = default;
  auto operator=(relocatable_throwing_move_t &&) noexcept -> relocatable_throwing_move_t & = default;
  ~relocatable_throwing_move_t() = default;
  };

consteval auto adl_decl_trivially_relocatable(relocatable_throwing_move_t const *) -> bool { return true; }

// comparison of an element with a value throws
struct throwing_less_t
  { auto operator()(int l, int r) const -> bool; };

// iterator over int whose comparisons == and <=> throw, all other operations are noexcept; the tests use it only in
// unevaluated operands, so the operations are declared without a definition
struct throwing_compare_iterator_t
  {
  using value_type = int;
  using difference_type = std::ptrdiff_t;

  auto operator*() const noexcept -> int &;
  auto operator++() noexcept -> throwing_compare_iterator_t &;
  auto operator++(int) noexcept -> throwing_compare_iterator_t;

  friend auto operator==(throwing_compare_iterator_t const &, throwing_compare_iterator_t const &) -> bool;
  friend auto operator<=>(throwing_compare_iterator_t const &, throwing_compare_iterator_t const &)
    -> std::strong_ordering;
  };

// int copies without exception, the construction of the target from it can throw
struct throwing_from_int_t
  {
  int value{};
  throwing_from_int_t() noexcept = default;
  explicit throwing_from_int_t(int v);
  throwing_from_int_t(throwing_from_int_t const &) noexcept = default;
  throwing_from_int_t(throwing_from_int_t &&) noexcept = default;
  auto operator=(throwing_from_int_t const &) noexcept -> throwing_from_int_t & = default;
  auto operator=(throwing_from_int_t &&) noexcept -> throwing_from_int_t & = default;
  ~throwing_from_int_t() = default;
  };

// run time tests: construction noexcept, copy and move assignment throw when assignments_left reaches 0
struct counted_throwing_assign_t
  {
  // number of assignments that succeed before the next one throws, set by the test
  static inline int assignments_left{1'000'000};
  // number of living objects
  static inline int alive{};
  int value{};

  counted_throwing_assign_t() noexcept { ++alive; }

  counted_throwing_assign_t(counted_throwing_assign_t const & rh) noexcept : value{rh.value} { ++alive; }

  counted_throwing_assign_t(counted_throwing_assign_t && rh) noexcept : value{rh.value} { ++alive; }

  auto operator=(counted_throwing_assign_t const & rh) -> counted_throwing_assign_t &
    {
    count_assignment();
    value = rh.value;
    return *this;
    }

  auto operator=(counted_throwing_assign_t && rh) -> counted_throwing_assign_t &
    {
    count_assignment();
    value = rh.value;
    return *this;
    }

  ~counted_throwing_assign_t() { --alive; }

private:
  static auto count_assignment() -> void
    {
    if(assignments_left == 0)
      throw std::runtime_error{"counted_throwing_assign_t"};
    --assignments_left;
    }
  };

// run time tests: the construction from int always throws, all other operations are noexcept
struct counted_throwing_from_int_t
  {
  // number of living objects
  static inline int alive{};
  int value{};

  counted_throwing_from_int_t() noexcept { ++alive; }

  [[noreturn]]
  explicit counted_throwing_from_int_t(int)
    { throw std::runtime_error{"counted_throwing_from_int_t"}; }

  counted_throwing_from_int_t(counted_throwing_from_int_t const & rh) noexcept : value{rh.value} { ++alive; }

  counted_throwing_from_int_t(counted_throwing_from_int_t && rh) noexcept : value{rh.value} { ++alive; }

  auto operator=(counted_throwing_from_int_t const &) noexcept -> counted_throwing_from_int_t & = default;
  auto operator=(counted_throwing_from_int_t &&) noexcept -> counted_throwing_from_int_t & = default;

  ~counted_throwing_from_int_t() { --alive; }
  };

// run time tests: the move construction always throws, the copy construction and all other operations are noexcept
struct counted_throwing_move_t
  {
  // number of living objects
  static inline int alive{};
  int value{};

  counted_throwing_move_t() noexcept { ++alive; }

  counted_throwing_move_t(counted_throwing_move_t const & rh) noexcept : value{rh.value} { ++alive; }

  [[noreturn]]
  counted_throwing_move_t(counted_throwing_move_t &&)
    { throw std::runtime_error{"counted_throwing_move_t"}; }

  auto operator=(counted_throwing_move_t const &) noexcept -> counted_throwing_move_t & = default;
  auto operator=(counted_throwing_move_t &&) noexcept -> counted_throwing_move_t & = default;

  ~counted_throwing_move_t() { --alive; }
  };
  }  // namespace exceptdecl_test_types

// adapter_iterator takes every member type from std::iterator_traits, also iterator_concept, which the primary template
// does not give for a class
template<>
struct std::iterator_traits<exceptdecl_test_types::throwing_compare_iterator_t>
  {
  using value_type = int;
  using difference_type = std::ptrdiff_t;
  using pointer = int *;
  using reference = int &;
  using iterator_category = std::forward_iterator_tag;
  using iterator_concept = std::forward_iterator_tag;
  };

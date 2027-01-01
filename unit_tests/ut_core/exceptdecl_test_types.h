#pragma once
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
  }  // namespace exceptdecl_test_types

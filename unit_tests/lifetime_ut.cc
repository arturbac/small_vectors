// SPDX-FileCopyrightText: 2026 Artur Bać
// SPDX-License-Identifier: MIT
// SPDX-PackageHomePage: https://github.com/arturbac/small_vectors
#include <small_vectors/lifetime.h>
#include <small_vectors/basic_fixed_string.h>

#include <unit_test_core.h>
#include <array>
#include <concepts>
#include <span>
#include <string_view>
#include <type_traits>
#include <utility>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wglobal-constructors"
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif

using namespace boost::ut;
using namespace std::string_view_literals;

// tied_to returns the value unchanged, with its own type, and never throws for a value that moves without throwing.
namespace lifetime_test
  {
struct owner_t
  { std::array<char, 4> text{'a', 'b', 'c', 'd'}; };

constexpr auto view_of(owner_t const & owner [[clang::lifetimebound]]) noexcept -> std::string_view
  { return small_vectors::tied_to(owner, std::string_view{owner.text.data(), owner.text.size()}); }

constexpr owner_t owner_v{};
constexpr int value_v{42};

struct throwing_move_t
  {
  throwing_move_t() = default;
  throwing_move_t(throwing_move_t const &) = default;
  throwing_move_t(throwing_move_t &&) noexcept(false) = default;
  ~throwing_move_t() = default;
  auto operator=(throwing_move_t const &) -> throwing_move_t & = default;
  auto operator=(throwing_move_t &&) noexcept(false) -> throwing_move_t & = default;
  };

static_assert(view_of(owner_v) == "abcd"sv);
static_assert(view_of(owner_v).data() == owner_v.text.data());
static_assert(small_vectors::tied_to(owner_v, value_v) == value_v);
static_assert(std::same_as<decltype(small_vectors::tied_to(owner_v, value_v)), int>);
static_assert(std::same_as<decltype(small_vectors::tied_to(owner_v, owner_v.text.data())), char const *>);
static_assert(std::same_as<decltype(view_of(owner_v)), std::string_view>);
static_assert(
  std::same_as<decltype(small_vectors::tied_to(owner_v, std::span{owner_v.text})), std::span<char const, 4>>
);
static_assert(noexcept(small_vectors::tied_to(owner_v, std::string_view{})));
static_assert(not noexcept(small_vectors::tied_to(owner_v, std::declval<throwing_move_t>())));
  }  // namespace lifetime_test

// An unqualified tied_to of another library, called with an argument of a small_vectors type, chooses that library's
// function: small_vectors::tied_to is an object, so argument dependent lookup does not add it and the call is not
// ambiguous.
namespace other_library
  {
struct tied_marker_t
  {
  };

template<typename owner_type, typename value_type>
constexpr auto tied_to(owner_type const &, value_type const &) noexcept -> tied_marker_t
  { return {}; }

constexpr small_vectors::basic_fixed_string owner_v{"abcd"};

static_assert(std::same_as<decltype(tied_to(owner_v, owner_v)), tied_marker_t>);
static_assert(std::same_as<decltype(tied_to(owner_v, owner_v.view())), tied_marker_t>);
  }  // namespace other_library

static_assert(std::is_object_v<decltype(small_vectors::tied_to)>);

static suite<"lifetime_tied_to"> lifetime_tied_to = []
{
  using namespace lifetime_test;

  "tied_to returns the value"_test = []
  {
    owner_t const owner{};
    std::string_view const view{view_of(owner)};
    expect(view == "abcd"sv) << "the view has to show the text of the owner";
    expect(view.data() == owner.text.data()) << "the view has to point into the owner";
    expect(eq(view.size(), owner.text.size())) << "the view has to have as many characters as the owner";
  };

  "tied_to keeps a value of another type than the owner"_test = []
  {
    owner_t const owner{};
    int const value{small_vectors::tied_to(owner, value_v)};
    expect(eq(value, value_v)) << "tied_to has to return the value unchanged";
  };
};

auto main() -> int { return boost::ut::cfg<>.run(); }

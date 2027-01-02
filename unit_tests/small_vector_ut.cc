#include <small_vectors/small_vector.h>
#include <small_vectors/static_vector.h>
#include <small_vectors/basic_string.h>
#include <small_vectors/relocatable/std/vector.h>

// same gcc can fail building consteval complicated code, ex on ubuntu it reports nonsense while on gentoo there is no
// problem at all
#if defined(__GNUC__) && !defined(__clang__)
#define DISABLE_CONSTEVAL_TESTING
#endif

#include <unit_test_core.h>
#include <exceptdecl_test_types.h>
// #include <small_vectors/detail/gdb_pretty_printer.h>
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <memory>
#include <utility>
#include <array>
#include <iterator>

// Values of concepts::is_trivially_relocatable: the old clang builtin stays and the marker
// adl_decl_trivially_relocatable adds the vectors and strings of the library, also in gcc and also vectors without
// a buffer. A type that holds a vector as a member does not get the marker, so there the old builtin decides.
namespace relocation_trait
  {
#if defined(__has_builtin)
#if __has_builtin(__is_trivially_relocatable)
inline constexpr bool old_builtin{true};
#else
inline constexpr bool old_builtin{false};
#endif
#else
inline constexpr bool old_builtin{false};
#endif

using small_vectors::concepts::is_trivially_relocatable;

struct plain
  {
  int a;
  double b;
  };

// own move constructor, relocatable only for the old clang builtin through trivial_abi
struct [[clang::trivial_abi]] abi_own_move
  {
  int value{};

  abi_own_move() = default;

  abi_own_move(abi_own_move && other) noexcept : value{other.value} {}

  abi_own_move(abi_own_move const &) = delete;

  auto operator=(abi_own_move && other) noexcept -> abi_own_move &
    {
    value = other.value;
    return *this;
    }

  auto operator=(abi_own_move const &) -> abi_own_move & = delete;

  ~abi_own_move() {}
  };

// move constructor that may throw, relocatable only for the old clang builtin through trivial_abi
struct [[clang::trivial_abi]] abi_throwing_move
  {
  int value{};

  abi_throwing_move() = default;

  abi_throwing_move(abi_throwing_move && other) : value{other.value} {}

  abi_throwing_move(abi_throwing_move const &) = delete;

  auto operator=(abi_throwing_move && other) -> abi_throwing_move &
    {
    value = other.value;
    return *this;
    }

  auto operator=(abi_throwing_move const &) -> abi_throwing_move & = delete;

  ~abi_throwing_move() {}
  };

// type of a user marked as relocatable, its move constructor may throw
struct marked_throwing_move
  {
  int value{};

  marked_throwing_move() = default;

  marked_throwing_move(marked_throwing_move && other) : value{other.value} {}

  marked_throwing_move(marked_throwing_move const &) = delete;

  auto operator=(marked_throwing_move && other) -> marked_throwing_move &
    {
    value = other.value;
    return *this;
    }

  auto operator=(marked_throwing_move const &) -> marked_throwing_move & = delete;

  ~marked_throwing_move() {}
  };

consteval auto adl_decl_trivially_relocatable(marked_throwing_move const *) -> bool { return true; }

struct with_static_vector
  {
  small_vectors::static_vector<int, 4> values;
  int other;
  };

struct with_small_vector
  {
  small_vectors::small_vector<int, uint32_t> values;
  int other;
  };

template<typename value_type>
using static_type = small_vectors::static_vector<value_type, 4>;
// explicit buffer: the default one is empty for large elements such as std::string
template<typename value_type>
using small_type = small_vectors::small_vector<value_type, uint32_t, 4u>;
template<typename value_type>
using no_buffer_type = small_vectors::small_vector<value_type, uint32_t, 0u>;

static_assert(is_trivially_relocatable<int>);
static_assert(is_trivially_relocatable<plain>);
static_assert(is_trivially_relocatable<abi_own_move> == old_builtin);
static_assert(is_trivially_relocatable<marked_throwing_move>);

static_assert(is_trivially_relocatable<static_type<int>>);
static_assert(is_trivially_relocatable<small_type<int>>);
static_assert(is_trivially_relocatable<no_buffer_type<int>>);
static_assert(is_trivially_relocatable<static_type<static_type<int>>>);
static_assert(is_trivially_relocatable<small_type<marked_throwing_move>>);
static_assert(is_trivially_relocatable<small_type<abi_own_move>> == old_builtin);
static_assert(is_trivially_relocatable<no_buffer_type<std::string>>);
static_assert(is_trivially_relocatable<small_vectors::string>);
static_assert(is_trivially_relocatable<small_vectors::static_string<8>>);

static_assert(not is_trivially_relocatable<std::string>);
static_assert(not is_trivially_relocatable<std::vector<int>>);
static_assert(not is_trivially_relocatable<std::unique_ptr<int>>);
static_assert(not is_trivially_relocatable<static_type<std::string>>);
static_assert(not is_trivially_relocatable<small_type<std::string>>);

static_assert(is_trivially_relocatable<with_static_vector> == old_builtin);
static_assert(is_trivially_relocatable<with_small_vector> == old_builtin);

// the move constructor takes the relocation into account, as the move assignment does
static_assert(std::is_nothrow_move_constructible_v<static_type<marked_throwing_move>>);
static_assert(std::is_nothrow_move_constructible_v<small_type<marked_throwing_move>>);
static_assert(std::is_nothrow_move_constructible_v<no_buffer_type<marked_throwing_move>>);
static_assert(std::is_nothrow_move_constructible_v<static_type<abi_throwing_move>> == old_builtin);
static_assert(std::is_nothrow_move_constructible_v<small_type<abi_throwing_move>> == old_builtin);
static_assert(
  std::is_nothrow_move_constructible_v<static_type<abi_throwing_move>>
  == std::is_nothrow_move_assignable_v<static_type<abi_throwing_move>>
);
static_assert(
  std::is_nothrow_move_constructible_v<small_type<abi_throwing_move>>
  == std::is_nothrow_move_assignable_v<small_type<abi_throwing_move>>
);
  }  // namespace relocation_trait

namespace small_vectors
  {
static_assert(concepts::is_trivially_relocatable<trivially_relocatable>);
static_assert(not concepts::is_trivially_relocatable<not_trivially_relocatable>);

using detail::small_vector_storage_type;
using enum detail::small_vector_storage_type;
using enum detail::vector_outcome_e;

using constexpr_size_type_traits_list = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
using metatests::constexpr_test;
using metatests::run_consteval_test;
using metatests::run_constexpr_test;

//---------------------------------------------------------------------------------------------------------------------
template<typename size_type, typename value_type>
inline void dump_storage_info()
  {
  using st = detail::small_vector_storage<value_type, size_type>;
  std::cout << "size_type " << sizeof(size_type) << " value_type " << sizeof(value_type) << " "
            << "buffered_capacity " << unsigned(st::buffered_capacity) << "\n"
            << "struct size " << sizeof(st) << " storage size " << sizeof(typename st::storage_type) << "\n\n";
  }

template<typename size_type, typename value_type>
inline void dump_estorage_info()
  {
  using st = detail::small_vector_storage<value_type, size_type, 0u>;
  std::cout << "size_type " << sizeof(size_type) << " value_type " << sizeof(value_type) << " "
            << "buffered_capacity " << unsigned(st::buffered_capacity) << "\n"
            << "struct size " << sizeof(st) << " storage size " << sizeof(typename st::storage_type) << "\n\n";
  }

//---------------------------------------------------------------------------------------------------------------------
constexpr bool equal(auto const & result, auto const & expected) noexcept
  {
  return std::equal(begin(result), end(result), begin(expected), end(expected));
  }

//---------------------------------------------------------------------------------------------------------------------
constexpr small_vector_storage_type expected_istorage(auto capacity_req) noexcept
  {
  return capacity_req == 0u ? dynamic : buffered;
  }

//---------------------------------------------------------------------------------------------------------------------
template<typename size_type, typename value_type>
consteval bool test_storage_info(std::size_t e_struct_size, std::size_t e_buff_capacity)
  {
  using st = detail::small_vector_storage<value_type, size_type>;
  constexpr_test(sizeof(st) == e_struct_size);
  constexpr_test(st::buffered_capacity == e_buff_capacity);
  return true;
  }

static_assert(sizeof(void *) == 8, "thise tests are written for 64bit platform");

consteval bool consteval_test_small_vector_storage_size()
  {
  test_storage_info<uint8_t, uint8_t>(16, 14);
  test_storage_info<uint16_t, uint8_t>(16, 13);
  test_storage_info<uint32_t, uint8_t>(24, 19);
  test_storage_info<uint64_t, uint8_t>(32, 23);

  test_storage_info<uint8_t, uint16_t>(16, 7);
  test_storage_info<uint16_t, uint16_t>(16, 6);
  test_storage_info<uint32_t, uint16_t>(24, 9);
  test_storage_info<uint64_t, uint16_t>(32, 11);

  test_storage_info<uint8_t, uint32_t>(16, 3);
  test_storage_info<uint16_t, uint32_t>(16, 3);
  test_storage_info<uint32_t, uint32_t>(24, 4);
  test_storage_info<uint64_t, uint32_t>(32, 5);

  test_storage_info<uint8_t, uint64_t>(16, 1);
  test_storage_info<uint16_t, uint64_t>(16, 1);
  test_storage_info<uint32_t, uint64_t>(24, 2);
  test_storage_info<uint64_t, uint64_t>(32, 2);

  static_assert(sizeof(non_trivial) == 4);
  test_storage_info<uint8_t, non_trivial>(16, 3);
  test_storage_info<uint16_t, non_trivial>(16, 3);
  test_storage_info<uint32_t, non_trivial>(24, 4);
  test_storage_info<uint64_t, non_trivial>(32, 5);
  return true;
  }

struct struct_3_byte
  {
  uint8_t tst[3];
  };

struct struct_5_byte
  {
  uint8_t tst[5];
  };

using consteval_test_type_list
  = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t, struct_3_byte, struct_5_byte>;
using constexpr_test_type_list = metatests::type_list<
  uint8_t,
  uint16_t,
  uint32_t,
  uint64_t,
  struct_3_byte,
  struct_5_byte,
  non_trivial,
  non_trivial_ptr,
  non_trivial_ptr_except_copy,
  small_vector<uint64_t, uint32_t, 0>,
  small_vector<uint64_t, uint32_t, 4>,
  small_vector<non_trivial, uint32_t, 0>,
  small_vector<non_trivial, uint32_t, 4>,
  small_vector<non_trivial_ptr, uint32_t, 0>,
  small_vector<non_trivial_ptr, uint32_t, 4>>;
  }  // namespace small_vectors

using namespace small_vectors;
using namespace metatests;

static bool volatile vfalse{};

static bool test_failure() { return vfalse; }

int main()
  {
  test_result result;
  using boost::ut::operator""_test;
  using boost::ut::eq;
  using boost::ut::neq;

  result = constexpr_test(consteval_test_small_vector_storage_size());

  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_constr"_test = [&result]
  {
    auto fn_tmpl
      = []<typename value_type, typename size_type>(value_type const *, size_type const *) -> metatests::test_result
    {
      test_result tr;
        {
        constexpr auto capacity_req = at_least<value_type>(size_type(8));
        using st = small_vector<value_type, size_type, capacity_req>;
        st v;
        tr |= constexpr_test(size(v) == 0u) | constexpr_test(empty(v)) | constexpr_test(begin(v) == end(v))
              | constexpr_test(capacity(v) >= 8u) | constexpr_test(data(v) != nullptr);
        }
        {
        using st = small_vector<value_type, size_type, 0>;
        st v;
        tr |= constexpr_test(size(v) == 0u) | constexpr_test(empty(v)) | constexpr_test(begin(v) == end(v))
              | constexpr_test(capacity(v) == 0u) | constexpr_test(data(v) == nullptr);
        }
      return tr;
    };

    result |= run_consteval_test_dual<consteval_test_type_list, constexpr_size_type_traits_list>(fn_tmpl);
    result |= run_constexpr_test_dual<constexpr_test_type_list, constexpr_size_type_traits_list>(fn_tmpl);
  };
  result |= constexpr_test(!test_failure());
  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_emplace_back"_test = [&result]
  {
    auto constexpr_test_small_vector_emplace_back = []() -> metatests::test_result
    {
      using value_type = uint32_t;
      using st = small_vector<value_type, uint16_t, 3>;
      st v;
      test_result tr = constexpr_test(small_vectors::detail::growth(uint16_t(3), uint16_t(1)) == 7);

      auto res = emplace_back(v, 0xf5u);
      tr |= constexpr_test(res == 0xf5u) | constexpr_test(size(v) == 1u) | constexpr_test(!empty(v))
            | constexpr_test(begin(v) != end(v)) | constexpr_test(*begin(v) == 0xf5u) | constexpr_test(back(v) == 0xf5u)
            | constexpr_test(v.active_storage() == buffered);

      res = emplace_back(v, 0x15u);
        {
        std::array<value_type, 2> expected{0xf5u, 0x15u};
        tr |= constexpr_test(res == 0x15u) | constexpr_test(size(v) == 2u) | constexpr_test(!empty(v))
              | constexpr_test(begin(v) != end(v)) | constexpr_test(v.active_storage() == buffered)
              | constexpr_test(equal(v, expected));
        }

      res = emplace_back(v, 0x25u);
        {
        std::array<value_type, 3> expected{0xf5u, 0x15u, 0x25u};
        tr |= constexpr_test(res == 0x25u) | constexpr_test(size(v) == 3u) | constexpr_test(!empty(v))
              | constexpr_test(begin(v) != end(v)) | constexpr_test(v.active_storage() == buffered)
              | constexpr_test(equal(v, expected));
        }

        {
        res = emplace_back(v, 0x35u);
        std::array<value_type, 4> expected{0xf5u, 0x15u, 0x25u, 0x35u};
        tr |= constexpr_test(res == 0x35u) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == 4u) | constexpr_test(!empty(v)) | constexpr_test(begin(v) != end(v))
              | constexpr_test(equal(v, expected));
        }
        {
        res = emplace_back(v, 0x45u);
        std::array<value_type, 5> expected{0xf5u, 0x15u, 0x25u, 0x35u, 0x45u};
        tr |= constexpr_test(res == 0x45u) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == 5u) | constexpr_test(!empty(v)) | constexpr_test(begin(v) != end(v))
              | constexpr_test(equal(v, expected));
        }
        {
        res = emplace_back(v, 0x55u);
        std::array<value_type, 6> expected{0xf5u, 0x15u, 0x25u, 0x35u, 0x45u, 0x55u};
        tr |= constexpr_test(res == 0x55u) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == 6u) | constexpr_test(!empty(v)) | constexpr_test(begin(v) != end(v))
              | constexpr_test(equal(v, expected));
        }
        {
        res = emplace_back(v, 1u);
        std::array<value_type, 7> expected{0xf5u, 0x15u, 0x25u, 0x35u, 0x45u, 0x55u, 1u};
        tr |= constexpr_test(res == 1u) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == expected.size()) | constexpr_test(!empty(v))
              | constexpr_test(begin(v) != end(v)) | constexpr_test(equal(v, expected));
        }
        {
        res = emplace_back(v, 2u);
        std::array<value_type, 8> expected{0xf5u, 0x15u, 0x25u, 0x35u, 0x45u, 0x55u, 1u, 2u};
        tr |= constexpr_test(res == 2u) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == expected.size()) | constexpr_test(!empty(v))
              | constexpr_test(begin(v) != end(v)) | constexpr_test(equal(v, expected));
        }
        {
        res = emplace_back(v, 3u);
        std::array<value_type, 9> expected{0xf5u, 0x15u, 0x25u, 0x35u, 0x45u, 0x55u, 1u, 2u, 3u};
        tr |= constexpr_test(res == 3u) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == expected.size()) | constexpr_test(!empty(v))
              | constexpr_test(begin(v) != end(v)) | constexpr_test(equal(v, expected));
        }
      return tr;
    };

    result |= constexpr_test(constexpr_test_small_vector_emplace_back());
  };

  "test_small_vector_push_back"_test = [&result]
  {
    auto fn = []() -> metatests::test_result
    {
      using value_type = uint32_t;
      using st = small_vector<value_type, uint16_t, 3>;
      st v;

      v.push_back(value_type{1});

      constexpr_test(size(v) == 1);
      constexpr_test(v[0u] == 1);

      value_type const v2{2};
      v.push_back(v2);

      value_type v3{3};
      v.push_back(std::move(v3));
      constexpr_test(size(v) == 3);
      constexpr_test(v[0u] == 1);
      constexpr_test(v[1u] == 2);
      constexpr_test(v[2u] == 3);

      push_back(v, value_type{1});
      push_back(v, v2);
      v3 = 3;
      push_back(v, std::move(v3));
      constexpr_test(size(v) == 6);

      return {};
    };

    result |= constexpr_test(fn());
  };
  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_emplace_back_0"_test = [&result]
  {
    auto fn_tmpl = []() -> metatests::test_result
    {
      using value_type = uint32_t;
      using st = small_vector<value_type, uint16_t, 0u>;
      st v;
      test_result tr;
      auto res = emplace_back(v, 0xf5u);
      tr |= constexpr_test(res == 0xf5u) | constexpr_test(size(v) == 1u) | constexpr_test(!empty(v))
            | constexpr_test(begin(v) != end(v)) | constexpr_test(*begin(v) == 0xf5u) | constexpr_test(back(v) == 0xf5u)
            | constexpr_test(v.active_storage() == dynamic);

      res = emplace_back(v, 0x15u);
        {
        std::array<value_type, 2> expected{0xf5u, 0x15u};
        tr |= constexpr_test(res == 0x15u) | constexpr_test(size(v) == 2u) | constexpr_test(!empty(v))
              | constexpr_test(begin(v) != end(v)) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(equal(v, expected));
        }

      res = emplace_back(v, 0x25u);
        {
        std::array<value_type, 3> expected{0xf5u, 0x15u, 0x25u};
        tr |= constexpr_test(res == 0x25u) | constexpr_test(size(v) == 3u) | constexpr_test(!empty(v))
              | constexpr_test(begin(v) != end(v)) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(equal(v, expected));
        }
      return tr;
    };

    result |= constexpr_test(fn_tmpl());
  };

  "test_small_vector_push_back_0"_test = [&result]
  {
    auto fn = []() -> metatests::test_result
    {
      using value_type = uint32_t;
      using st = small_vector<value_type, uint16_t, 0u>;
      st v;

      v.push_back(value_type{1});

      constexpr_test(size(v) == 1);
      constexpr_test(v[0u] == 1);

      value_type const v2{2};
      v.push_back(v2);

      value_type v3{3};
      v.push_back(std::move(v3));
      constexpr_test(size(v) == 3);
      constexpr_test(v[0u] == 1);
      constexpr_test(v[1u] == 2);
      constexpr_test(v[2u] == 3);

      push_back(v, value_type{1});
      push_back(v, v2);
      v3 = 3;
      push_back(v, std::move(v3));
      constexpr_test(size(v) == 6);

      return {};
    };

    result |= constexpr_test(fn());
  };
  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_emplace_back_tmpl"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values{};
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      //   constexpr size_type capacity_req =at_least<value_type>(size_type(4));
      using st = small_vector<value_type, size_type, capacity_req>;
      st v;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());
      for(size_type s{}; s != capacity_req; ++s)
        {
        auto res = emplace_back(v, test_values[s]);
        tr |= constexpr_test(res == test_values[s])
              | constexpr_test(v.active_storage() == expected_istorage(capacity_req)) | constexpr_test(size(v) == s + 1)
              | constexpr_test(!empty(v));
        std::span expected{test_values.data(), s + 1u};
        tr |= constexpr_test(equal(v, expected)) | constexpr_test(back(v) == test_values[s]);
        }
      for(size_type s{capacity_req}; s != first_growth; ++s)
        {
        auto res = emplace_back(v, test_values[s]);
        tr |= constexpr_test(res == test_values[s]) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == s + 1) | constexpr_test(!empty(v));
        std::span expected{test_values.data(), s + 1u};
        tr |= constexpr_test(equal(v, expected)) | constexpr_test(back(v) == test_values[s]);
        }
      //   dump(v);
      for(size_type s{first_growth}; s != (second_growth + 1u); ++s)
        {
        auto res = emplace_back(v, test_values[s]);
        tr |= constexpr_test(res == test_values[s]) | constexpr_test(v.active_storage() == dynamic)
              | constexpr_test(size(v) == s + 1) | constexpr_test(!empty(v));
        std::span expected{test_values.data(), s + 1u};
        //     dump(expected);
        //     dump(v);
        tr |= constexpr_test(equal(v, expected)) | constexpr_test(back(v) == test_values[s]);
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };
  static_assert(concepts::is_trivially_relocatable<small_vector<int64_t, uint32_t, 10u>>);
  static_assert(
    concepts::is_trivially_relocatable<small_vector<non_trivial, uint32_t, 10u>>
    == __has_builtin(__is_trivially_relocatable)
  );

  static_assert(concepts::is_trivially_relocatable<trivially_relocatable>);
  static_assert(not concepts::is_trivially_relocatable<not_trivially_relocatable>);
  static_assert(not concepts::is_trivially_relocatable<small_vector<not_trivially_relocatable, uint32_t, 64u>>);

  "test_small_vector_relocation_of_small_vector"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values{};
      std::iota(begin(test_values), end(test_values), value_type(1));
      using sst = small_vector<value_type, size_type, capacity_req>;
      using st = small_vector<sst, size_type, 1>;

      std::span sv0{test_values.begin(), std::next(test_values.begin(), 1)};
      std::span sv1{test_values.begin(), std::next(test_values.begin(), 5)};
      std::span sv2{test_values.begin() + 5, std::next(test_values.begin(), 25)};
      std::span sv3{test_values.begin() + 15, std::next(test_values.begin(), 45)};

      sst v0{sv0.begin(), sv0.end()};
      sst v1{sv1.begin(), sv1.end()};
      sst v2{sv2.begin(), sv2.end()};
      sst v3{sv3.begin(), sv3.end()};
      st v;
      v.emplace_back(std::move(v0));
      v.emplace_back(std::move(v1));
      v.emplace_back(std::move(v2));
      v.emplace_back(std::move(v3));
      v.reserve(120);
      v.resize(5);
      constexpr_test(v.size() == 5u);
      constexpr_test(std::ranges::equal(v[0u], sv0));
      constexpr_test(std::ranges::equal(v[1u], sv1));
      constexpr_test(std::ranges::equal(v[2u], sv2));
      constexpr_test(std::ranges::equal(v[3u], sv3));
      constexpr_test(v[4u].empty());
      return metatests::test_result{};
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };
  //---------------------------------------------------------------------------------------------------------------------
  // test for use with runtime asan to check proper unwinding and memory reclamation
  "small_vector_emplace_back_except"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;

      std::array<value_type, 127> test_values{};
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
        {
        st v;
        reserve(v, 4u);
        insert(v, begin(v), begin(test_values), std::next(begin(test_values), int(capacity(v))));
        tr |= require_throw<std::runtime_error>([&v]() { emplace_back(v, value_type(128)); });  //,

        value_type const cobj(128);
        tr |= require_throw<std::runtime_error>([&v, &cobj]() { emplace_back(v, cobj); });
        }
        {
        st v;
        reserve(v, 4u);
        insert(v, begin(v), begin(test_values), std::next(begin(test_values), int(capacity(v))));
        back(v).set_value(128);
        tr |= require_throw<std::runtime_error>([&v]() { emplace_back(v, value_type(1)); });
        back(v).set_value(128);
        value_type const cobj(1);
        tr |= require_throw<std::runtime_error>([&v, &cobj]() { emplace_back(v, cobj); });
        }
        {
        st v;
        reserve(v, 40u);
        insert(v, begin(v), begin(test_values), std::next(begin(test_values), int(capacity(v))));
        tr |= require_throw<std::runtime_error>([&v]() { emplace_back(v, value_type(128)); });

        value_type const cobj(128);
        tr |= require_throw<std::runtime_error>([&v, &cobj]() { emplace_back(v, cobj); });
        }
        {
        st v;
        reserve(v, 40u);
        insert(v, begin(v), begin(test_values), std::next(begin(test_values), int(capacity(v))));
        back(v).set_value(128);
        tr |= require_throw<std::runtime_error>([&v]() { emplace_back(v, value_type(1)); });
        back(v).set_value(128);
        value_type const cobj(1);
        tr |= require_throw<std::runtime_error>([&v, &cobj]() { emplace_back(v, cobj); });
        }
      return tr;
    };
    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<non_trivial_throwing<128>, non_trivial_throwing_copy<128>>;
    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_0);
  };
  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_erase_at_end"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;

      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      st v;

      constexpr size_type second_growth
        = small_vectors::detail::growth(small_vectors::detail::growth(capacity_req, size_type(1)), size_type(1));
      static_assert(second_growth + 1u < test_values.size());
      for(size_type s{}; s != second_growth; ++s)
        emplace_back(v, test_values[s]);
        {
        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == second_growth)
              | constexpr_test(!empty(v));
        std::span expected{test_values.data(), second_growth};
        tr |= constexpr_test(equal(v, expected));
        }
      for(size_type s{second_growth}; s > 1u; s -= 2)
        {
        auto it = erase_at_end(v, std::prev(end(v), 2));
        tr |= constexpr_test(it == end(v)) | constexpr_test(size(v) == s - 2);
        std::span expected{test_values.data(), s - 2u};
        tr |= constexpr_test(equal(v, expected));
        if(s > 2)
          tr |= constexpr_test(back(v) == test_values[s - 3u]);
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };

    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_pop_back"_test = [&result]
  {
    auto test_small_vector_pop_back_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                                             value_type const *, size_type const *, szreq_ic
                                           ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      st v;

      constexpr size_type second_growth
        = small_vectors::detail::growth(small_vectors::detail::growth(capacity_req, size_type(1)), size_type(1));
      static_assert(second_growth + 1u < test_values.size());
      for(size_type s{}; s != second_growth; ++s)
        emplace_back(v, test_values[s]);
        {
        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == second_growth)
              | constexpr_test(!empty(v));
        std::span expected{test_values.data(), second_growth};
        tr |= constexpr_test(equal(v, expected));
        }
      size_type curr_capacity{capacity(v)};
      for(size_type s{second_growth}; s != 0; --s)
        {
        pop_back(v);
        tr |= constexpr_test(size(v) == s - 1);
        std::span expected{test_values.data(), s - 1u};
        tr |= constexpr_test(equal(v, expected));
        tr |= constexpr_test(capacity(v) == curr_capacity);
        if(s > 1)
          tr |= constexpr_test(back(v) == test_values[s - 2u]);
        }
      return tr;
    };

    auto test_small_vector_pop_back_sz = [test_small_vector_pop_back_tmpl]<typename value_type, typename size_type>(
                                           value_type const * t, size_type const * u
                                         ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return test_small_vector_pop_back_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto test_small_vector_pop_back_0 = [test_small_vector_pop_back_tmpl]<typename value_type, typename size_type>(
                                          value_type const * t, size_type const * u
                                        ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return test_small_vector_pop_back_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(
      test_small_vector_pop_back_sz
    );
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(
      test_small_vector_pop_back_0
    );

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(
      test_small_vector_pop_back_sz
    );
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(
      test_small_vector_pop_back_0
    );
  };
  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_clear"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      st v;

      constexpr size_type second_growth
        = small_vectors::detail::growth(small_vectors::detail::growth(capacity_req, size_type(1)), size_type(1));
      static_assert(second_growth + 1u < test_values.size());
      for(size_type s{}; s != second_growth; ++s)
        emplace_back(v, test_values[s]);
        {
        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == second_growth)
              | constexpr_test(!empty(v));
        std::span expected{test_values.data(), second_growth};
        tr |= constexpr_test(equal(v, expected));
        }
      size_type curr_capacity{capacity(v)};
      clear(v);
      tr |= constexpr_test(capacity(v) == curr_capacity) | constexpr_test(size(v) == 0u) | constexpr_test(empty(v))
            | constexpr_test(v.active_storage() == dynamic);

      return tr;
    };
    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  // storage buffered is covered by static_vector tests
  "test_small_vector_insert"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

        {
        st v;
        emplace_back(v, value_type(0xfe));
        emplace_back(v, value_type(0xff));
        std::span span1{test_values.data(), second_growth};
        insert(v, begin(v), begin(span1), end(span1));

        std::array<value_type, second_growth + 2> expected;
        std::iota(begin(expected), std::prev(end(expected), 2), value_type(1));
        expected[expected.size() - 2] = value_type(0xfe);
        expected[expected.size() - 1] = value_type(0xff);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected))
              | constexpr_test(v.active_storage() == dynamic);
        }

        {
        st v;
        emplace_back(v, value_type(0xfe));
        emplace_back(v, value_type(0xff));
        std::span span1{test_values.data(), second_growth};
        insert(v, std::next(begin(v), 1), begin(span1), end(span1));

        std::array<value_type, second_growth + 2> expected;
        std::iota(std::next(begin(expected), 1), std::prev(end(expected), 1), value_type(1));
        expected[0] = value_type(0xfe);
        expected[expected.size() - 1] = value_type(0xff);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected))
              | constexpr_test(v.active_storage() == dynamic);
        }

        {
        st v;
        emplace_back(v, value_type(0xfe));
        emplace_back(v, value_type(0xff));
        std::span span1{test_values.data(), second_growth};
        insert(v, std::next(begin(v), 2), begin(span1), end(span1));

        std::array<value_type, second_growth + 2> expected;
        std::iota(std::next(begin(expected), 2), end(expected), value_type(1));
        expected[0] = value_type(0xfe);
        expected[1] = value_type(0xff);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected))
              | constexpr_test(v.active_storage() == dynamic);
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  // test for use with runtime asan to check proper unwinding and memory reclamation
  "test_small_vector_insert_except"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values{};
      std::iota(begin(test_values), end(test_values), value_type(1));
      std::array<value_type, 2> throwing;
      std::iota(begin(throwing), end(throwing), value_type(126));
      ++throwing.back();
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      st v;
      reserve(v, 4);
      insert(v, begin(v), begin(test_values), std::next(begin(test_values), int(capacity(v))));
      tr |= require_throw<std::runtime_error>([&v, &throwing]()
                                              { insert(v, v.begin(), begin(throwing), end(throwing)); });

      tr |= require_throw<std::runtime_error>(
        [&v, &throwing]()
        { insert(v, v.begin(), std::make_move_iterator(begin(throwing)), std::make_move_iterator(end(throwing))); }
      );
      v.front().set_value(128);
      tr |= require_throw<std::runtime_error>(
        [&v, &test_values]() { insert(v, v.begin(), begin(test_values), std::next(begin(test_values), 10)); }
      );

      v.front().set_value(0);
      v.back().set_value(128);
      tr |= require_throw<std::runtime_error>(
        [&v, &test_values]() { insert(v, v.begin(), begin(test_values), std::next(begin(test_values), 10)); }
      );
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<non_trivial_throwing<128>, non_trivial_throwing_copy<128>>;

    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  // storage buffered is covered by static_vector tests
  "test_small_vector_emplace"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

        {
        st v;
        std::span span1{test_values.data(), second_growth};
        insert(v, begin(v), begin(span1), end(span1));

        auto res = emplace(v, begin(v), value_type(0x1f));

        tr |= constexpr_test(*res == value_type(0x1f));
        std::array<value_type, second_growth + 1> expected;
        std::iota(std::next(begin(expected), 1), end(expected), value_type(1));
        expected[0] = value_type(0x1f);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        }
        {
        st v;
        std::span span1{test_values.data(), second_growth};
        insert(v, begin(v), begin(span1), end(span1));

        auto res = emplace(v, std::next(begin(v), 1), value_type(0x1f));

        tr |= constexpr_test(*res == value_type(0x1f));
        std::array<value_type, second_growth + 1> expected;
        std::iota(begin(expected), end(expected), value_type(0));
        expected[0] = value_type(1);
        expected[1] = value_type(0x1f);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        }
        {
        st v;
        std::span span1{test_values.data(), second_growth};
        insert(v, begin(v), begin(span1), end(span1));

        auto res = emplace(v, end(v), value_type(0x1f));

        tr |= constexpr_test(*res == value_type(0x1f));
        std::array<value_type, second_growth + 1> expected;
        std::iota(begin(expected), std::prev(end(expected), 1), value_type(1));
        expected[expected.size() - 1] = value_type(0x1f);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  // test for use with runtime asan to check proper unwinding and memory reclamation

  "test_small_vector_emplace_except"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values{};
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      st v;
      reserve(v, 4);
      insert(v, begin(v), begin(test_values), std::next(begin(test_values), int(capacity(v))));
      tr |= require_throw<std::runtime_error>([&]() { emplace(v, v.begin(), value_type{128}); });

      value_type const tst{128};
      tr |= require_throw<std::runtime_error>([&]() { emplace(v, v.begin(), tst); });
      v.front().set_value(128);
      tr |= require_throw<std::runtime_error>([&]() { emplace(v, v.begin(), 1); });

      v.front().set_value(0);
      v.back().set_value(128);
      tr |= require_throw<std::runtime_error>([&]() { emplace(v, v.begin(), 1); });
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<non_trivial_throwing<128>, non_trivial_throwing_copy<128>>;

    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  // template<typename value_type, typename size_type,
  //           size_type capacity_req =at_least<value_type>(size_type(4)),
  //           size_type capacity_req2 = capacity_req>

  "test_small_vector_copy_constr"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic, typename szreq_ic2>(
                     value_type const *, size_type const *, szreq_ic, szreq_ic2
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      constexpr size_type capacity_req2 = szreq_ic2::value;
      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using sa = small_vector<value_type, size_type, capacity_req>;
      using st = small_vector<value_type, size_type, capacity_req2>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

      if constexpr(capacity_req != 0u)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(v.active_storage() == expected_istorage(capacity_req));
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        st const & cv{v};
        sa cp{cv};
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(cp.active_storage() == expected_istorage(capacity_req));
        tr |= constexpr_test(size(cp) == expected.size()) | constexpr_test(equal(cp, expected));
        }
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(v.active_storage() == dynamic);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        st const & cv{v};
        sa cp{cv};
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(cp.active_storage() == dynamic);
        tr |= constexpr_test(size(cp) == expected.size()) | constexpr_test(equal(cp, expected));
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{}, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_size_0 = [fn_tmpl]<typename value_type, typename size_type>(
                       value_type const * t, size_type const * u
                     ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      using size_req2 = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{}, size_req2{});
    };
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{}, size_req{});
    };
    auto fn_size_25 = [fn_tmpl]<typename value_type, typename size_type>(
                        value_type const * t, size_type const * u
                      ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      using size_req2 = std::integral_constant<size_type, 25u>;
      return fn_tmpl(t, u, size_req{}, size_req2{});
    };
    auto fn_25_0 = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 25>;
      using size_req2 = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{}, size_req2{});
    };
    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size_0);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size_25);
    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_25_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size_0);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size_25);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_25_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  // test for use with runtime asan to check proper unwinding and memory reclamation
  "test_small_vector_copy_constr_except"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;

      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

      if constexpr(capacity_req != 0u)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == expected_istorage(capacity_req))
              | constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        v.front().set_value(128);
        st const & cv{v};
        bool except = false;
        try
          {
          st cp{cv};
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }
      if constexpr(capacity_req != 0u)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == expected_istorage(capacity_req))
              | constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        v.front().set_value(0);
        v.back().set_value(128);
        st const & cv{v};
        bool except = false;
        try
          {
          st cp{cv};
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        v.front().set_value(128);
        st const & cv{v};
        bool except = false;
        try
          {
          st cp{cv};
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        v.front().set_value(0);
        v.back().set_value(128);
        st const & cv{v};
        bool except = false;
        try
          {
          st cp{cv};
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };

    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<non_trivial_throwing<128>, non_trivial_throwing_copy<128>>;

    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_move_constr"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;

      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

      if constexpr(capacity_req != 0u)
        {
        st v;

        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == expected_istorage(capacity_req))
              | constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));

        st cp{std::move(v)};
        tr |= constexpr_test(cp.active_storage() == expected_istorage(capacity_req))
              | constexpr_test(size(cp) == expected.size()) | constexpr_test(equal(cp, expected));

        tr |= constexpr_test(v.active_storage() == expected_istorage(capacity_req)) | constexpr_test(size(v) == 0u);
        }

        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));

        st cp{std::move(v)};
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(cp, expected));

        tr |= constexpr_test(v.active_storage() == expected_istorage(capacity_req)) | constexpr_test(size(v) == 0u);
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_copy_assignment"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic, typename szreq_ic2>(
                     value_type const *, size_type const *, szreq_ic, szreq_ic2
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      constexpr size_type capacity_req2 = szreq_ic2::value;

      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      using sa = small_vector<value_type, size_type, capacity_req2>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

      // buffered = buffered
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        sa v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(v.active_storage() == buffered);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        sa const & cv{v};

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(cp.active_storage() == buffered);
        tr |= constexpr_test(size(cp) == redzone.size()) | constexpr_test(equal(cp, redzone));
        cp.assign(cv);
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(cp.active_storage() == buffered);
        tr |= constexpr_test(size(cp) == expected.size()) | constexpr_test(equal(v, expected));
        }
      // dyanmic = buffered
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        sa v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(v.active_storage() == buffered);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        sa const & cv{v};

        std::span redzone{test_values.data() + 5, second_growth};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(cp.active_storage() == dynamic);
        tr |= constexpr_test(size(cp) == redzone.size()) | constexpr_test(equal(cp, redzone));
        cp.assign(cv);
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(v, expected));
        }
      // buffered = dynamic
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        sa v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(v.active_storage() == dynamic);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        sa const & cv{v};

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == redzone.size())
                | constexpr_test(equal(cp, redzone));
        cp.assign(cv);
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(v, expected));
        }
        // dyanmic = dynamic
        {
        sa v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));
        if constexpr(capacity_req == capacity_req2)
          tr |= constexpr_test(v.active_storage() == dynamic);
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        sa const & cv{v};

        std::span redzone{test_values.data() + 5, second_growth};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp.assign(cv);
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(v, expected));
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{}, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_size_0 = [fn_tmpl]<typename value_type, typename size_type>(
                       value_type const * t, size_type const * u
                     ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      using size_req2 = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{}, size_req2{});
    };
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{}, size_req{});
    };
    auto fn_size_25 = [fn_tmpl]<typename value_type, typename size_type>(
                        value_type const * t, size_type const * u
                      ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      using size_req2 = std::integral_constant<size_type, 25u>;
      return fn_tmpl(t, u, size_req{}, size_req2{});
    };
    auto fn_25_0 = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 25>;
      using size_req2 = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{}, size_req2{});
    };
    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size_0);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size_25);
    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_25_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size_0);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size_25);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_25_0);
  };
  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_copy_assignment_except"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

      // buffered = buffered left throws
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp.back().set_value(128);
        bool except = false;

        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(not except);
        }
      // buffered = buffered right throws
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        v.back().set_value(128);
        bool except = false;
        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }

      // dyanmic = buffered left throws
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 5, second_growth};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp.back().set_value(128);
        bool except = false;
        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(not except);
        }
      // dyanmic = buffered right throws
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 5, second_growth};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        v.back().set_value(128);
        bool except = false;
        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }

      // buffered = dynamic buffered left throws
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp.back().set_value(128);
        bool except = false;
        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(not except);
        }
      // buffered = dynamic buffered right throws
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        v.back().set_value(128);
        bool except = false;
        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }

        // dyanmic = dynamic left throws
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 1, second_growth};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));

        cp.back().set_value(128);
        bool except = false;
        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(not except);
        }

        // dyanmic = dynamic right throws
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        st const & cv{v};

        std::span redzone{test_values.data() + 5, second_growth};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        v.back().set_value(128);
        bool except = false;
        try
          {
          cp = cv;
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except);
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<non_trivial_throwing<128>, non_trivial_throwing_copy<128>>;

    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_move_assignment"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      std::array<value_type, 127> test_values;
      std::iota(begin(test_values), end(test_values), value_type(1));
      test_result tr;
      using st = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
      constexpr size_type second_growth = small_vectors::detail::growth(first_growth, size_type(1));
      static_assert(second_growth + 1u < test_values.size());

      // buffered = buffered
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp = std::move(v);
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(cp, expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == 0u);
        }
      // buffered = dynamic
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));

        std::span redzone{test_values.data() + 5, capacity_req - 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp = std::move(v);
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(cp, expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == 0u);
        }
      // dynamic = buffered
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
        st v;
        std::span expected{test_values.data(), capacity_req};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));

        std::span redzone{test_values.data() + 5, second_growth};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp = std::move(v);
        tr |= constexpr_test(cp.active_storage() == buffered) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(cp, expected));

        tr |= constexpr_test(v.active_storage() == buffered) | constexpr_test(size(v) == 0u);
        }
        // dynamic = dynamic
        {
        st v;
        std::span expected{test_values.data(), second_growth};
        insert(v, begin(v), begin(expected), end(expected));

        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));

        std::span redzone{test_values.data() + 5, second_growth + 1};
        st cp;
        insert(cp, begin(cp), begin(redzone), end(redzone));
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == redzone.size())
              | constexpr_test(equal(cp, redzone));
        cp = std::move(v);
        tr |= constexpr_test(cp.active_storage() == dynamic) | constexpr_test(size(cp) == expected.size())
              | constexpr_test(equal(cp, expected));

        tr |= constexpr_test(v.active_storage() == expected_istorage(capacity_req)) | constexpr_test(size(v) == 0u);
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------

  "test_at_max_size"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename szreq_ic>(value_type const *, szreq_ic) -> metatests::test_result
    {
      using size_type = uint8_t;
      constexpr size_type capacity_req = szreq_ic::value;

      using st = small_vector<value_type, size_type, capacity_req>;
      test_result tr;
      tr |= constexpr_test(st::max_size() == std::numeric_limits<size_type>::max());

      std::array<value_type, st::max_size()> test_values;
      std::iota(begin(test_values), std::prev(end(test_values), 1), value_type(1));
      test_values[st::max_size() - 1] = std::numeric_limits<size_type>::max();

      st v;
        {
        std::span expected{test_values.data(), st::max_size() - 1};
        insert(v, begin(v), begin(expected), end(expected));
        tr |= constexpr_test(v.active_storage() == dynamic) | constexpr_test(size(v) == expected.size())
              | constexpr_test(equal(v, expected));
        }
        {
        std::span expected{test_values.data(), st::max_size()};
        emplace_back(v, expected.back());
        tr |= constexpr_test(size(v) == expected.size()) | constexpr_test(equal(v, expected));
        }
      return tr;
    };
    auto fn_size = [fn_tmpl]<typename value_type>(value_type const * t) -> metatests::test_result
    {
      using size_req = std::integral_constant<uint8_t, small_vectors::at_least<value_type>(uint8_t(4))>;
      return fn_tmpl(t, size_req{});
    };

    auto fn_0 = [fn_tmpl]<typename value_type>(value_type const * t) -> metatests::test_result
    {
      using size_req = std::integral_constant<uint8_t, 0u>;
      return fn_tmpl(t, size_req{});
    };
    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test<consteval_test_type_list_1>(fn_size);
    result |= run_consteval_test<consteval_test_type_list_2>(fn_0);

    result |= run_constexpr_test<consteval_test_type_list_2>(fn_size);
    result |= run_constexpr_test<consteval_test_type_list_2>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------
  "default_append to a vector of the greatest size"_test = []
  {
    small_vector<int, uint8_t> vec;
    vec.resize(vec.max_size());
    boost::ut::expect(boost::ut::fatal(vec.size() == 255u)) << "size" << vec.size();
    boost::ut::expect(small_vectors::detail::default_append(vec, uint8_t{1}) == vector_outcome_e::out_of_storage)
      << "no error";
    boost::ut::expect(vec.size() == 255u) << "size after the error" << vec.size();
  };

  "test_small_vector_resize"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      test_result tr;
      using vector_type = small_vector<value_type, size_type, capacity_req>;
      vector_type vec;
        {
        std::array<value_type, 2> expected;
        std::iota(begin(expected), end(expected), value_type(1));
        emplace_back(vec, value_type{1});
        reserve(vec, 5);
        tr |= constexpr_test(size(vec) == 1);
        emplace_back(vec, value_type{2});
        tr |= constexpr_test(equal(vec, expected));
        }
      clear(vec);
        {
        std::array<value_type, 10> expected{};
        resize(vec, 10);
        tr |= constexpr_test(size(vec) == 10) | constexpr_test(equal(vec, expected));
        }
        {
        resize(vec, 20);
        std::array<value_type, 20> expected{};
        tr |= constexpr_test(size(vec) == 20) | constexpr_test(equal(vec, expected));
        }
        {
        resize(vec, 15);
        std::array<value_type, 15> expected{};
        tr |= constexpr_test(size(vec) == 15) | constexpr_test(equal(vec, expected));
        }
      clear(vec);
        {
        std::array<value_type, 10> expected;
        std::iota(begin(expected), end(expected), value_type(1));
        insert(vec, begin(vec), begin(expected), end(expected));
        tr |= constexpr_test(size(vec) == 10) | constexpr_test(equal(vec, expected));
        }
        {
        resize(vec, 15);
        std::array<value_type, 15> expected{};
        std::iota(begin(expected), begin(expected) + 10, value_type(1));
        tr |= constexpr_test(size(vec) == 15) | constexpr_test(equal(vec, expected));
        }
        {
        resize(vec, 5);
        std::array<value_type, 5> expected{};
        std::iota(begin(expected), end(expected), value_type(1));
        tr |= constexpr_test(size(vec) == 5) | constexpr_test(equal(vec, expected));
        }
        {
        resize(vec, 125);
        std::array<value_type, 125> expected{};
        std::iota(begin(expected), begin(expected) + 5, value_type(1));
        tr |= constexpr_test(size(vec) == 125) | constexpr_test(equal(vec, expected));
        }
        {
        resize(vec, 25);
        std::array<value_type, 25> expected{};
        std::iota(begin(expected), begin(expected) + 5, value_type(1));
        tr |= constexpr_test(size(vec) == 25) | constexpr_test(equal(vec, expected));
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------
  "test_small_vector_shrink_to_fit"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;
      test_result tr;
      using vector_type = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type cap{vector_type::buffered_capacity()};
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
        {
        vector_type vec;
        std::array<value_type, first_growth> expected;
        std::iota(begin(expected), end(expected), value_type(1));
        insert(vec, begin(vec), begin(expected), end(expected));
        reserve(vec, 2 * first_growth);
        tr |= constexpr_test(size(vec) == first_growth) | constexpr_test(capacity(vec) == 2 * first_growth)
              | constexpr_test(free_space(vec) == first_growth) | constexpr_test(equal(vec, expected));
        auto res = shrink_to_fit(vec);
        tr |= constexpr_test(res == no_error) | constexpr_test(size(vec) == first_growth)
              | constexpr_test(capacity(vec) == first_growth) | constexpr_test(vec.active_storage() == dynamic)
              | constexpr_test(free_space(vec) == 0u) | constexpr_test(equal(vec, expected));
        }
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
          {
          vector_type vec;
          std::array<value_type, cap> expected;
          std::iota(begin(expected), end(expected), value_type(1));
          insert(vec, begin(vec), begin(expected), end(expected));
          tr |= constexpr_test(size(vec) == cap);
          reserve(vec, first_growth);
          tr |= constexpr_test(size(vec) == cap) | constexpr_test(capacity(vec) == first_growth)
                | constexpr_test(equal(vec, expected));
          auto res = shrink_to_fit(vec);
          tr |= constexpr_test(res == no_error) | constexpr_test(capacity(vec) == cap)
                | constexpr_test(size(vec) == cap) | constexpr_test(vec.active_storage() == buffered)
                | constexpr_test(equal(vec, expected));
          }
          {
          vector_type vec;
          std::array<value_type, cap> expected;
          std::iota(begin(expected), end(expected), value_type(1));
          insert(vec, begin(vec), begin(expected), end(expected));
          tr |= constexpr_test(size(vec) == cap) | constexpr_test(capacity(vec) == cap)
                | constexpr_test(equal(vec, expected));
          auto res = shrink_to_fit(vec);
          tr |= constexpr_test(res == no_error) | constexpr_test(capacity(vec) == cap)
                | constexpr_test(vec.active_storage() == buffered) | constexpr_test(size(vec) == cap)
                | constexpr_test(equal(vec, expected));
          }
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;

    result |= run_consteval_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_consteval_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);

    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_2, constexpr_size_type_traits_list>(fn_0);
  };

  //---------------------------------------------------------------------------------------------------------------------

  "test_small_vector_shrink_to_fit_except"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type, typename size_type, typename szreq_ic>(
                     value_type const *, size_type const *, szreq_ic
                   ) -> metatests::test_result
    {
      constexpr size_type capacity_req = szreq_ic::value;

      test_result tr;
      using vector_type = small_vector<value_type, size_type, capacity_req>;
      constexpr size_type cap{vector_type::buffered_capacity()};
      constexpr size_type first_growth = small_vectors::detail::growth(capacity_req, size_type(1));
        {
        vector_type vec;
        std::array<value_type, first_growth> expected;
        std::iota(begin(expected), end(expected), value_type(1));
        insert(vec, begin(vec), begin(expected), end(expected));
        reserve(vec, 2 * first_growth);
        tr |= constexpr_test(size(vec) == first_growth) | constexpr_test(capacity(vec) == 2 * first_growth)
              | constexpr_test(equal(vec, expected));
        back(vec).set_value(128);
        expected.back().set_value(128);
        bool except = false;
        try
          {
          shrink_to_fit(vec);
          }
        catch(...)
          {
          except = true;
          }
        tr |= constexpr_test(except) | constexpr_test(size(vec) == first_growth) | constexpr_test(equal(vec, expected));
        }
      if constexpr(expected_istorage(capacity_req) == buffered)
        {
          {
          vector_type vec;
          std::array<value_type, cap> expected;
          std::iota(begin(expected), end(expected), value_type(1));
          insert(vec, begin(vec), begin(expected), end(expected));
          tr |= constexpr_test(size(vec) == cap);
          reserve(vec, first_growth);
          tr |= constexpr_test(size(vec) == cap) | constexpr_test(capacity(vec) == first_growth)
                | constexpr_test(equal(vec, expected));
          back(vec).set_value(128);
          expected.back().set_value(128);
          bool except = false;
          try
            {
            shrink_to_fit(vec);
            }
          catch(...)
            {
            except = true;
            }
          tr |= constexpr_test(except) | constexpr_test(size(vec) == cap) | constexpr_test(equal(vec, expected));
          }
          {
          vector_type vec;
          std::array<value_type, cap> expected;
          std::iota(begin(expected), end(expected), value_type(1));
          insert(vec, begin(vec), begin(expected), end(expected));
          tr |= constexpr_test(size(vec) == cap) | constexpr_test(capacity(vec) == cap)
                | constexpr_test(equal(vec, expected));
          back(vec).set_value(128);
          expected.back().set_value(128);
          bool except = false;
          try
            {
            shrink_to_fit(vec);
            }
          catch(...)
            {
            except = true;
            }
          tr |= constexpr_test(not except) | constexpr_test(size(vec) == cap) | constexpr_test(equal(vec, expected));
          }
        }
      return tr;
    };

    auto fn_size = [fn_tmpl]<typename value_type, typename size_type>(
                     value_type const * t, size_type const * u
                   ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, small_vectors::at_least<value_type>(size_type(4))>;
      return fn_tmpl(t, u, size_req{});
    };
    // size_type capacity_req = small_vectors::at_least<value_type>(size_type(4))
    auto fn_0 = [fn_tmpl]<typename value_type, typename size_type>(
                  value_type const * t, size_type const * u
                ) -> metatests::test_result
    {
      using size_req = std::integral_constant<size_type, 0u>;
      return fn_tmpl(t, u, size_req{});
    };

    using consteval_test_type_list_1 = metatests::type_list<non_trivial_throwing<128>, non_trivial_throwing_copy<128>>;

    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_size);
    result |= run_constexpr_test_dual<consteval_test_type_list_1, constexpr_size_type_traits_list>(fn_0);
  };
  //---------------------------------------------------------------------------------------------------------
  static int * instance_counter{};

  struct S
    {
    int i_;

    explicit S(int i) : i_(i)
      {
      ++(*instance_counter);
      printf("Ctor %d (%lX)\n", i_, uintptr_t(this));
      }

    S(S && rhs) noexcept : i_(rhs.i_)
      {
      ++(*instance_counter);
      printf("Move-ctor %d (%lX -> %lX)\n", i_, uintptr_t(&rhs), uintptr_t(this));
      }

    S(S const & rhs) noexcept : i_(rhs.i_)
      {
      ++(*instance_counter);
      printf("Copy-ctor %d (%lX -> %lX)\n", i_, uintptr_t(&rhs), uintptr_t(this));
      }

    S & operator=(S const &) noexcept = default;

    // S & operator=(S &&) noexcept;

    ~S()
      {
      --(*instance_counter);
      printf("Dtor %d (%lX)\n", i_, uintptr_t(this));
      }
    };

  "test_small_vector_swap"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 20;
      using vector_type = small_vector<value_type, uint8_t, elements>;
      vector_type vec{};
      emplace_back(vec, 1);
      emplace_back(vec, 2);
      emplace_back(vec, 3);
      emplace_back(vec, 4);

      vector_type vec2{};
      emplace_back(vec2, 11);
      emplace_back(vec2, 22);

      std::array<value_type, 4> expected1{1, 2, 3, 4};
      std::array<value_type, 2> expected2{11, 22};

      constexpr_test(size(vec) == 4) | constexpr_test(equal(vec, expected1));
      constexpr_test(size(vec2) == 2) | constexpr_test(equal(vec2, expected2));

      vec.swap(vec2);
      constexpr_test(size(vec2) == 4) | constexpr_test(equal(vec2, expected1));
      constexpr_test(size(vec) == 2) | constexpr_test(equal(vec, expected2));

      vec.swap(vec2);
      constexpr_test(size(vec) == 4) | constexpr_test(equal(vec, expected1));
      constexpr_test(size(vec2) == 2) | constexpr_test(equal(vec2, expected2));
      return {};
    };
    using consteval_test_type_list_1 = metatests::type_list<uint8_t, uint16_t, uint32_t, uint64_t>;
    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;
    result |= run_constexpr_test<consteval_test_type_list_2>(fn_tmpl);
    result |= run_consteval_test<consteval_test_type_list_1>(fn_tmpl);

    "Quuxplusone case"_test = []
    {
      using boost::ut::expect;
      auto constexpr elements = 20;
      using vector_type = small_vector<S, uint8_t, elements>;

      static int ctr;
      ctr = 0;
      instance_counter = &ctr;
        {
        vector_type vec{}, vec2{};
        vec.emplace_back(S{1});
        vec.emplace_back(S{2});

        vec.swap(vec2);
        expect(size(vec) == 0);
        expect(size(vec2) == 2);
        }
      expect(ctr == 0) << ctr;
    };
  };
  return result ? EXIT_SUCCESS : EXIT_FAILURE;
  }


// regression: an insert count larger than size_type can hold was truncated and only a part was inserted
static boost::ut::suite small_vector_insert_count = []
{
  using namespace boost::ut;
  using vector_type = small_vectors::small_vector<int, uint8_t>;

  "insert_count_over_size_type"_test = []
  {
    std::vector<int> source;
    source.resize(300u, 7);
    for(bool const at_end: {false, true})
      {
      vector_type vec;
      for(int value{}; value != 100; ++value)
        vec.emplace_back(value);
      auto const itpos{at_end ? vec.cend() : vec.cbegin()};
      expect(throws<std::bad_alloc>([&vec, &itpos, &source] { vec.insert(itpos, source.begin(), source.end()); }))
        << "at end " << at_end;
      expect(vec.size() == 100u) << "at end " << at_end << ", size " << unsigned(vec.size());
      expect(vec.front() == 0 and vec.back() == 99) << "at end " << at_end << ", elements changed";
      }
  };
};

// regression: assignment of a vector to itself cleared it or left it in a broken state
static boost::ut::suite small_vector_self_assignment = []
{
  using namespace boost::ut;
  using vector_type = small_vectors::small_vector<int, uint32_t>;

  auto make_vector{
    [](int count) -> vector_type
    {
      vector_type vec;
      for(int value{}; value != count; ++value)
        vec.emplace_back(value);
      return vec;
    }
  };

  "self_copy_assignment"_test = [&make_vector]
  {
    for(int const count: {2, 100})
      {
      vector_type vec{make_vector(count)};
      vector_type const & alias{vec};
      vec = alias;
      expect(std::ranges::equal(vec, make_vector(count))) << "count " << count << ", size " << vec.size();
      }
  };

  "self_move_assignment"_test = [&make_vector]
  {
    for(int const count: {2, 100})
      {
      vector_type vec{make_vector(count)};
      vector_type & alias{vec};
      vec = std::move(alias);
      expect(vec.size() <= vec.capacity()) << "count " << count << ", size " << vec.size();
      expect(std::ranges::equal(vec, make_vector(count))) << "count " << count << ", size " << vec.size();
      }
  };
};

// regression: assignment to itself of a small_vector without a buffer released or destroyed its elements
static boost::ut::suite small_vector_no_buffer_self_assignment = []
{
  using namespace boost::ut;
  using vector_type = small_vectors::small_vector<int, uint32_t, 0u>;
  static_assert(vector_type::buffered_capacity() == 0u);

  auto make_vector{
    [](int count) -> vector_type
    {
      vector_type vec;
      for(int value{}; value != count; ++value)
        vec.emplace_back(value);
      return vec;
    }
  };

  "no_buffer_self_copy_assignment"_test = [&make_vector]
  {
    vector_type vec{make_vector(10)};
    vector_type const & alias{vec};
    vec = alias;
    expect(std::ranges::equal(vec, make_vector(10))) << "size " << vec.size();
  };

  "no_buffer_self_move_assignment"_test = [&make_vector]
  {
    vector_type vec{make_vector(10)};
    vector_type & alias{vec};
    vec = std::move(alias);
    expect(vec.size() <= vec.capacity()) << "size " << vec.size();
    expect(std::ranges::equal(vec, make_vector(10))) << "size " << vec.size();
  };
};

// regression: copy assignment released the dynamic buffer and kept the freed pointer when the copy threw
namespace
  {
struct copy_throws_at_count
  {
  // number of copies that succeed before the next one throws, set by the test
  static inline int copies_left{};
  int value{};

  // no default constructor: std::is_nothrow_constructible_v stays false, the defect of uninitialized_copy_n
  // (noexcept from the default constructor, issue uninitialized-copy-noexcept) does not hide this one

  explicit copy_throws_at_count(int v) noexcept : value{v} {}

  copy_throws_at_count(copy_throws_at_count const & rh) : value{rh.value}
    {
    if(copies_left == 0)
      throw std::runtime_error{"copy_throws_at_count"};
    --copies_left;
    }

  auto operator=(copy_throws_at_count const & rh) noexcept -> copy_throws_at_count & = default;
  };
  }  // namespace

static boost::ut::suite small_vector_assign_copy_throw = []
{
  using namespace boost::ut;

  auto check{[]<typename vector_type>(std::type_identity<vector_type>)
             {
               auto make_vector{
                 [](std::size_t count) -> vector_type
                 {
                   copy_throws_at_count::copies_left = 1'000'000;
                   vector_type vec;
                   for(std::size_t index{}; index != count; ++index)
                     vec.emplace_back(static_cast<int>(index));
                   return vec;
                 }
               };
                 {
                 vector_type vec{make_vector(vector_type::buffered_capacity() + 2u)};
                 vector_type const source{make_vector(vec.capacity() + 5u)};
                 copy_throws_at_count::copies_left = 3;
                 expect(throws<std::runtime_error>([&vec, &source] { vec = source; }))
                   << "buffered capacity " << vector_type::buffered_capacity();
                 expect(vec.empty()) << "size " << vec.size();
                 // vec is destroyed here, with a freed pointer the second release is reported by AddressSanitizer
                 }
             }};

  "assign_copy_throw_buffered"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<copy_throws_at_count, uint32_t, 4u>>{}); };

  "assign_copy_throw_no_buffer"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<copy_throws_at_count, uint32_t, 0u>>{}); };
};

// regression: copy of elements was noexcept by the default constructor, a throwing copy ended the program
namespace
  {
struct nothrow_default_throwing_copy
  {
  // number of copies that succeed before the next one throws, set by the test
  static inline int copies_left{};
  // number of living objects
  static inline int alive{};
  int value{};

  nothrow_default_throwing_copy() noexcept { ++alive; }

  nothrow_default_throwing_copy(nothrow_default_throwing_copy const & rh) : value{rh.value}
    {
    if(copies_left == 0)
      throw std::runtime_error{"nothrow_default_throwing_copy"};
    --copies_left;
    ++alive;
    }

  auto operator=(nothrow_default_throwing_copy const & rh) noexcept -> nothrow_default_throwing_copy & = default;

  ~nothrow_default_throwing_copy() { --alive; }
  };
  }  // namespace

static boost::ut::suite small_vector_copy_noexcept = []
{
  using namespace boost::ut;
  using element_type = nothrow_default_throwing_copy;
  static_assert(std::is_nothrow_default_constructible_v<element_type>);
  static_assert(not std::is_nothrow_copy_constructible_v<element_type>);
  static_assert(not noexcept(small_vectors::detail::uninitialized_copy_n(
    std::declval<element_type const *>(), 1u, std::declval<element_type *>()
  )));

  auto check{[]<typename vector_type>(std::type_identity<vector_type>)
             {
               element_type::copies_left = 1'000'000;
               vector_type source;
               for(int index{}; index != 8; ++index)
                 source.emplace_back();
               int const alive_before{element_type::alive};

               element_type::copies_left = 3;
               expect(throws<std::runtime_error>([&source] { vector_type const copy{source}; }))
                 << "copy constructor, buffered capacity " << vector_type::buffered_capacity();
               expect(element_type::alive == alive_before) << "copy constructor, alive " << element_type::alive;

               element_type::copies_left = 1'000'000;
               vector_type target;
               target.emplace_back();
               int const alive_target{element_type::alive};
               element_type::copies_left = 3;
               expect(throws<std::runtime_error>([&source, &target] { target = source; }))
                 << "copy assignment, buffered capacity " << vector_type::buffered_capacity();
               expect(element_type::alive <= alive_target) << "copy assignment, alive " << element_type::alive;
             }};

  "copy_noexcept_buffered"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 16u>>{}); };

  "copy_noexcept_dynamic"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 0u>>{}); };
};

// regression: insert from lvalue iterators was noexcept by the move constructor of the element while it copies the
// elements, a throwing copy ended the program
namespace
  {
struct nothrow_move_throwing_copy
  {
  // number of copies that succeed before the next one throws, set by the test
  static inline int copies_left{};
  // number of living objects
  static inline int alive{};
  int value{};

  nothrow_move_throwing_copy() noexcept { ++alive; }

  nothrow_move_throwing_copy(nothrow_move_throwing_copy const & rh) : value{rh.value}
    {
    if(copies_left == 0)
      throw std::runtime_error{"nothrow_move_throwing_copy"};
    --copies_left;
    ++alive;
    }

  nothrow_move_throwing_copy(nothrow_move_throwing_copy && rh) noexcept : value{rh.value} { ++alive; }

  auto operator=(nothrow_move_throwing_copy const & rh) noexcept -> nothrow_move_throwing_copy & = default;
  auto operator=(nothrow_move_throwing_copy && rh) noexcept -> nothrow_move_throwing_copy & = default;

  ~nothrow_move_throwing_copy() { --alive; }
  };
  }  // namespace

static boost::ut::suite small_vector_insert_noexcept = []
{
  using namespace boost::ut;
  using element_type = nothrow_move_throwing_copy;
  static_assert(std::is_nothrow_move_constructible_v<element_type>);
  static_assert(not std::is_nothrow_copy_constructible_v<element_type>);

  auto check{[]<typename vector_type>(std::type_identity<vector_type>)
             {
               using const_iterator = typename vector_type::const_iterator;
               expect(
                 not noexcept(small_vectors::detail::insert(
                   std::declval<vector_type &>(),
                   std::declval<const_iterator>(),
                   std::declval<element_type *>(),
                   std::declval<element_type *>()
                 ))
               ) << "insert from lvalue iterators is noexcept";
               expect(
                 noexcept(small_vectors::detail::insert(
                   std::declval<vector_type &>(),
                   std::declval<const_iterator>(),
                   std::declval<std::move_iterator<element_type *>>(),
                   std::declval<std::move_iterator<element_type *>>()
                 ))
               ) << "insert from move iterators is not noexcept";

               element_type::copies_left = 1'000'000;
               std::array<element_type, 4> small_source{};
               std::array<element_type, 40> large_source{};
               vector_type vec;
               vec.emplace_back();
               vec.emplace_back();
               int const alive_before{element_type::alive};

               // with the buffered capacity the new elements fit into the free space, the second copy throws
               element_type::copies_left = 1;
               expect(
                 throws<std::runtime_error>([&vec, &small_source]
                                            { vec.insert(vec.begin(), small_source.begin(), small_source.end()); })
               ) << "insert in free space, buffered capacity "
                 << vector_type::buffered_capacity();
               expect(vec.size() == 2u) << "insert in free space, size " << vec.size();
               expect(element_type::alive == alive_before) << "insert in free space, alive " << element_type::alive;

               // the new elements need a new storage, the fourth copy throws
               element_type::copies_left = 3;
               expect(
                 throws<std::runtime_error>([&vec, &large_source]
                                            { vec.insert(vec.end(), large_source.begin(), large_source.end()); })
               ) << "insert with reallocation, buffered capacity "
                 << vector_type::buffered_capacity();
               expect(vec.size() == 2u) << "insert with reallocation, size " << vec.size();
               expect(element_type::alive == alive_before) << "insert with reallocation, alive " << element_type::alive;
             }};

  "insert_noexcept_buffered"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 16u>>{}); };

  "insert_noexcept_dynamic"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 0u>>{}); };
};

// regression: insert from iterators and emplace in the free space assign the elements that they shift, while their
// noexcept came only from the construction, a throwing assignment ended the program
static boost::ut::suite small_vector_insert_assign_noexcept = []
{
  using namespace boost::ut;
  using element_type = exceptdecl_test_types::counted_throwing_assign_t;

  auto check{
    []<typename vector_type>(std::type_identity<vector_type>)
    {
      element_type::assignments_left = 1'000'000;
      std::array<element_type, 4> source{};
      vector_type vec;
      // the free space for all cases, the reallocation does not assign
      vec.reserve(16u);
      int const alive_outside{element_type::alive};
      auto refill{[&vec](int count)
                  {
                    vec.clear();
                    for(int index{}; index != count; ++index)
                      vec.emplace_back();
                  }};

      // fewer new elements than the elements behind the position: std::move_backward throws
      refill(4);
      element_type::assignments_left = 0;
      expect(
        throws<std::runtime_error>([&vec, &source]
                                   { vec.insert(vec.begin(), source.begin(), std::next(source.begin(), 2)); })
      ) << "insert of 2 before 4, buffered capacity "
        << vector_type::buffered_capacity();
      expect(element_type::alive == alive_outside + static_cast<int>(vec.size()))
        << "insert of 2 before 4, alive " << element_type::alive << " size " << vec.size();

      // more new elements than the elements behind the position: std::copy throws
      element_type::assignments_left = 1'000'000;
      refill(2);
      element_type::assignments_left = 0;
      expect(throws<std::runtime_error>([&vec, &source] { vec.insert(vec.begin(), source.begin(), source.end()); }))
        << "insert of 4 before 2, buffered capacity " << vector_type::buffered_capacity();
      expect(element_type::alive == alive_outside + static_cast<int>(vec.size()))
        << "insert of 4 before 2, alive " << element_type::alive << " size " << vec.size();

      // emplace before elements: std::move_backward throws
      element_type::assignments_left = 1'000'000;
      refill(4);
      element_type::assignments_left = 0;
      expect(throws<std::runtime_error>([&vec] { vec.emplace(vec.begin()); }))
        << "emplace before 4, buffered capacity " << vector_type::buffered_capacity();
      expect(element_type::alive == alive_outside + static_cast<int>(vec.size()))
        << "emplace before 4, alive " << element_type::alive << " size " << vec.size();
      element_type::assignments_left = 1'000'000;
    }
  };

  "insert_assign_noexcept_buffered"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 16u>>{}); };

  "insert_assign_noexcept_dynamic"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 0u>>{}); };
};

// noexcept of detail::insert, detail::emplace and detail::emplace_unchecked: inside the domain (every operation
// noexcept) and outside it (one test type per operation of the condition that can throw)
namespace insert_assign_noexcept_types
  {
template<typename element_type>
using vector_t = small_vectors::small_vector<element_type, uint32_t, 16u>;

template<typename element_type, typename source_iterator>
inline constexpr bool insert_noexcept = noexcept(small_vectors::detail::insert(
  std::declval<vector_t<element_type> &>(),
  std::declval<typename vector_t<element_type>::const_iterator>(),
  std::declval<source_iterator>(),
  std::declval<source_iterator>()
));

template<typename element_type, typename... Args>
inline constexpr bool emplace_noexcept = noexcept(small_vectors::detail::emplace(
  std::declval<vector_t<element_type> &>(),
  std::declval<typename vector_t<element_type>::const_iterator>(),
  std::declval<Args>()...
));

template<typename element_type, typename... Args>
inline constexpr bool emplace_unchecked_noexcept = noexcept(small_vectors::detail::emplace_unchecked(
  std::declval<vector_t<element_type> &>(),
  std::declval<typename vector_t<element_type>::const_iterator>(),
  std::declval<Args>()...
));

using namespace exceptdecl_test_types;

static_assert(insert_noexcept<int, int *>);
static_assert(insert_noexcept<int, std::move_iterator<int *>>);
static_assert(insert_noexcept<throwing_copy_assign_t, std::move_iterator<throwing_copy_assign_t *>>);
static_assert(not insert_noexcept<throwing_copy_assign_t, throwing_copy_assign_t *>);
static_assert(not insert_noexcept<throwing_move_assign_t, throwing_move_assign_t *>);
static_assert(not insert_noexcept<throwing_move_t, throwing_move_t *>);
static_assert(not insert_noexcept<counted_throwing_assign_t, counted_throwing_assign_t *>);
static_assert(not insert_noexcept<counted_throwing_assign_t, std::move_iterator<counted_throwing_assign_t *>>);

static_assert(emplace_noexcept<int, int>);
static_assert(emplace_noexcept<throwing_copy_assign_t>);
static_assert(not emplace_noexcept<throwing_move_assign_t>);
static_assert(not emplace_noexcept<throwing_move_t>);
static_assert(not emplace_noexcept<throwing_from_int_t, int>);
static_assert(not emplace_noexcept<counted_throwing_assign_t>);

static_assert(emplace_unchecked_noexcept<int, int>);
static_assert(emplace_unchecked_noexcept<throwing_copy_assign_t>);
static_assert(not emplace_unchecked_noexcept<throwing_move_assign_t>);
static_assert(not emplace_unchecked_noexcept<throwing_move_t>);
static_assert(not emplace_unchecked_noexcept<throwing_from_int_t, int>);
static_assert(not emplace_unchecked_noexcept<counted_throwing_assign_t>);
  }  // namespace insert_assign_noexcept_types

// regression: swap of a buffered vector with a dynamic one copied the elements without destroying the originals,
// and a throwing copy lost the dynamic storage and left the old size at an empty buffer
namespace
  {
struct swap_counted
  {
  // number of living objects
  static inline int alive{};
  int value{};

  explicit swap_counted(int v) noexcept : value{v} { ++alive; }

  swap_counted(swap_counted const & rh) noexcept : value{rh.value} { ++alive; }

  swap_counted(swap_counted && rh) noexcept : value{rh.value} { ++alive; }

  auto operator=(swap_counted const & rh) noexcept -> swap_counted & = default;
  auto operator=(swap_counted && rh) noexcept -> swap_counted & = default;

  ~swap_counted() { --alive; }
  };

template<typename vector_type>
auto values_of(vector_type const & vec) -> std::vector<int>
  {
  std::vector<int> result;
  for(auto const & element: vec)
    result.emplace_back(element.value);
  return result;
  }

template<typename vector_type>
auto make_swap_vector(int first, int count) -> vector_type
  {
  vector_type vec;
  for(int index{}; index != count; ++index)
    {
    vec.emplace_back();
    vec.back().value = first + index;
    }
  return vec;
  }
  }  // namespace

static boost::ut::suite small_vector_swap_mixed = []
{
  using namespace boost::ut;

  "swap_mixed_destroys_originals"_test = []
  {
    using vector_type = small_vectors::small_vector<swap_counted, uint32_t, 4u>;
    std::vector<int> const small_values{0, 1, 2};
    std::vector<int> const large_values{100, 101, 102, 103, 104, 105};
      {
      vector_type buffered;
      for(int const value: small_values)
        buffered.emplace_back(value);
      vector_type dynamic;
      for(int const value: large_values)
        dynamic.emplace_back(value);
      int const alive_before{swap_counted::alive};
      expect(alive_before == 9) << "alive before " << alive_before;

      // left buffered, right dynamic
      buffered.swap(dynamic);
      expect(swap_counted::alive == alive_before) << "buffered.swap(dynamic), alive " << swap_counted::alive;
      expect(values_of(buffered) == large_values) << "buffered.swap(dynamic), size of left " << buffered.size();
      expect(values_of(dynamic) == small_values) << "buffered.swap(dynamic), size of right " << dynamic.size();

      // left dynamic, right buffered
      buffered.swap(dynamic);
      expect(swap_counted::alive == alive_before) << "swap back, alive " << swap_counted::alive;
      expect(values_of(buffered) == small_values) << "swap back, size of left " << buffered.size();
      expect(values_of(dynamic) == large_values) << "swap back, size of right " << dynamic.size();
      }
    expect(swap_counted::alive == 0) << "alive after destruction " << swap_counted::alive;
  };

  "swap_mixed_throwing_copy"_test = []
  {
    using element_type = nothrow_default_throwing_copy;
    using vector_type = small_vectors::small_vector<element_type, uint32_t, 4u>;
    static_assert(not std::is_nothrow_move_constructible_v<element_type>);
    std::vector<int> const small_values{0, 1, 2};
    std::vector<int> const large_values{100, 101, 102, 103, 104, 105};

    for(bool const buffered_on_left: {true, false})
      {
      element_type::copies_left = 1'000'000;
      vector_type buffered{make_swap_vector<vector_type>(0, 3)};
      vector_type dynamic{make_swap_vector<vector_type>(100, 6)};
      int const alive_before{element_type::alive};

      // the second copy of the relocation throws
      element_type::copies_left = 1;
      if(buffered_on_left)
        expect(throws<std::runtime_error>([&buffered, &dynamic] { buffered.swap(dynamic); }))
          << "buffered.swap(dynamic) does not throw";
      else
        expect(throws<std::runtime_error>([&buffered, &dynamic] { dynamic.swap(buffered); }))
          << "dynamic.swap(buffered) does not throw";
      element_type::copies_left = 1'000'000;

      expect(element_type::alive == alive_before)
        << "buffered on left " << buffered_on_left << ", alive " << element_type::alive << ", before " << alive_before;
      expect(values_of(buffered) == small_values)
        << "buffered on left " << buffered_on_left << ", size of buffered " << buffered.size();
      expect(values_of(dynamic) == large_values)
        << "buffered on left " << buffered_on_left << ", size of dynamic " << dynamic.size();
      // a lost dynamic storage is reported by LeakSanitizer at the end of the program
      }
  };
};

// swap of vectors without a buffer exchanges only the pointers and the sizes, so it is noexcept also for an element
// with a throwing move, and the move of the element is not called
static boost::ut::suite small_vector_no_buffer_swap = []
{
  using namespace boost::ut;

  "no_buffer_swap_throwing_move"_test = []
  {
    using element_type = exceptdecl_test_types::throwing_move_t;
    using vector_type = small_vectors::small_vector<element_type, uint32_t, 0u>;
    static_assert(not std::is_nothrow_move_constructible_v<element_type>);
    static_assert(noexcept(std::declval<vector_type &>().swap(std::declval<vector_type &>())));

    auto const fill{[](vector_type & vec, int first, int count)
                    {
                      for(int index{}; index != count; ++index)
                        {
                        element_type element;
                        element.value = first + index;
                        vec.push_back(element);
                        }
                    }};
    auto const values_of{
      [](vector_type const & vec) -> std::vector<int>
      {
        std::vector<int> result;
        for(element_type const & element: vec)
          result.emplace_back(element.value);
        return result;
      }
    };

    vector_type left;
    fill(left, 0, 2);
    vector_type right;
    fill(right, 100, 5);
    left.swap(right);
    expect(values_of(left) == std::vector<int>{100, 101, 102, 103, 104}) << "size of left " << left.size();
    expect(values_of(right) == std::vector<int>{0, 1}) << "size of right " << right.size();
  };
};

// regression: move assignment to an empty small_vector without a buffer kept its allocation only when the old size
// was not zero, the storage of a vector emptied by clear() was lost; LeakSanitizer reports it at the end of the program
static boost::ut::suite small_vector_no_buffer_move_assign_empty = []
{
  using namespace boost::ut;

  "no_buffer_move_assign_after_clear_trivial"_test = []
  {
    using vector_type = small_vectors::small_vector<int, uint32_t, 0u>;
    vector_type target;
    target.reserve(8u);
    target.push_back(1);
    target.clear();
    expect(target.empty() and target.capacity() >= 8u) << "capacity " << target.capacity();
    vector_type source;
    source.push_back(7);
    source.push_back(8);
    target = std::move(source);
    expect(target.size() == 2u) << "size " << target.size();
    expect(target.size() == 2u and target[0u] == 7 and target[1u] == 8) << "elements after move assignment";
  };

  "no_buffer_move_assign_after_clear_counted"_test = []
  {
    using vector_type = small_vectors::small_vector<swap_counted, uint32_t, 0u>;
      {
      vector_type target;
      target.reserve(8u);
      target.emplace_back(1);
      target.clear();
      vector_type source;
      source.emplace_back(7);
      source.emplace_back(8);
      target = std::move(source);
      expect(values_of(target) == std::vector<int>{7, 8}) << "size " << target.size();
      expect(swap_counted::alive == 2) << "alive " << swap_counted::alive;
      }
    expect(swap_counted::alive == 0) << "alive after destruction " << swap_counted::alive;
  };
};

// a move leaves -1 in the source; the own move constructor makes the type relocated by a move, not by memcpy
struct move_marked
  {
  int value{};

  constexpr explicit move_marked(int v) noexcept : value{v} {}

  constexpr move_marked(move_marked && other) noexcept : value{std::exchange(other.value, -1)} {}

  constexpr move_marked(move_marked const &) noexcept = default;

  constexpr auto operator=(move_marked && other) noexcept -> move_marked &
    {
    value = std::exchange(other.value, -1);
    return *this;
    }

  constexpr auto operator=(move_marked const &) noexcept -> move_marked & = default;
  };

static_assert(not small_vectors::concepts::is_trivially_relocatable<move_marked>);
static_assert(std::is_nothrow_move_constructible_v<move_marked>);
static_assert(std::is_nothrow_copy_constructible_v<move_marked>);

// regression: emplace_back on a full vector relocated the elements before it constructed the new one, so an argument
// that refers to an element of the same vector was read after the move
static boost::ut::suite small_vector_emplace_back_alias = []
{
  using namespace boost::ut;

  "push_back_own_element_full_buffer"_test = []
  {
    // 4u: the smallest buffer allowed for a 4 byte element with uint32_t size (union_min_number_of_elements)
    small_vectors::small_vector<move_marked, uint32_t, 4u> vec;
    vec.emplace_back(7);
    while(vec.size() != vec.capacity())
      vec.emplace_back(8);
    expect(vec.size() == 4u) << "size of the full buffer " << vec.size();
    vec.push_back(vec[0u]);
    expect(vec.size() == 5u) << "size " << vec.size();
    expect(vec[0u].value == 7 and vec.back().value == 7) << "first " << vec[0u].value << " last " << vec.back().value;
  };

  "emplace_back_own_element_full_heap"_test = []
  {
    small_vectors::small_vector<move_marked, uint32_t, 0u> vec;
    vec.emplace_back(7);
    while(vec.size() != vec.capacity())
      vec.emplace_back(8);
    uint32_t const old_size{vec.size()};
    vec.emplace_back(vec[0u]);
    expect(vec.size() == old_size + 1u) << "size " << vec.size();
    expect(vec[0u].value == 7 and vec.back().value == 7) << "first " << vec[0u].value << " last " << vec.back().value;
  };
};

// regression: the copy of a contiguous range of another trivially copyable type used memmove with the size of the
// source element, so a vector of uint32_t from a range of uint8_t got bytes instead of the converted values
static boost::ut::suite small_vector_copy_other_type = []
{
  using namespace boost::ut;

  "range_of_other_type_converts_values"_test = []
  {
    std::array<uint8_t, 5u> const source{1u, 2u, 200u, 255u, 7u};
    small_vectors::small_vector<uint32_t, uint32_t, 0u> vec(source.begin(), source.end());
    expect(fatal(vec.size() == source.size())) << "size " << vec.size();
    expect(std::ranges::equal(vec, source))
      << "values " << vec[0u] << ' ' << vec[1u] << ' ' << vec[2u] << ' ' << vec[3u] << ' ' << vec[4u];
  };
};

// regression: the constructor with a count dropped the result of the allocation, so a failed allocation gave an empty
// vector without an exception and code that wrote count elements afterwards wrote outside the memory
static boost::ut::suite small_vector_count_constructor = []
{
  using namespace boost::ut;

  "count_constructor_failed_allocation_throws"_test = []
  {
    using vector_type = small_vectors::small_vector<int, uint64_t>;
    // 2^62 bytes, no machine gives that much memory
    expect(throws<std::bad_alloc>([] { vector_type const vec(uint64_t{1u} << 60u); }));
  };

  "reserve_size_overflow_throws"_test = []
  {
    using vector_type = small_vectors::small_vector<int, uint64_t>;
    // 2^62 elements of 4 bytes give 2^64 bytes, which wraps size_t to 0
    vector_type vec;
    expect(throws<std::bad_alloc>([&vec] { vec.reserve(uint64_t{1u} << 62u); }));
  };
};

// regression: uninitialized_copy, uninitialized_copy_n and uninitialized_fill took noexcept from the source type
// (or the default constructor), while the element of the destination is constructed from *source; a throwing
// construction from another type ended the program with std::terminate
namespace
  {
struct throws_from_int
  {
  // number of constructions from int that succeed before the next one throws, set by the test
  static inline int constructions_left{};
  // number of living objects
  static inline int alive{};
  int value{};

  explicit throws_from_int(int v) : value{v}
    {
    if(constructions_left == 0)
      throw std::runtime_error{"throws_from_int"};
    --constructions_left;
    ++alive;
    }

  throws_from_int(throws_from_int const & rh) noexcept : value{rh.value} { ++alive; }

  throws_from_int(throws_from_int && rh) noexcept : value{rh.value} { ++alive; }

  auto operator=(throws_from_int const & rh) noexcept -> throws_from_int & = default;

  auto operator=(throws_from_int && rh) noexcept -> throws_from_int & = default;

  // std::copy of the insert into initialized space assigns the source element
  auto operator=(int v) noexcept -> throws_from_int &
    {
    value = v;
    return *this;
    }

  ~throws_from_int() { --alive; }
  };
  }  // namespace

namespace copy_noexcept_types
  {
// the fill value is passed by value: a noexcept move keeps the initialization of the parameter out of the check
// only declarations: the type is used only in noexcept(), so no member is defined
struct declared_throwing_copy
  {
  declared_throwing_copy() noexcept;
  declared_throwing_copy(declared_throwing_copy const &);  // throwing
  declared_throwing_copy(declared_throwing_copy &&) noexcept;
  };
  }  // namespace copy_noexcept_types

static boost::ut::suite small_vector_copy_other_type_noexcept = []
{
  using namespace boost::ut;
  using element_type = throws_from_int;
  static_assert(std::is_nothrow_copy_constructible_v<int>);
  static_assert(not std::is_nothrow_constructible_v<element_type, int const &>);
  static_assert(not noexcept(
    small_vectors::detail::uninitialized_copy_n(std::declval<int const *>(), 1u, std::declval<element_type *>())
  ));
  static_assert(not noexcept(small_vectors::detail::uninitialized_copy(
    std::declval<int const *>(), std::declval<int const *>(), std::declval<element_type *>()
  )));

  static_assert(std::is_nothrow_default_constructible_v<copy_noexcept_types::declared_throwing_copy>);
  static_assert(not noexcept(small_vectors::detail::uninitialized_fill(
    std::declval<copy_noexcept_types::declared_throwing_copy *>(),
    std::declval<copy_noexcept_types::declared_throwing_copy *>(),
    std::declval<copy_noexcept_types::declared_throwing_copy>()
  )));

  auto check{
    []<typename vector_type>(std::type_identity<vector_type>)
    {
      std::array<int, 8> const source{1, 2, 3, 4, 5, 6, 7, 8};
      element_type::constructions_left = 1'000'000;
      vector_type vec;
      vec.emplace_back(0);
      int const alive_before{element_type::alive};

      element_type::constructions_left = 3;
      expect(throws<std::runtime_error>([&vec, &source] { vec.insert(vec.end(), source.begin(), source.end()); }))
        << "insert at end, buffered capacity " << vector_type::buffered_capacity();
      expect(element_type::alive == alive_before) << "insert at end, alive " << element_type::alive;
    }
  };

  "copy_other_type_noexcept_buffered"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 16u>>{}); };

  "copy_other_type_noexcept_dynamic"_test
    = [&check] { check(std::type_identity<small_vectors::small_vector<element_type, uint32_t, 0u>>{}); };
};

// regression: a class derived from a type with a declaration adl_decl_trivially_destructible_after_move or
// adl_decl_trivially_relocatable took the declaration of its base over, because its pointer converts to the pointer to
// the base; a small_vector of it skipped the destructors after a move or copied the memory of an element that points
// into itself
namespace adl_derived
  {
struct destructible_base_t
  { int value{}; };

consteval auto adl_decl_trivially_destructible_after_move(destructible_base_t const *) -> bool { return true; }

// counts living objects; a move leaves an object that still has to be destroyed
struct counted_derived_t : destructible_base_t
  {
  static inline int alive{};

  explicit counted_derived_t(int v) noexcept : destructible_base_t{v} { ++alive; }

  counted_derived_t(counted_derived_t const & rh) noexcept : destructible_base_t{rh} { ++alive; }

  counted_derived_t(counted_derived_t && rh) noexcept : destructible_base_t{rh} { ++alive; }

  auto operator=(counted_derived_t const &) noexcept -> counted_derived_t & = default;
  auto operator=(counted_derived_t &&) noexcept -> counted_derived_t & = default;

  ~counted_derived_t() { --alive; }
  };

struct relocatable_base_t
  { int value{}; };

consteval auto adl_decl_trivially_relocatable(relocatable_base_t const *) -> bool { return true; }

// holds a pointer into itself, which a copy of its memory breaks
struct self_pointing_derived_t : relocatable_base_t
  {
  self_pointing_derived_t const * self{this};

  explicit self_pointing_derived_t(int v) noexcept : relocatable_base_t{v} {}

  self_pointing_derived_t(self_pointing_derived_t const & rh) noexcept : relocatable_base_t{rh} {}

  self_pointing_derived_t(self_pointing_derived_t && rh) noexcept : relocatable_base_t{rh} {}

  auto operator=(self_pointing_derived_t const & rh) noexcept -> self_pointing_derived_t &
    {
    value = rh.value;
    return *this;
    }

  auto operator=(self_pointing_derived_t && rh) noexcept -> self_pointing_derived_t &
    {
    value = rh.value;
    return *this;
    }

  ~self_pointing_derived_t() = default;
  };

// a derived class that declares itself keeps its own value
struct declared_derived_t : destructible_base_t
  {
  };

consteval auto adl_decl_trivially_destructible_after_move(declared_derived_t const *) -> bool { return true; }

using small_vectors::concepts::explicit_trivially_destructible_after_move;
using small_vectors::concepts::explicit_trivially_relocatable;

static_assert(not explicit_trivially_destructible_after_move<int>);
static_assert(not explicit_trivially_relocatable<int>);
static_assert(explicit_trivially_destructible_after_move<destructible_base_t>);
static_assert(explicit_trivially_relocatable<relocatable_base_t>);
static_assert(not explicit_trivially_destructible_after_move<counted_derived_t>);
static_assert(not small_vectors::concepts::trivially_destructible_after_move<counted_derived_t>);
static_assert(not explicit_trivially_relocatable<self_pointing_derived_t>);
static_assert(not small_vectors::concepts::is_trivially_relocatable<self_pointing_derived_t>);
static_assert(explicit_trivially_destructible_after_move<declared_derived_t>);

static_assert(explicit_trivially_destructible_after_move<std::vector<int>>);
static_assert(explicit_trivially_destructible_after_move<small_vectors::small_vector<int, uint32_t>>);
static_assert(explicit_trivially_relocatable<small_vectors::small_vector<int, uint32_t>>);
static_assert(explicit_trivially_relocatable<small_vectors::static_vector<int, 4>>);
static_assert(explicit_trivially_relocatable<small_vectors::string>);
  }  // namespace adl_derived

static boost::ut::suite small_vector_adl_derived = []
{
  using namespace boost::ut;

  "derived_from_destructible_after_move_destroys_moved"_test = []
  {
    using element_type = adl_derived::counted_derived_t;
      {
      // the default buffer, the smallest one the storage allows; the loop grows past it into the dynamic storage
      small_vectors::small_vector<element_type, uint32_t> vec;
      int const count{static_cast<int>(vec.buffered_capacity()) * 4 + 10};
      for(int value{}; value != count; ++value)
        vec.emplace_back(value);
      expect(element_type::alive == count) << "after growth, count " << count << ", alive " << element_type::alive;
      }
    expect(element_type::alive == 0) << "after destruction, alive " << element_type::alive;
  };

  "derived_from_relocatable_keeps_pointer_into_itself"_test = []
  {
    using element_type = adl_derived::self_pointing_derived_t;
    small_vectors::small_vector<element_type, uint32_t> vec;
    int const count{static_cast<int>(vec.buffered_capacity()) * 4 + 10};
    for(int value{}; value != count; ++value)
      vec.emplace_back(value);
    expect(std::ranges::all_of(vec, [](element_type const & element) { return element.self == &element; }))
      << "after growth a pointer into itself points to the old memory";
  };
};

// regression: emplace before elements in free space built the element with braces, so a std::vector<int> from (2, 7)
// got the values 2 and 7 instead of two sevens and a std::string from (size_t, char) did not compile; an argument that
// refers to an element of the same vector was read after the elements behind the position moved
static boost::ut::suite small_vector_emplace_middle = []
{
  using namespace boost::ut;

  "emplace_middle_count_and_value"_test = []
  {
    small_vectors::small_vector<std::vector<int>, uint32_t, 0u> vec;
    vec.reserve(4u);
    vec.emplace_back(1u, 1);
    vec.emplace_back(1u, 2);
    expect(fatal(vec.capacity() > vec.size())) << "free space, capacity " << vec.capacity();
    vec.emplace(vec.begin(), 2u, 7);
    expect(fatal(vec.size() == 3u)) << "size " << vec.size();
    expect(vec[0u] == std::vector<int>(2u, 7))
      << "new element, size " << vec[0u].size() << " first " << vec[0u].front() << " last " << vec[0u].back();
    expect(vec[1u] == std::vector<int>(1u, 1) and vec[2u] == std::vector<int>(1u, 2)) << "elements behind it";
  };

  "emplace_middle_count_and_char"_test = []
  {
    small_vectors::small_vector<std::string, uint32_t, 0u> vec;
    vec.reserve(4u);
    vec.emplace_back("b");
    expect(fatal(vec.capacity() > vec.size())) << "free space, capacity " << vec.capacity();
    vec.emplace(vec.begin(), std::size_t{3u}, 'a');
    expect(fatal(vec.size() == 2u)) << "size " << vec.size();
    expect(vec[0u] == std::string(3u, 'a') and vec[1u] == std::string("b")) << "values " << vec[0u] << ' ' << vec[1u];
  };

  // long texts, so the value is in the memory of the heap and a moved text is empty
  auto const emplace_own_element = [](uint32_t reserved, uint32_t count, bool full)
  {
    small_vectors::small_vector<std::string, uint32_t, 0u> vec;
    vec.reserve(reserved);
    std::vector<std::string> expected;
    for(uint32_t index{}; index != count; ++index)
      {
      vec.emplace_back(40u, static_cast<char>('a' + index));
      expected.emplace_back(40u, static_cast<char>('a' + index));
      }
    expect(fatal((vec.size() == vec.capacity()) == full)) << "size " << vec.size() << " capacity " << vec.capacity();
    expected.insert(expected.begin(), std::string(40u, 'b'));
    vec.emplace(vec.begin(), vec[1u]);
    expect(fatal(vec.size() == count + 1u)) << "size " << vec.size();
    expect(std::ranges::equal(vec, expected)) << "first " << vec[0u] << " second " << vec[1u];
  };

  "emplace_middle_own_element_free_space"_test = [&emplace_own_element] { emplace_own_element(8u, 3u, false); };

  "emplace_middle_own_element_reallocation"_test = [&emplace_own_element] { emplace_own_element(3u, 3u, true); };
};

// regression: reserve refused a capacity equal to max_size() and threw std::bad_alloc, while std::vector::reserve
// throws only for a capacity greater than max_size(); growth by emplace_back reaches max_size() already
static boost::ut::suite small_vector_reserve_max_size = []
{
  using namespace boost::ut;

  auto const reserve_max_size = []<typename vector_type>(vector_type vec)
  {
    using value_type = typename vector_type::value_type;
    std::vector<value_type> expected;
    for(value_type index{}; index != value_type{5}; ++index)
      {
      vec.emplace_back(static_cast<value_type>('a' + index));
      expected.emplace_back(static_cast<value_type>('a' + index));
      }
    expect(fatal(nothrow([&vec] { vec.reserve(vector_type::max_size()); }))) << "reserve(max_size()) throws";
    expect(vec.capacity() == vector_type::max_size()) << "capacity " << static_cast<unsigned>(vec.capacity());
    expect(std::ranges::equal(vec, expected)) << "size " << static_cast<unsigned>(vec.size());
  };

  "reserve_max_size_uint8"_test
    = [&reserve_max_size] { reserve_max_size(small_vectors::small_vector<char, uint8_t, 16u>{}); };

  "reserve_max_size_uint16"_test
    = [&reserve_max_size] { reserve_max_size(small_vectors::small_vector<int, uint16_t>{}); };
};

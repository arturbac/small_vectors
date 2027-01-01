#include <small_vectors/static_vector.h>
#include <small_vectors/small_vector.h>
// same gcc can fail building consteval complicated code, ex on ubuntu it reports nonsense while on gentoo there is no
// problem at all
#if defined(__GNUC__) && !defined(__clang__)
#define DISABLE_CONSTEVAL_TESTING
#endif
#include <unit_test_core.h>
#include <exceptdecl_test_types.h>

#include <atomic>
#include <vector>
#include <string>
#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <array>
#include <iterator>
#include <iostream>

//____________________________________________________________________________//

namespace small_vectors::inline v3_3
  {

struct non_trivial_counter : public non_trivial
  {
  static std::atomic<int> counter_;
  bool has_resource{};

  non_trivial_counter() noexcept : has_resource{} {}

  non_trivial_counter(int value) noexcept : non_trivial{value}, has_resource{true} { ++counter_; }

  non_trivial_counter(non_trivial_counter && r) noexcept : non_trivial{std::move(r)}, has_resource{r.has_resource}
    {
    if(r.has_resource)
      r.has_resource = false;
    }

  non_trivial_counter(non_trivial_counter const & r) noexcept : non_trivial{r}, has_resource{r.has_resource}
    {
    if(has_resource)
      ++counter_;
    }

  non_trivial_counter & operator=(non_trivial_counter && r) noexcept
    {
    non_trivial::operator=(std::move(r));
    if(has_resource)
      {
      --counter_;
      has_resource = false;
      }
    has_resource = std::exchange(r.has_resource, false);
    return *this;
    }

  non_trivial_counter & operator=(non_trivial_counter const & r) noexcept
    {
    non_trivial::operator=(r);
    if(has_resource)
      {
      --counter_;
      has_resource = false;
      }
    if(r.has_resource)
      {
      has_resource = true;
      ++counter_;
      }
    return *this;
    }

  ~non_trivial_counter()
    {
    if(has_resource)
      --counter_;
    }

  bool operator==(non_trivial_counter const & r) const noexcept
    {
    return has_resource == r.has_resource && non_trivial::operator==(r);
    }
  };

std::atomic<int> non_trivial_counter::counter_{};

using traits_list = metatests::type_list<
  uint16_t,
  int32_t,
  int64_t,
  double,
  non_trivial,
  non_trivial_ptr,
  non_trivial_ptr_except,
  non_trivial_ptr_except_copy>;
using traits_list_move
  = metatests::type_list<uint16_t, int32_t, int64_t, double, non_trivial, non_trivial_ptr, non_trivial_ptr_except>;
using constexpr_traits_list = metatests::type_list<uint16_t, int32_t, int64_t, double>;

constexpr bool equal(auto const & result, auto const & expected) noexcept
  {
  return std::equal(begin(result), end(result), begin(expected), end(expected));
  }

using namespace metatests;

//---------------------------------------------------------------------------------------------------------
namespace concepts
  {
  struct invalid_static_vector
    {
    using value_type = int;
    static constexpr unsigned capacity = 10;
    };

  static_assert(unsigned_arithmetic_integral<unsigned>);
  static_assert(!unsigned_arithmetic_integral<bool>);
  static_assert(!unsigned_arithmetic_integral<int>);
  static_assert(!unsigned_arithmetic_integral<float>);
  static_assert(same_as_static_vector<static_vector<uint8_t, 7>>);
  static_assert(same_as_static_vector<static_vector<uint8_t, 7> const>);
  static_assert(not same_as_static_vector<std::vector<uint8_t>>);
  static_assert(not same_as_static_vector<invalid_static_vector>);

  static_assert(detail::detail_concepts::vector_storage<detail::static_vector_storage<uint8_t, 7>>);

  namespace method_tests
    {
    using vec_type = static_vector<uint8_t, 7>;
    static_assert(std::same_as<uint8_t &, decltype(back(std::declval<vec_type &>()))>);
    static_assert(std::same_as<uint8_t const &, decltype(back(std::declval<vec_type const &>()))>);
    }  // namespace method_tests

  }  // namespace concepts

static_assert(sizeof(static_vector<uint8_t, 7>) == 8);
static_assert(sizeof(static_vector<uint32_t, 3>) == 16);

static_assert(std::same_as<std::contiguous_iterator_tag, static_vector<uint8_t, 7>::iterator::iterator_concept>);
static_assert(concepts::is_contiguous_iterator_v<static_vector<uint8_t, 7>::iterator>);
static_assert(concepts::is_contiguous_iterator_v<char const *>);

struct aligned_3_byte_struct
  {
  std::byte arr[3];
  };

static_assert(sizeof(static_vector<aligned_3_byte_struct, 3>) == 10);

//---------------------------------------------------------------------------------------------------------
template<typename value_type>
test_result consteval consteval_static_vector_deduced_types()
  {
  using vec_type = static_vector<value_type, 7>;
  using iterator = typename vec_type::iterator;
  using const_iterator = typename vec_type::const_iterator;
  vec_type v;
  vec_type const & vc{v};
  vec_type & vr{v};
  test_result res = constexpr_test(std::same_as<value_type &, decltype(at(v, 0u))>)
                    | constexpr_test(std::same_as<value_type &, decltype(at(vr, 2u))>)
                    | constexpr_test(std::same_as<value_type const &, decltype(at(vc, 1u))>)

                    | constexpr_test(std::same_as<iterator, decltype(begin(v))>)
                    | constexpr_test(std::same_as<iterator, decltype(begin(vr))>)
                    | constexpr_test(std::same_as<const_iterator, decltype(begin(vc))>)

                    | constexpr_test(std::same_as<iterator, decltype(end(v))>)
                    | constexpr_test(std::same_as<iterator, decltype(end(vr))>)
                    | constexpr_test(std::same_as<const_iterator, decltype(end(vc))>);
  return res;
  }

static_assert(consteval_static_vector_deduced_types<int32_t>());
static_assert(consteval_static_vector_deduced_types<aligned_3_byte_struct>());
  }  // namespace small_vectors::inline v3_3

using namespace small_vectors;
using boost::ut::operator""_test;

//---------------------------------------------------------------------------------------------------------
int main()
  {
  test_result result;
  "test_static_vector_basic"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 10;
      using vector_type = static_vector<value_type, elements>;
      using enum vector_tune_e;
      using enum vector_outcome_e;
      test_result tr;

      vector_type vec;
      tr |= constexpr_test(size(vec) == 0) | constexpr_test(capacity(vec) == elements)
            | constexpr_test(free_space(vec) == elements) | constexpr_test(begin(vec) == end(vec));

      tr |= constexpr_test(std::same_as<vector_outcome_e, decltype(emplace_back(vec, 1))>);

      auto res = emplace_back(vec, 1);
      tr |= constexpr_test(res == no_error) | constexpr_test(size(vec) == 1)
            | constexpr_test(free_space(vec) == elements - 1) | constexpr_test(vec[0u] == 1);

      emplace_back<unchecked>(vec, 2);
      tr |= constexpr_test(std::same_as<void, decltype(emplace_back<unchecked>(vec, 1))>);

      tr |= constexpr_test(size(vec) == 2) | constexpr_test(free_space(vec) == elements - 2)
            | constexpr_test(vec[0u] == 1) | constexpr_test(vec[1u] == 2);

      res = emplace_back(vec, 3);
      tr |= constexpr_test(res == no_error) | constexpr_test(size(vec) == 3)
            | constexpr_test(free_space(vec) == elements - 3) | constexpr_test(vec[0u] == 1)
            | constexpr_test(vec[1u] == 2) | constexpr_test(vec[2u] == 3);

      res = vec.emplace_back(4);
      tr |= constexpr_test(res == no_error) | constexpr_test(size(vec) == 4)
            | constexpr_test(free_space(vec) == elements - 4)
            | constexpr_test(std::distance(begin(vec), end(vec)) == size(vec)) | constexpr_test(vec[0u] == 1)
            | constexpr_test(vec[1u] == 2) | constexpr_test(vec[2u] == 3) | constexpr_test(vec[3u] == 4);

      return tr;
    };
    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };

  "test_static_vector_push_back"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 10;
      using vector_type = static_vector<value_type, elements>;
      using enum vector_tune_e;
      using enum vector_outcome_e;

      vector_type vec;
      vec.push_back(value_type{1});

      constexpr_test(size(vec) == 1);
      constexpr_test(vec[0u] == 1);

      value_type const v2{2};
      vec.push_back(v2);

      value_type v3{3};
      vec.push_back(std::move(v3));
      constexpr_test(size(vec) == 3);
      constexpr_test(vec[0u] == 1);
      constexpr_test(vec[1u] == 2);
      constexpr_test(vec[2u] == 3);

      push_back(vec, value_type{1});
      push_back(vec, v2);
      v3 = 3;
      push_back(vec, std::move(v3));
      constexpr_test(size(vec) == 6);
      return {};
    };
    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  auto fn = []
  {
    using vector_type = static_vector<char, 10>;
    vector_type vec{};
    emplace_back(vec, 1);
    emplace_back(vec, 2);
    vec.emplace_back(3);
    vector_type vec2{std::move(vec)};
    return vec2;
  };
  static constexpr auto val = fn();
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_move"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 10;
      using vector_type = static_vector<value_type, elements>;
      // we need to profive {} for vec as with tirvialy copyable internal array would not be initialized
      // in unoccupied space and current c++ standard treats this as not allowed to happen in consteval
      vector_type vec{};
      emplace_back(vec, 1);
      emplace_back(vec, 2);
      vec.emplace_back(3);
      auto res = emplace_back(vec, 4);

      constexpr_test(res == vector_outcome_e::no_error);
      constexpr_test(size(vec) == 4);
      constexpr_test(std::distance(begin(vec), end(vec)) == size(vec));

      std::array<value_type, 4> tst{1, 2, 3, 4};
      constexpr_test(equal(vec, tst));

      vector_type vec2{std::move(vec)};
      if constexpr(concepts::trivially_copyable<value_type>)
        constexpr_test(
          size(vec) == 4
        );  // unchanged as copied by compiler with memcpy, requirement is to leave in valid state
      else
        constexpr_test(size(vec) == 0);
      constexpr_test(size(vec2) == 4);
      constexpr_test(equal(vec2, tst));

      return {};
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };

  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_copy"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 10;
      using vector_type = static_vector<value_type, elements>;
      // we need to profive {} for vec as with tirvialy copyable internal array would not be initialized
      // in unoccupied space and current c++ standard treats this as not allowed to happen in consteval
      vector_type vec{};
      emplace_back(vec, 1);
      emplace_back(vec, 2);
      vec.emplace_back(3);
      auto res = emplace_back(vec, 4);

      constexpr_test(res == vector_outcome_e::no_error);
      constexpr_test(size(vec) == 4);
      constexpr_test(std::distance(begin(vec), end(vec)) == size(vec));

      std::array<value_type, 4> tst{1, 2, 3, 4};
      constexpr_test(equal(vec, tst));

      vector_type vec2{const_cast<vector_type const &>(vec)};
      constexpr_test(size(vec) == 4);
      constexpr_test(size(vec2) == 4);
      constexpr_test(equal(vec, tst));
      constexpr_test(equal(vec2, tst));

      return {};
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_emplace"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 20;
      using vector_type = static_vector<value_type, elements>;
      using enum vector_outcome_e;
      using enum vector_tune_e;

      test_result tr;
      vector_type vec;
        {
        std::array<value_type, 1> expected{1};
        value_type v = 1;
        auto res = emplace(vec, begin(vec), v);
        tr |= constexpr_test(std::same_as<vector_outcome_e, decltype(emplace(vec, begin(vec), v))>)
              | constexpr_test(res == no_error) | constexpr_test(std::distance(begin(vec), end(vec)) == size(vec))
              | constexpr_test(size(vec) == 1) | constexpr_test(equal(vec, expected));
        }
        {
        std::array<value_type, 2> expected{2, 1};
        value_type v = 2;
        emplace<unchecked>(vec, begin(vec), std::move(v));
        tr |= constexpr_test(std::same_as<void, decltype(emplace<unchecked>(vec, begin(vec), v))>);

        tr |= constexpr_test(size(vec) == 2) | constexpr_test(equal(vec, expected));
        }
        {
        std::array<value_type, 3> expected{2, 3, 1};
        value_type v = 3;
        auto res = vec.emplace(begin(vec) + 1, std::move(v));
        tr |= constexpr_test(res == no_error) | constexpr_test(size(vec) == 3) | constexpr_test(equal(vec, expected));
        }
        {
        std::array<value_type, 4> expected{2, 4, 3, 1};
        value_type v = 4;
        auto res = emplace(vec, begin(vec) + 1, std::move(v));
        tr |= constexpr_test(res == no_error) | constexpr_test(size(vec) == 4) | constexpr_test(equal(vec, expected));
        }
        {
        std::array<value_type, 5> expected{2, 4, 3, 1, 5};
        value_type v = 5;
        auto res = emplace(vec, end(vec), std::move(v));
        tr |= constexpr_test(res == no_error) | constexpr_test(size(vec) == 5) | constexpr_test(equal(vec, expected));
        }
      return tr;
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_insert"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 20;
      using vector_type = static_vector<value_type, elements>;

      test_result tr;

      vector_type vec;
        {
        std::array<value_type, 5> tst{1, 2, 3, 4, 5};
        auto res = insert(vec, begin(vec), begin(tst), end(tst));
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 5)
              | constexpr_test(equal(vec, tst));
        }
        {
        std::array<value_type, 3> tst{11, 12, 13};
        std::array<value_type, 8> exp{11, 12, 13, 1, 2, 3, 4, 5};
        auto res = insert(vec, begin(vec), begin(tst), end(tst));
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 8)
              | constexpr_test(equal(vec, exp));
        }
        {
        std::array<value_type, 2> tst{21, 22};
        std::array<value_type, 10> exp{11, 12, 21, 22, 13, 1, 2, 3, 4, 5};
        auto res = insert(vec, begin(vec) + 2, begin(tst), end(tst));
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 10)
              | constexpr_test(equal(vec, exp));
        }
        {
        std::array<value_type, 4> tst{31, 32, 33, 34};
        std::array<value_type, 14> exp{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 4, 5};
        auto res = vec.insert(begin(vec) + 6, begin(tst), end(tst));
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 14)
              | constexpr_test(equal(vec, exp));
        }
        {
        std::array<value_type, 4> tst{41, 42, 43, 44};
        std::array<value_type, 18> exp{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5};
        auto res = insert(vec, begin(vec) + 12, begin(tst), end(tst));
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 18)
              | constexpr_test(equal(vec, exp));
        }
        {
        std::array<value_type, 2> tst{51, 52};
        std::array<value_type, 20> exp{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5, 51, 52};
        auto res = insert(vec, end(vec), begin(tst), end(tst));
        //     dump(vec);
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 20)
              | constexpr_test(equal(vec, exp));
        }
        {
        std::array<value_type, 2> tst{51, 52};
        std::array<value_type, 20> exp{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5, 51, 52};
        auto res = insert(vec, end(vec), begin(tst), end(tst));
        //     dump(vec);
        tr |= constexpr_test(res == vector_outcome_e::out_of_storage) | constexpr_test(size(vec) == 20)
              | constexpr_test(equal(vec, exp));
        }
      return tr;
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_insert_moving"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      using std::make_move_iterator;

      auto constexpr elements = 20;
      using vector_type = static_vector<value_type, elements>;
      test_result tr;
      vector_type vec;
        {
        std::array<value_type, 5> tst{1, 2, 3, 4, 5};
        std::array<value_type, 5> exp{1, 2, 3, 4, 5};
        std::array<value_type, 5> exp2{};
        auto res = insert(vec, begin(vec), make_move_iterator(begin(tst)), make_move_iterator(end(tst)));
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 5)
              | constexpr_test(equal(vec, exp));
        // trivial dont clean up after themselfs
        if constexpr(not std::is_trivially_destructible_v<value_type>)
          tr |= constexpr_test(equal(tst, exp2));
        }
        {
        std::array<value_type, 3> tst{11, 12, 13};
        std::array<value_type, 8> exp{11, 12, 13, 1, 2, 3, 4, 5};
        auto res = vec.insert(begin(vec), make_move_iterator(begin(tst)), make_move_iterator(end(tst)));
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 8)
              | constexpr_test(equal(vec, exp));
        }

      return tr;
    };

    result |= run_constexpr_test<traits_list_move>(fn_tmpl);
    // gcc libstdc++ bug missing constexpr
    // https://gcc.gnu.org/bugzilla/show_bug.cgi?id=102358
    //   result |= run_consteval_test<constexpr_traits_list>(constexpr_static_vector_test_insert_moving);
    result |= run_constexpr_test<constexpr_traits_list>(fn_tmpl);
  };

  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_erase_at_end"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 20;
      using vector_type = static_vector<value_type, elements>;
      test_result tr;
      vector_type vec;
      std::array<value_type, 20> tst{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5, 51, 52};
      insert(vec, end(vec), begin(tst), end(tst));
      auto res = erase_at_end(vec, begin(vec));
      tr |= constexpr_test(size(vec) == 0) | constexpr_test(end(vec) == res);

      insert(vec, end(vec), begin(tst), end(tst));
      res = vec.erase_at_end(begin(vec) + 5);
      tr |= constexpr_test(size(vec) == 5) | constexpr_test(begin(vec) + 5 == res)
            | constexpr_test(equal(vec, std::span(begin(tst), 5)));

      return tr;
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_erase_range"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 20;
      using vector_type = static_vector<value_type, elements>;
      test_result tr;
      vector_type vec;
      std::array<value_type, 20> tst{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5, 51, 52};
      insert(vec, end(vec), begin(tst), end(tst));

      auto res = erase(vec, begin(vec) + 2, begin(vec) + 4);
      tr |= constexpr_test(size(vec) == 18) | constexpr_test(res == begin(vec) + 2) | constexpr_test(at(vec, 2u) == 13)
            | constexpr_test(at(vec, 3u) == 1) | constexpr_test(at(vec, 4u) == 31) | constexpr_test(at(vec, 17u) == 52);

      res = vec.erase(begin(vec) + 3, begin(vec) + 3);
      tr |= constexpr_test(size(vec) == 18) | constexpr_test(res == begin(vec) + 3) | constexpr_test(at(vec, 2u) == 13)
            | constexpr_test(at(vec, 3u) == 1) | constexpr_test(at(vec, 4u) == 31) | constexpr_test(at(vec, 17u) == 52);

      return tr;
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_erase"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 20;
      using vector_type = static_vector<value_type, elements>;
      test_result tr;
      vector_type vec;
      std::array<value_type, 20> tst{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5, 51, 52};
      insert(vec, end(vec), begin(tst), end(tst));

      auto res = erase(vec, begin(vec) + 2);
      tr |= constexpr_test(size(vec) == 19) | constexpr_test(res == begin(vec) + 2) | constexpr_test(at(vec, 2u) == 22)
            | constexpr_test(at(vec, 3u) == 13) | constexpr_test(at(vec, 4u) == 1) | constexpr_test(at(vec, 18u) == 52);

      res = erase(vec, end(vec) - 1);
      tr |= constexpr_test(res == end(vec)) | constexpr_test(size(vec) == 18) | constexpr_test(at(vec, 17u) == 51);

      res = vec.erase(begin(vec));
      tr |= constexpr_test(res == begin(vec)) | constexpr_test(size(vec) == 17) | constexpr_test(at(vec, 0u) == 12)
            | constexpr_test(at(vec, 16u) == 51);

      return tr;
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_split_by_half"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      test_result tr;
        {
        auto constexpr elements = 20;
        using vector_type = static_vector<value_type, elements>;
        vector_type vec;
        std::array<value_type, 20> tst{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5, 51, 52};
        insert(vec, end(vec), begin(tst), end(tst));
        vector_type vec2;
        auto res = split_by_half(vec, vec2);
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 10)
              | constexpr_test(size(vec2) == 10) | constexpr_test(equal(vec, std::span(begin(tst), 10)))
              | constexpr_test(equal(vec2, std::span(begin(tst) + 10, 10)));
        }
        {
        auto constexpr elements = 20;
        using vector_type = static_vector<value_type, elements>;
        vector_type vec;
        std::array<value_type, 20> tst{11, 12, 21, 22, 13, 1, 31, 32, 33, 34, 2, 3, 41, 42, 43, 44, 4, 5, 51, 52};
        insert(vec, end(vec), begin(tst), end(tst));
        vector_type vec2;
        insert(vec2, end(vec2), begin(tst), begin(tst) + 10);
        auto res = split_by_half(vec, vec2);
        tr |= constexpr_test(res == vector_outcome_e::no_error) | constexpr_test(size(vec) == 10)
              | constexpr_test(size(vec2) == 20) | constexpr_test(equal(vec, std::span(begin(tst), 10)))
              | constexpr_test(equal(vec2, std::span(begin(tst), 20)));
        }
      return tr;
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_resize"_test = [&result]
  {
    auto constexpr_static_vector_resize = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 20;
      using vector_type = static_vector<value_type, elements>;
      test_result tr;
      vector_type vec;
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
        vec.resize(5);
        std::array<value_type, 5> expected{};
        std::iota(begin(expected), end(expected), value_type(1));
        tr |= constexpr_test(size(vec) == 5) | constexpr_test(equal(vec, expected));
        }

      return tr;
    };

    result |= run_constexpr_test<traits_list>(constexpr_static_vector_resize);
    result |= run_consteval_test<constexpr_traits_list>(constexpr_static_vector_resize);
  };
  //---------------------------------------------------------------------------------------------------------
  "test_static_vector_swap"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 10;
      using vector_type = static_vector<value_type, elements>;
      // we need to profive {} for vec as with tirvialy copyable internal array would not be initialized
      // in unoccupied space and current c++ standard treats this as not allowed to happen in consteval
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
      return {};
    };

    result |= run_constexpr_test<traits_list>(fn_tmpl);
    result |= run_consteval_test<constexpr_traits_list>(fn_tmpl);
  };

  "test_static_vector_relocation_of_small_vector"_test = [&result]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      auto constexpr elements = 10;
      std::array<value_type, 127> test_values{};
      std::iota(begin(test_values), end(test_values), value_type(1));
      using sst = static_vector<value_type, elements>;
      using st = small_vector<sst, uint32_t, 0u>;  // using small vector to trigger relocation of elements

      std::span sv0{test_values.begin(), std::next(test_values.begin(), 1)};
      std::span sv1{test_values.begin(), std::next(test_values.begin(), 5)};
      std::span sv2{test_values.begin() + 5, std::next(test_values.begin(), 8)};
      std::span sv3{test_values.begin() + 45, std::next(test_values.begin(), 49)};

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

    using consteval_test_type_list_2 = metatests::type_list<
      uint8_t,
      uint16_t,
      uint32_t,
      uint64_t,
      non_trivial,
      non_trivial_ptr,
      non_trivial_ptr_except,
      non_trivial_ptr_except_copy>;
    result |= run_constexpr_test<consteval_test_type_list_2>(fn_tmpl);
  };
  return result ? EXIT_SUCCESS : EXIT_FAILURE;
  }

// regression: an insert count larger than size_type can hold was truncated before the free space check
static boost::ut::suite static_vector_insert_count = []
{
  using namespace boost::ut;
  using vector_type = small_vectors::static_vector<int, 200>;
  static_assert(std::same_as<uint8_t, vector_type::size_type>);

  "insert_count_over_size_type"_test = []
  {
    std::vector<int> source;
    source.resize(300u, 7);
    for(bool const at_end: {false, true})
      {
      vector_type vec;
      for(int value{}; value != 100; ++value)
        vec.emplace_back(value);
      auto const itpos{at_end ? vec.end() : vec.begin()};
      auto const res{small_vectors::insert(vec, itpos, source.begin(), source.end())};
      expect(res == small_vectors::vector_outcome_e::out_of_storage)
        << "at end " << at_end << ", result " << static_cast<int>(res);
      expect(vec.size() == 100u) << "at end " << at_end << ", size " << unsigned(vec.size());
      expect(vec.front() == 0 and vec.back() == 99) << "at end " << at_end << ", elements changed";
      }
  };
};

// regression: with an odd size the check counted the lower half and the split moved the upper half
static boost::ut::suite static_vector_split_by_half_odd = []
{
  using namespace boost::ut;
  using vector_type = small_vectors::static_vector<int, 8>;

  auto make_vector{
    [](int count) -> vector_type
    {
      vector_type vec;
      for(int value{}; value != count; ++value)
        vec.emplace_back(value);
      return vec;
    }
  };

  "split_by_half_odd_no_space"_test = [&make_vector]
  {
    vector_type vec1{make_vector(7)};
    vector_type vec2{make_vector(5)};
    auto const res{small_vectors::split_by_half(vec1, vec2)};
    expect(res == small_vectors::vector_outcome_e::out_of_storage) << "result " << static_cast<int>(res);
    expect(vec1.size() == 7u) << "vec1 size " << unsigned(vec1.size());
    expect(vec2.size() == 5u) << "vec2 size " << unsigned(vec2.size());
  };

  "split_by_half_odd_space"_test = [&make_vector]
  {
    vector_type vec1{make_vector(7)};
    vector_type vec2{make_vector(4)};
    auto const res{small_vectors::split_by_half(vec1, vec2)};
    expect(res == small_vectors::vector_outcome_e::no_error) << "result " << static_cast<int>(res);
    expect(vec1.size() == 3u) << "vec1 size " << unsigned(vec1.size());
    expect(vec2.size() == 8u) << "vec2 size " << unsigned(vec2.size());
    expect(vec2.back() == 6) << "vec2 back " << vec2.back();
  };
};

// regression: assignment of a vector to itself destroyed its elements
static boost::ut::suite static_vector_self_assignment = []
{
  using namespace boost::ut;
  using vector_type = small_vectors::static_vector<std::string, 4>;
  static_assert(not small_vectors::concepts::trivially_copyable<std::string>);

  auto make_vector{
    []() -> vector_type
    {
      vector_type vec;
      vec.emplace_back("first element longer than the small string buffer");
      vec.emplace_back("second element longer than the small string buffer");
      return vec;
    }
  };

  "self_copy_assignment"_test = [&make_vector]
  {
    vector_type vec{make_vector()};
    vector_type const & alias{vec};
    vec = alias;
    expect(std::ranges::equal(vec, make_vector())) << "size " << unsigned(vec.size());
  };

  "self_move_assignment"_test = [&make_vector]
  {
    vector_type vec{make_vector()};
    vector_type & alias{vec};
    vec = std::move(alias);
    expect(vec.size() <= vec.capacity()) << "size " << unsigned(vec.size());
    expect(std::ranges::equal(vec, make_vector())) << "size " << unsigned(vec.size());
  };
};

// regression: push_back into a full static_vector dropped the element without any report
static boost::ut::suite static_vector_push_back_full = []
{
  using namespace boost::ut;
  using vector_type = small_vectors::static_vector<int, 4>;
  static_assert(not noexcept(std::declval<vector_type &>().push_back(1)));
  static_assert(not noexcept(small_vectors::push_back(std::declval<vector_type &>(), 1)));

  "push_back_full_throws"_test = []
  {
    auto const make_full = []
    {
      vector_type vec;
      for(int value{}; value != 4; ++value)
        vec.emplace_back(value);
      return vec;
    };
    auto const expected_elements{make_full()};

    vector_type member{make_full()};
    expect(throws<std::bad_alloc>([&member] { member.push_back(9); })) << "member push_back";
    expect(std::ranges::equal(member, expected_elements)) << "member push_back changed the vector";

    vector_type free{make_full()};
    expect(throws<std::bad_alloc>([&free] { small_vectors::push_back(free, 9); })) << "free push_back";
    expect(std::ranges::equal(free, expected_elements)) << "free push_back changed the vector";
  };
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

static boost::ut::suite static_vector_copy_noexcept = []
{
  using namespace boost::ut;
  using element_type = nothrow_default_throwing_copy;
  using vector_type = small_vectors::static_vector<element_type, 16>;
  static_assert(not std::is_nothrow_copy_constructible_v<vector_type>);

  "static_vector_copy_noexcept"_test = []
  {
    element_type::copies_left = 1'000'000;
    vector_type source;
    for(int index{}; index != 8; ++index)
      source.emplace_back();
    int const alive_before{element_type::alive};

    element_type::copies_left = 3;
    expect(throws<std::runtime_error>([&source] { vector_type const copy{source}; })) << "copy constructor";
    expect(element_type::alive == alive_before) << "copy constructor, alive " << element_type::alive;

    element_type::copies_left = 1'000'000;
    vector_type target;
    target.emplace_back();
    element_type::copies_left = 3;
    expect(throws<std::runtime_error>([&source, &target] { target = source; })) << "copy assignment";
    expect(element_type::alive <= alive_before + 1) << "copy assignment, alive " << element_type::alive;
  };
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

static boost::ut::suite static_vector_insert_noexcept = []
{
  using namespace boost::ut;
  using element_type = nothrow_move_throwing_copy;
  using vector_type = small_vectors::static_vector<element_type, 16>;
  static_assert(std::is_nothrow_move_constructible_v<element_type>);
  static_assert(not std::is_nothrow_copy_constructible_v<element_type>);

  "static_vector_insert_noexcept"_test = []
  {
    expect(
      not noexcept(std::declval<vector_type &>().insert(
        std::declval<vector_type::iterator>(), std::declval<element_type *>(), std::declval<element_type *>()
      ))
    ) << "insert from lvalue iterators is noexcept";

    element_type::copies_left = 1'000'000;
    std::array<element_type, 4> source{};
    vector_type vec;
    vec.emplace_back();
    vec.emplace_back();
    int const alive_before{element_type::alive};

    element_type::copies_left = 1;
    expect(throws<std::runtime_error>([&vec, &source] { vec.insert(vec.begin(), source.begin(), source.end()); }))
      << "insert at begin";
    expect(vec.size() == 2u) << "insert at begin, size " << vec.size();
    expect(element_type::alive == alive_before) << "insert at begin, alive " << element_type::alive;

    element_type::copies_left = 1;
    expect(throws<std::runtime_error>([&vec, &source] { vec.insert(vec.end(), source.begin(), source.end()); }))
      << "insert at end";
    expect(vec.size() == 2u) << "insert at end, size " << vec.size();
    expect(element_type::alive == alive_before) << "insert at end, alive " << element_type::alive;
  };
};

// regression: insert from iterators and emplace in the free space assign the elements that they shift, while their
// noexcept came only from the construction, a throwing assignment ended the program
namespace static_insert_assign_noexcept_types
  {
using namespace exceptdecl_test_types;

template<typename element_type>
using vector_t = small_vectors::static_vector<element_type, 16>;

template<typename element_type, typename source_iterator>
inline constexpr bool insert_noexcept = noexcept(std::declval<vector_t<element_type> &>().insert(
  std::declval<typename vector_t<element_type>::iterator>(),
  std::declval<source_iterator>(),
  std::declval<source_iterator>()
));

template<typename element_type, typename... Args>
inline constexpr bool emplace_noexcept = noexcept(std::declval<vector_t<element_type> &>().emplace(
  std::declval<typename vector_t<element_type>::iterator>(), std::declval<Args>()...
));

static_assert(insert_noexcept<int, int *>);
static_assert(insert_noexcept<throwing_copy_assign_t, std::move_iterator<throwing_copy_assign_t *>>);
static_assert(not insert_noexcept<throwing_copy_assign_t, throwing_copy_assign_t *>);
static_assert(not insert_noexcept<throwing_move_assign_t, throwing_move_assign_t *>);
static_assert(not insert_noexcept<throwing_move_t, throwing_move_t *>);

static_assert(emplace_noexcept<int, int>);
static_assert(emplace_noexcept<throwing_copy_assign_t>);
static_assert(not emplace_noexcept<throwing_move_assign_t>);
static_assert(not emplace_noexcept<throwing_move_t>);
static_assert(not emplace_noexcept<throwing_from_int_t, int>);

// the unchecked emplace was always noexcept, whatever the element
template<typename element_type, typename... Args>
inline constexpr bool emplace_unchecked_noexcept
  = noexcept(std::declval<vector_t<element_type> &>().template emplace<small_vectors::vector_tune_e::unchecked>(
    std::declval<typename vector_t<element_type>::iterator>(), std::declval<Args>()...
  ));

static_assert(emplace_unchecked_noexcept<int, int>);
static_assert(emplace_unchecked_noexcept<throwing_copy_assign_t>);
static_assert(not emplace_unchecked_noexcept<throwing_move_assign_t>);
static_assert(not emplace_unchecked_noexcept<throwing_move_t>);
static_assert(not emplace_unchecked_noexcept<throwing_from_int_t, int>);

// emplace_back only constructs at the end, a static_vector does not relocate; the unchecked emplace_back was always
// noexcept, the checked one also required a nothrow move
template<vector_tune_e tune, typename element_type, typename... Args>
inline constexpr bool emplace_back_noexcept
  = noexcept(std::declval<vector_t<element_type> &>().template emplace_back<tune>(std::declval<Args>()...));

static_assert(emplace_back_noexcept<vector_tune_e::checked, int, int>);
static_assert(emplace_back_noexcept<vector_tune_e::checked, throwing_move_t>);
static_assert(emplace_back_noexcept<vector_tune_e::checked, throwing_move_assign_t>);
static_assert(emplace_back_noexcept<vector_tune_e::checked, throwing_from_int_t>);
static_assert(not emplace_back_noexcept<vector_tune_e::checked, throwing_from_int_t, int>);

static_assert(emplace_back_noexcept<vector_tune_e::unchecked, int, int>);
static_assert(emplace_back_noexcept<vector_tune_e::unchecked, throwing_move_t>);
static_assert(emplace_back_noexcept<vector_tune_e::unchecked, throwing_move_assign_t>);
static_assert(emplace_back_noexcept<vector_tune_e::unchecked, throwing_from_int_t>);
static_assert(not emplace_back_noexcept<vector_tune_e::unchecked, throwing_from_int_t, int>);
  }  // namespace static_insert_assign_noexcept_types

static boost::ut::suite static_vector_insert_assign_noexcept = []
{
  using namespace boost::ut;
  using element_type = exceptdecl_test_types::counted_throwing_assign_t;
  using vector_type = small_vectors::static_vector<element_type, 16>;

  "static_vector_insert_assign_noexcept"_test = []
  {
    element_type::assignments_left = 1'000'000;
    std::array<element_type, 4> source{};
    vector_type vec;
    vec.emplace_back();
    vec.emplace_back();
    vec.emplace_back();
    vec.emplace_back();
    int const alive_outside{element_type::alive - static_cast<int>(vec.size())};

    // fewer new elements than the elements behind the position: std::move_backward throws
    element_type::assignments_left = 0;
    expect(
      throws<std::runtime_error>([&vec, &source]
                                 { vec.insert(vec.begin(), source.begin(), std::next(source.begin(), 2)); })
    ) << "insert of 2 before 4";
    expect(element_type::alive == alive_outside + static_cast<int>(vec.size()))
      << "insert of 2 before 4, alive " << element_type::alive << " size " << vec.size();

    // emplace before elements: std::move_backward throws
    expect(throws<std::runtime_error>([&vec] { vec.emplace(vec.begin()); })) << "emplace before elements";
    expect(element_type::alive == alive_outside + static_cast<int>(vec.size()))
      << "emplace before elements, alive " << element_type::alive << " size " << vec.size();

    // unchecked emplace before elements: std::move_backward throws
    expect(throws<std::runtime_error>([&vec] { vec.emplace<small_vectors::vector_tune_e::unchecked>(vec.begin()); }))
      << "unchecked emplace before elements";
    expect(element_type::alive == alive_outside + static_cast<int>(vec.size()))
      << "unchecked emplace before elements, alive " << element_type::alive << " size " << vec.size();
    element_type::assignments_left = 1'000'000;
  };
};

// regression: the unchecked emplace_back was always noexcept, a throwing construction of the element ended the program
static boost::ut::suite static_vector_emplace_back_noexcept = []
{
  using namespace boost::ut;
  using element_type = exceptdecl_test_types::counted_throwing_from_int_t;
  using vector_type = small_vectors::static_vector<element_type, 16>;

  "static_vector_emplace_back_unchecked_throw"_test = []
  {
    vector_type vec;
    vec.emplace_back();
    vec.emplace_back();
    int const alive_before{element_type::alive};

    expect(throws<std::runtime_error>([&vec] { vec.emplace_back<vector_tune_e::unchecked>(1); }))
      << "unchecked emplace_back with a throwing construction";
    expect(vec.size() == 2u) << "unchecked emplace_back with a throwing construction, size " << vec.size();
    expect(element_type::alive == alive_before)
      << "unchecked emplace_back with a throwing construction, alive " << element_type::alive;
  };
};

// regression: move assignment and swap were noexcept by the assignment of the element, a throwing move ended the
// program
namespace
  {
struct nothrow_assign_throwing_move
  {
  // number of constructions from another object that succeed before the next one throws, set by the test
  static inline int constructions_left{};
  // number of living objects
  static inline int alive{};
  int value{};

  explicit nothrow_assign_throwing_move(int v) noexcept : value{v} { ++alive; }

  nothrow_assign_throwing_move(nothrow_assign_throwing_move const & rh) : value{rh.value} { count(); }

  auto operator=(nothrow_assign_throwing_move const & rh) noexcept -> nothrow_assign_throwing_move & = default;

  ~nothrow_assign_throwing_move() { --alive; }

private:
  static void count()
    {
    if(constructions_left == 0)
      throw std::runtime_error{"nothrow_assign_throwing_move"};
    --constructions_left;
    ++alive;
    }
  };
  }  // namespace

static boost::ut::suite vectors_assignment_noexcept = []
{
  using namespace boost::ut;
  using element_type = nothrow_assign_throwing_move;
  using static_type = small_vectors::static_vector<element_type, 16>;
  using small_type = small_vectors::small_vector<element_type, uint32_t, 16u>;
  static_assert(not small_vectors::concepts::is_trivially_relocatable<element_type>);
  static_assert(not std::is_nothrow_move_assignable_v<static_type>);
  static_assert(not std::is_nothrow_copy_assignable_v<static_type>);
  static_assert(not std::is_nothrow_move_assignable_v<small_type>);
  static_assert(not noexcept(std::declval<small_type &>().assign(std::declval<small_type &&>())));
  static_assert(not noexcept(std::declval<static_type &>().swap(std::declval<static_type &>())));
  static_assert(not noexcept(std::declval<small_type &>().swap(std::declval<small_type &>())));
  // copy assignment from another buffer size may allocate, also for an element with noexcept copy
  using int_small = small_vectors::small_vector<int, uint32_t, 4u>;
  static_assert(not noexcept(
    std::declval<int_small &>().assign(std::declval<small_vectors::small_vector<int, uint32_t, 8u> const &>())
  ));

  // regression: the elements of the target were destroyed and its size was set only after the relocation, so after a
  // throw the destructor destroyed them again; the exact number of living objects shows a double destruction
  auto const move_assignment_throw = []<typename vector_type>(int target_size)
  {
    int const alive_at_start{element_type::alive};
      {
      element_type::constructions_left = 1'000'000;
      vector_type source;
      for(int index{}; index != 8; ++index)
        source.emplace_back(index);
      vector_type target;
      for(int index{}; index != target_size; ++index)
        target.emplace_back(-index);

      element_type::constructions_left = 3;
      expect(throws<std::runtime_error>([&source, &target] { target = std::move(source); })) << "move assignment";
      expect(target.empty()) << "target size after a throw " << static_cast<std::size_t>(target.size());
      expect(source.size() == 8u) << "source size after a throw " << static_cast<std::size_t>(source.size());
      expect(element_type::alive == alive_at_start + 8) << "alive after a throw " << element_type::alive;
      }
    expect(element_type::alive == alive_at_start) << "alive after destruction " << element_type::alive;
  };

  "static_vector_move_assignment_throw"_test
    = [&move_assignment_throw] { move_assignment_throw.template operator()<static_type>(1); };

  "small_vector_buffered_move_assignment_throw"_test
    = [&move_assignment_throw] { move_assignment_throw.template operator()<small_type>(1); };

  "small_vector_dynamic_move_assignment_throw"_test
    = [&move_assignment_throw] { move_assignment_throw.template operator()<small_type>(20); };
};

// regression: emplace before elements built the element with braces, so a std::vector<int> from (2, 7) got the values
// 2 and 7 instead of two sevens and a std::string from (size_t, char) did not compile; an argument that refers to an
// element of the same vector was read after the elements behind the position moved
static boost::ut::suite static_vector_emplace_middle = []
{
  using namespace boost::ut;
  using small_vectors::vector_outcome_e;

  "static_vector_emplace_middle_count_and_value"_test = []
  {
    small_vectors::static_vector<std::vector<int>, 4> vec;
    vec.emplace_back(1u, 1);
    vec.emplace_back(1u, 2);
    expect(fatal(vec.emplace(vec.begin(), 2u, 7) == vector_outcome_e::no_error)) << "emplace";
    expect(fatal(vec.size() == 3u)) << "size " << static_cast<std::size_t>(vec.size());
    expect(vec[0u] == std::vector<int>(2u, 7))
      << "new element, size " << vec[0u].size() << " first " << vec[0u].front() << " last " << vec[0u].back();
    expect(vec[1u] == std::vector<int>(1u, 1) and vec[2u] == std::vector<int>(1u, 2)) << "elements behind it";
  };

  "static_vector_emplace_middle_count_and_char"_test = []
  {
    small_vectors::static_vector<std::string, 4> vec;
    vec.emplace_back("b");
    expect(fatal(vec.emplace(vec.begin(), std::size_t{3u}, 'a') == vector_outcome_e::no_error)) << "emplace";
    expect(fatal(vec.size() == 2u)) << "size " << static_cast<std::size_t>(vec.size());
    expect(vec[0u] == std::string(3u, 'a') and vec[1u] == std::string("b")) << "values " << vec[0u] << ' ' << vec[1u];
  };

  // long texts, so the value is in the memory of the heap and a moved text is empty
  "static_vector_emplace_middle_own_element"_test = []
  {
    small_vectors::static_vector<std::string, 8> vec;
    std::vector<std::string> expected;
    for(int index{}; index != 3; ++index)
      {
      vec.emplace_back(40u, static_cast<char>('a' + index));
      expected.emplace_back(40u, static_cast<char>('a' + index));
      }
    expected.insert(expected.begin(), std::string(40u, 'b'));
    expect(fatal(vec.emplace(vec.begin(), vec[1u]) == vector_outcome_e::no_error)) << "emplace";
    expect(fatal(vec.size() == 4u)) << "size " << static_cast<std::size_t>(vec.size());
    expect(std::ranges::equal(vec, expected)) << "first " << vec[0u] << " second " << vec[1u];
  };
};

#include <small_vectors/exceptdecl/nothrow_emplace.h>
#include <small_vectors/exceptdecl/nothrow_emplace_back.h>
#include <small_vectors/exceptdecl/nothrow_insert.h>
#include <small_vectors/exceptdecl/nothrow_compare.h>
#include <small_vectors/exceptdecl/nothrow_emplace_back_relocate.h>
#include <small_vectors/exceptdecl/nothrow_equality_comparable_with.h>
#include <small_vectors/exceptdecl/nothrow_range_swappable.h>
#include <small_vectors/exceptdecl/nothrow_relocatable.h>
#include <small_vectors/exceptdecl/nothrow_relocatable_default_constructible.h>
#include <small_vectors/exceptdecl/nothrow_relocatable_or_copyable.h>
#include <small_vectors/exceptdecl/nothrow_small_vector_swappable.h>
#include <small_vectors/exceptdecl/nothrow_three_way_comparable_with.h>
#include <small_vectors/algo/bound_leaning_lower_bound.h>
#include <small_vectors/detail/adapter_iterator.h>
#include <small_vectors/small_vector.h>
#include <small_vectors/static_vector.h>
#include <small_vectors/utils/strong_function.h>
#include <exceptdecl_test_types.h>
#include <unit_test_core.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace
  {
using namespace exceptdecl_test_types;
namespace exceptdecl = small_vectors::exceptdecl;

// domain: every operation noexcept
static_assert(exceptdecl::nothrow_emplace<int>);
static_assert(exceptdecl::nothrow_emplace<int, int>);
static_assert(exceptdecl::nothrow_emplace<throwing_from_int_t>);
static_assert(exceptdecl::nothrow_emplace<throwing_copy_assign_t, throwing_copy_assign_t const &>);
static_assert(exceptdecl::nothrow_emplace_back<int>);
static_assert(exceptdecl::nothrow_emplace_back<int, int>);
static_assert(exceptdecl::nothrow_emplace_back<throwing_from_int_t>);
static_assert(exceptdecl::nothrow_emplace_back<throwing_move_t>);
static_assert(exceptdecl::nothrow_emplace_back<throwing_move_assign_t>);
static_assert(exceptdecl::nothrow_insert<int, int &>);
static_assert(exceptdecl::nothrow_insert<int, int &&>);
static_assert(exceptdecl::nothrow_insert<throwing_copy_assign_t, throwing_copy_assign_t &&>);

static_assert(exceptdecl::nothrow_relocatable<int>);
static_assert(exceptdecl::nothrow_relocatable<throwing_copy_t>);
static_assert(exceptdecl::nothrow_relocatable<relocatable_throwing_move_t>);
static_assert(exceptdecl::nothrow_relocatable_or_copyable<int>);
static_assert(exceptdecl::nothrow_relocatable_or_copyable<throwing_move_t>);
static_assert(exceptdecl::nothrow_relocatable_or_copyable<throwing_copy_t>);
static_assert(exceptdecl::nothrow_range_swappable<int>);
static_assert(exceptdecl::nothrow_range_swappable<throwing_copy_t>);
static_assert(exceptdecl::nothrow_small_vector_swappable<throwing_move_t, 0>);
static_assert(exceptdecl::nothrow_small_vector_swappable<throwing_swap_t, 0>);
static_assert(exceptdecl::nothrow_small_vector_swappable<throwing_copy_t, 4>);
static_assert(exceptdecl::nothrow_relocatable_default_constructible<int>);
static_assert(exceptdecl::nothrow_relocatable_default_constructible<relocatable_throwing_move_t>);
static_assert(exceptdecl::nothrow_emplace_back_relocate<int, int>);
static_assert(exceptdecl::nothrow_emplace_back_relocate<relocatable_throwing_move_t>);
static_assert(exceptdecl::nothrow_compare<std::less<>, int *, int>);
static_assert(exceptdecl::nothrow_equality_comparable_with<int *, int const *>);
static_assert(exceptdecl::nothrow_three_way_comparable_with<int *, int const *>);

// outside the domain: one type per operation that can throw
static_assert(not exceptdecl::nothrow_emplace<throwing_from_int_t, int>);
static_assert(not exceptdecl::nothrow_emplace<throwing_move_t>);
static_assert(not exceptdecl::nothrow_emplace<throwing_move_assign_t>);
static_assert(not exceptdecl::nothrow_emplace<std::string, char const *>);

static_assert(not exceptdecl::nothrow_emplace_back<throwing_from_int_t, int>);
static_assert(not exceptdecl::nothrow_emplace_back<std::string, char const *>);

static_assert(not exceptdecl::nothrow_insert<throwing_from_int_t, int &>);
static_assert(not exceptdecl::nothrow_insert<throwing_move_t, throwing_move_t const &>);
static_assert(not exceptdecl::nothrow_insert<throwing_move_assign_t, throwing_move_assign_t const &>);
static_assert(not exceptdecl::nothrow_insert<throwing_copy_assign_t, throwing_copy_assign_t const &>);

static_assert(not exceptdecl::nothrow_relocatable<throwing_move_t>);
static_assert(not exceptdecl::nothrow_relocatable_or_copyable<throwing_move_and_copy_t>);
static_assert(not exceptdecl::nothrow_range_swappable<throwing_move_t>);
static_assert(not exceptdecl::nothrow_range_swappable<throwing_swap_t>);
// the move throws although the type is declared trivially relocatable, because the common part is swapped
static_assert(not exceptdecl::nothrow_range_swappable<relocatable_throwing_move_t>);
static_assert(not exceptdecl::nothrow_small_vector_swappable<throwing_move_t, 4>);
static_assert(not exceptdecl::nothrow_small_vector_swappable<throwing_swap_t, 4>);
static_assert(not exceptdecl::nothrow_relocatable_default_constructible<throwing_move_t>);
static_assert(not exceptdecl::nothrow_relocatable_default_constructible<throwing_default_t>);
static_assert(not exceptdecl::nothrow_emplace_back_relocate<throwing_from_int_t, int>);
static_assert(not exceptdecl::nothrow_emplace_back_relocate<throwing_move_t, throwing_move_t const &>);
static_assert(not exceptdecl::nothrow_compare<throwing_less_t, int *, int>);
static_assert(
  not exceptdecl::nothrow_equality_comparable_with<throwing_compare_iterator_t, throwing_compare_iterator_t>
);
static_assert(
  not exceptdecl::nothrow_three_way_comparable_with<throwing_compare_iterator_t, throwing_compare_iterator_t>
);
// a type without the operation is outside the domain, not an error
static_assert(not exceptdecl::nothrow_equality_comparable_with<int *, double *>);
static_assert(not exceptdecl::nothrow_three_way_comparable_with<int *, double *>);

// functions with a condition of exceptdecl: noexcept inside the domain and not noexcept outside it
template<typename T>
using small_vector_t = small_vectors::small_vector<T, uint32_t, 4>;
template<typename T>
using static_vector_t = small_vectors::static_vector<T, 4>;
template<typename T>
using context_t = small_vectors::detail::internal_data_context_t<small_vector_t<T>>;

template<typename T>
consteval auto small_vector_noexcept_move() -> bool
  {
  return std::is_nothrow_move_constructible_v<small_vector_t<T>>
         and std::is_nothrow_move_constructible_v<static_vector_t<T>>;
  }

template<typename T>
consteval auto small_vector_noexcept_move_assign() -> bool
  {
  return std::is_nothrow_move_assignable_v<small_vector_t<T>>
         and noexcept(std::declval<small_vector_t<T> &>().assign(std::declval<small_vector_t<T> &&>()))
         and std::is_nothrow_move_assignable_v<static_vector_t<T>>;
  }

template<typename T>
consteval auto any_vector_noexcept_move_assign() -> bool
  {
  return std::is_nothrow_move_assignable_v<small_vector_t<T>>
         or noexcept(std::declval<small_vector_t<T> &>().assign(std::declval<small_vector_t<T> &&>()))
         or std::is_nothrow_move_assignable_v<static_vector_t<T>>;
  }

template<typename T>
consteval auto vectors_noexcept_swap() -> bool
  {
  return noexcept(std::declval<small_vector_t<T> &>().swap(std::declval<small_vector_t<T> &>()))
         and noexcept(std::declval<static_vector_t<T> &>().swap(std::declval<static_vector_t<T> &>()))
         and noexcept(small_vectors::detail::uninitialized_uneven_range_swap(
           std::declval<T *>(), std::size_t{}, std::declval<T *>(), std::size_t{}
         ));
  }

template<typename T>
consteval auto any_vector_noexcept_swap() -> bool
  {
  return noexcept(std::declval<small_vector_t<T> &>().swap(std::declval<small_vector_t<T> &>()))
         or noexcept(std::declval<static_vector_t<T> &>().swap(std::declval<static_vector_t<T> &>()))
         or noexcept(small_vectors::detail::uninitialized_uneven_range_swap(
           std::declval<T *>(), std::size_t{}, std::declval<T *>(), std::size_t{}
         ));
  }

template<typename T>
consteval auto relocation_noexcept() -> bool
  {
  namespace detail = small_vectors::detail;
  return noexcept(detail::reserve(std::declval<small_vector_t<T> &>(), uint32_t{}))
         and noexcept(detail::shrink_to_fit(std::declval<small_vector_t<T> &>()))
         and noexcept(detail::relocate_elements_dyn(
           std::declval<small_vector_t<T> &>(), std::declval<context_t<T> const &>(), uint32_t{}
         ))
         and noexcept(
           detail::relocate_elements_static(std::declval<small_vector_t<T> &>(), std::declval<context_t<T> const &>())
         );
  }

template<typename T>
consteval auto any_relocation_noexcept() -> bool
  {
  namespace detail = small_vectors::detail;
  return noexcept(detail::reserve(std::declval<small_vector_t<T> &>(), uint32_t{}))
         or noexcept(detail::shrink_to_fit(std::declval<small_vector_t<T> &>()))
         or noexcept(detail::relocate_elements_dyn(
           std::declval<small_vector_t<T> &>(), std::declval<context_t<T> const &>(), uint32_t{}
         ))
         or noexcept(
           detail::relocate_elements_static(std::declval<small_vector_t<T> &>(), std::declval<context_t<T> const &>())
         );
  }

template<typename T>
consteval auto resize_noexcept() -> bool
  {
  namespace detail = small_vectors::detail;
  return noexcept(detail::resize(std::declval<small_vector_t<T> &>(), uint32_t{}))
         and noexcept(detail::default_append(std::declval<small_vector_t<T> &>(), uint32_t{}))
         and noexcept(std::declval<static_vector_t<T> &>().resize(uint8_t{}));
  }

template<typename T>
consteval auto any_resize_noexcept() -> bool
  {
  namespace detail = small_vectors::detail;
  return noexcept(detail::resize(std::declval<small_vector_t<T> &>(), uint32_t{}))
         or noexcept(detail::default_append(std::declval<small_vector_t<T> &>(), uint32_t{}))
         or noexcept(std::declval<static_vector_t<T> &>().resize(uint8_t{}));
  }

template<typename T>
consteval auto default_append_context_noexcept() -> bool
  {
  return noexcept(small_vectors::detail::default_append(
    std::declval<small_vector_t<T> &>(), std::declval<context_t<T> const &>(), uint32_t{}
  ));
  }

template<typename T, typename... Args>
consteval auto emplace_back_noexcept() -> bool
  {
  namespace detail = small_vectors::detail;
  return noexcept(detail::push_back(std::declval<small_vector_t<T> &>(), std::declval<Args>()...))
         and noexcept(detail::emplace_back(std::declval<small_vector_t<T> &>(), std::declval<Args>()...));
  }

template<typename T, typename... Args>
consteval auto any_emplace_back_noexcept() -> bool
  {
  namespace detail = small_vectors::detail;
  return noexcept(detail::push_back(std::declval<small_vector_t<T> &>(), std::declval<Args>()...))
         or noexcept(detail::emplace_back(std::declval<small_vector_t<T> &>(), std::declval<Args>()...));
  }

template<typename T, typename... Args>
consteval auto static_vector_emplace_noexcept() -> bool
  {
  using small_vectors::vector_tune_e;
  using iterator = typename static_vector_t<T>::iterator;
  return noexcept(small_vectors::emplace_back<vector_tune_e::unchecked>(
           std::declval<static_vector_t<T> &>(), std::declval<Args>()...
         ))
         and noexcept(small_vectors::emplace_back<vector_tune_e::checked>(
           std::declval<static_vector_t<T> &>(), std::declval<Args>()...
         ))
         and noexcept(std::declval<static_vector_t<T> &>().emplace_back(std::declval<Args>()...))
         and noexcept(small_vectors::emplace<vector_tune_e::unchecked>(
           std::declval<static_vector_t<T> &>(), std::declval<iterator>(), std::declval<Args>()...
         ))
         and noexcept(small_vectors::emplace<vector_tune_e::checked>(
           std::declval<static_vector_t<T> &>(), std::declval<iterator>(), std::declval<Args>()...
         ));
  }

template<typename T, typename Source>
consteval auto static_vector_insert_noexcept() -> bool
  {
  using iterator = typename static_vector_t<T>::iterator;
  return noexcept(std::declval<static_vector_t<T> &>().insert(
    std::declval<iterator>(), std::declval<Source *>(), std::declval<Source *>()
  ));
  }

template<typename Compare>
consteval auto lower_bound_noexcept() -> bool
  {
  return noexcept(small_vectors::algo::lower_bound::bound_leaning(
    std::declval<int *>(), std::declval<int *>(), int{}, std::declval<Compare>()
  ));
  }

template<typename Iterator>
consteval auto adapter_compare_noexcept() -> bool
  {
  using adapter = small_vectors::detail::adapter_iterator<Iterator>;
  return noexcept(std::declval<adapter const &>() == std::declval<adapter const &>())
         or noexcept(std::declval<adapter const &>() <=> std::declval<adapter const &>());
  }

static_assert(small_vector_noexcept_move<throwing_copy_t>());
static_assert(small_vector_noexcept_move<relocatable_throwing_move_t>());
// the throwing move is replaced by the copy, which does not throw
static_assert(small_vector_noexcept_move<throwing_move_t>());
static_assert(not std::is_nothrow_move_constructible_v<small_vector_t<throwing_move_and_copy_t>>);
static_assert(not std::is_nothrow_move_constructible_v<static_vector_t<throwing_move_and_copy_t>>);

static_assert(small_vector_noexcept_move_assign<throwing_move_t>());
static_assert(small_vector_noexcept_move_assign<throwing_copy_t>());
static_assert(not any_vector_noexcept_move_assign<throwing_move_and_copy_t>());

static_assert(vectors_noexcept_swap<throwing_copy_t>());
static_assert(not any_vector_noexcept_swap<throwing_move_t>());
static_assert(not any_vector_noexcept_swap<throwing_swap_t>());

static_assert(relocation_noexcept<throwing_copy_t>());
static_assert(relocation_noexcept<relocatable_throwing_move_t>());
static_assert(not any_relocation_noexcept<throwing_move_t>());

static_assert(resize_noexcept<throwing_copy_t>());
static_assert(resize_noexcept<relocatable_throwing_move_t>());
static_assert(not any_resize_noexcept<throwing_move_t>());
static_assert(not any_resize_noexcept<throwing_default_t>());

static_assert(default_append_context_noexcept<throwing_copy_t>());
static_assert(default_append_context_noexcept<relocatable_throwing_move_t>());
static_assert(not default_append_context_noexcept<throwing_move_t>());
static_assert(not default_append_context_noexcept<throwing_default_t>());

static_assert(emplace_back_noexcept<int, int>());
static_assert(emplace_back_noexcept<relocatable_throwing_move_t, relocatable_throwing_move_t const &>());
static_assert(not any_emplace_back_noexcept<throwing_from_int_t, int>());
static_assert(not any_emplace_back_noexcept<throwing_move_t, throwing_move_t const &>());

static_assert(static_vector_emplace_noexcept<int, int>());
static_assert(not noexcept(small_vectors::emplace_back<small_vectors::vector_tune_e::unchecked>(
  std::declval<static_vector_t<throwing_from_int_t> &>(), int{}
)));
static_assert(not noexcept(small_vectors::emplace<small_vectors::vector_tune_e::checked>(
  std::declval<static_vector_t<throwing_move_assign_t> &>(),
  std::declval<static_vector_t<throwing_move_assign_t>::iterator>(),
  throwing_move_assign_t{}
)));
static_assert(not noexcept(small_vectors::emplace<small_vectors::vector_tune_e::unchecked>(
  std::declval<static_vector_t<throwing_move_assign_t> &>(),
  std::declval<static_vector_t<throwing_move_assign_t>::iterator>(),
  throwing_move_assign_t{}
)));

// a static_vector does not relocate, so a throwing move does not take the noexcept of emplace_back away
static_assert(noexcept(small_vectors::emplace_back<small_vectors::vector_tune_e::checked>(
  std::declval<static_vector_t<throwing_move_t> &>(), std::declval<throwing_move_t const &>()
)));
static_assert(
  noexcept(std::declval<static_vector_t<throwing_move_t> &>().emplace_back(std::declval<throwing_move_t const &>()))
);
static_assert(not noexcept(small_vectors::emplace_back<small_vectors::vector_tune_e::checked>(
  std::declval<static_vector_t<throwing_from_int_t> &>(), int{}
)));
// without the buffer swap exchanges only the pointers, so the throwing move of the element does not matter
static_assert(noexcept(std::declval<small_vectors::small_vector<throwing_move_t, uint32_t, 0> &>()
                         .swap(std::declval<small_vectors::small_vector<throwing_move_t, uint32_t, 0> &>())));
static_assert(not noexcept(std::declval<small_vector_t<throwing_move_t> &>()
                             .swap(std::declval<small_vector_t<throwing_move_t> &>())));

static_assert(static_vector_insert_noexcept<int, int>());
static_assert(not static_vector_insert_noexcept<throwing_from_int_t, int>());
static_assert(not static_vector_insert_noexcept<throwing_copy_assign_t, throwing_copy_assign_t>());

static_assert(lower_bound_noexcept<std::less<>>());
static_assert(not lower_bound_noexcept<throwing_less_t>());

static_assert(adapter_compare_noexcept<int *>());
static_assert(not adapter_compare_noexcept<throwing_compare_iterator_t>());

// std::function::operator() is not noexcept, so a strong_function call never is
struct strong_tag
  {
  };

static_assert(not noexcept(std::declval<small_vectors::utils::strong_function<strong_tag, int(int)> const &>()(1)));
  }  // namespace

// the move construction of a vector with the elements in the buffer copies them, because the move of the element
// throws; the copy does not throw, so the noexcept move construction keeps the values and does not end the program
static boost::ut::suite vector_move_throwing_move = []
{
  using namespace boost::ut;
  using element_type = exceptdecl_test_types::counted_throwing_move_t;

  auto check{[]<typename vector_type>(std::type_identity<vector_type>)
             {
               static_assert(std::is_nothrow_move_constructible_v<vector_type>);
               int const alive_outside{element_type::alive};
                 {
                 vector_type source;
                 // small_vector::resize reports an error by an exception, static_vector::resize by the result
                 if constexpr(std::is_void_v<decltype(source.resize(3u))>)
                   source.resize(3u);
                 else
                   expect(source.resize(3u) == small_vectors::vector_outcome_e::no_error) << "resize";
                 int next_value{};
                 for(element_type & element: source)
                   element.value = ++next_value;

                 vector_type const target{std::move(source)};
                 expect(target.size() == 3u) << "size " << target.size();
                 int expected_value{};
                 for(element_type const & element: target)
                   expect(element.value == ++expected_value)
                     << "value " << element.value << " expected " << expected_value;
                 // the source is empty after the move, only the elements of the target live
                 expect(element_type::alive == alive_outside + 3) << "alive " << element_type::alive;
                 }
               expect(element_type::alive == alive_outside) << "alive after the scope " << element_type::alive;
             }};

  "small_vector_move_throwing_move_buffered"_test
    = [&check] { check(std::type_identity<small_vector_t<element_type>>{}); };

  "static_vector_move_throwing_move"_test = [&check] { check(std::type_identity<static_vector_t<element_type>>{}); };
};

auto main() -> int { return boost::ut::cfg<>.run(); }

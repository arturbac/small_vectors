// The containers relocate cxx23::expected by copying the memory: cxx23_expected declares
// adl_decl_trivially_relocatable for expected, and concepts::is_trivially_relocatable finds it by argument dependent
// lookup. The test does not depend on the old clang builtin: the elements below have own move constructors.
#include <small_vectors/small_vector.h>
#include <small_vectors/static_vector.h>
#include <cxx23/expected.h>
#include <unit_test_core.h>
#include <utility>

namespace expected_relocation
  {
using small_vectors::concepts::is_trivially_relocatable;

// counts the calls of its move constructor; marked as relocatable by copying the memory
struct marked_t
  {
  int value;
  int * moves;

  marked_t(int initial, int * counter) noexcept : value{initial}, moves{counter} {}

  marked_t(marked_t && other) noexcept : value{other.value}, moves{other.moves} { ++*moves; }

  marked_t(marked_t const &) = delete;
  auto operator=(marked_t &&) -> marked_t & = delete;
  auto operator=(marked_t const &) -> marked_t & = delete;

  ~marked_t() {}
  };

consteval auto adl_decl_trivially_relocatable(marked_t const *) -> bool { return true; }

// the same members without the marker
struct unmarked_t
  {
  int value;
  int * moves;

  unmarked_t(int initial, int * counter) noexcept : value{initial}, moves{counter} {}

  unmarked_t(unmarked_t && other) noexcept : value{other.value}, moves{other.moves} { ++*moves; }

  unmarked_t(unmarked_t const &) = delete;
  auto operator=(unmarked_t &&) -> unmarked_t & = delete;
  auto operator=(unmarked_t const &) -> unmarked_t & = delete;

  ~unmarked_t() {}
  };

static_assert(is_trivially_relocatable<marked_t>);
static_assert(not is_trivially_relocatable<unmarked_t>);

static_assert(is_trivially_relocatable<cxx23::expected<int, int>>);
static_assert(is_trivially_relocatable<cxx23::expected<marked_t, int>>);
static_assert(is_trivially_relocatable<cxx23::expected<int, marked_t>>);
static_assert(is_trivially_relocatable<cxx23::expected<void, marked_t>>);
static_assert(is_trivially_relocatable<cxx23::expected<marked_t const, int>>);
static_assert(not is_trivially_relocatable<cxx23::expected<unmarked_t, int>>);
static_assert(not is_trivially_relocatable<cxx23::expected<int, unmarked_t>>);
static_assert(not is_trivially_relocatable<cxx23::expected<void, unmarked_t>>);

// the marker of the containers follows the element
static_assert(is_trivially_relocatable<small_vectors::static_vector<cxx23::expected<marked_t, int>, 4>>);
static_assert(not is_trivially_relocatable<small_vectors::static_vector<cxx23::expected<unmarked_t, int>, 4>>);

// fills a vector with a buffer of 2 elements beyond the buffer and returns the moves made by the growth
template<typename value_type>
auto moves_of_growth() -> int
  {
  int moves{};
  small_vectors::small_vector<cxx23::expected<value_type, int>, uint32_t, 2u> vec;
  for(int i{}; i != 8; ++i)
    vec.emplace_back(std::in_place, i, &moves);
  bool values_kept{true};
  for(int i{}; i != 8; ++i)
    values_kept
      = values_kept and vec[static_cast<uint32_t>(i)].has_value() and vec[static_cast<uint32_t>(i)]->value == i;
  boost::ut::expect(values_kept) << "the values have to survive the growth";
  return moves;
  }
  }  // namespace expected_relocation

using boost::ut::operator""_test;
using boost::ut::eq;
using boost::ut::expect;
using boost::ut::gt;

int main()
  {
  "expected_relocated_by_memory"_test = []
  {
    // the growth copies the memory, the move constructor of the value is never called
    expect(eq(expected_relocation::moves_of_growth<expected_relocation::marked_t>(), 0));
  };
  "expected_without_marker_moved"_test = []
  {
    // without the marker the growth moves every element
    expect(gt(expected_relocation::moves_of_growth<expected_relocation::unmarked_t>(), 0));
  };
  }

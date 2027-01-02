// Tests of cases that had no test before the review of the test coverage (SMV001 coverage-review, part C): swap of
// two dynamic vectors, of vectors without a buffer and with itself, swap of two buffers with a throwing element,
// construction by move with a throwing copy, resize with a throwing default constructor, elements with a large
// alignment, a failed allocation, relocation of a type marked as trivially relocatable, erase, the constructors with
// a count, from iterators and from an initializer list, and the assignments of static_vector; elements that can only be
// moved (swap, growth, construction and assignment by move, a throwing move); the constructors from input iterators
// that are not random access (std::list, std::forward_list, a stream, std::move_iterator).
// The expected values come from std::vector and std::string.
#include <small_vectors/small_vector.h>
#include <small_vectors/static_vector.h>
#include <small_vectors/basic_string.h>

#include <unit_test_core.h>

#include <concepts>
#include <cstdint>
#include <forward_list>
#include <iterator>
#include <list>
#include <memory>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace
  {
inline constexpr int unlimited{1'000'000};

// counts living objects; the copy, the move and the assignments throw when operations_left reaches 0, the default
// constructor throws when defaults_left reaches 0
struct tracked
  {
  static inline int alive{};
  static inline int operations_left{unlimited};
  static inline int defaults_left{unlimited};
  int value{};

  tracked()
    {
    if(defaults_left == 0)
      throw std::runtime_error{"tracked default"};
    --defaults_left;
    ++alive;
    }

  explicit tracked(int v) noexcept : value{v} { ++alive; }

  tracked(tracked const & rh) : value{rh.value}
    {
    count_operation();
    ++alive;
    }

  tracked(tracked && rh) : value{rh.value}
    {
    count_operation();
    ++alive;
    }

  auto operator=(tracked const & rh) -> tracked &
    {
    count_operation();
    value = rh.value;
    return *this;
    }

  auto operator=(tracked && rh) -> tracked &
    {
    count_operation();
    value = rh.value;
    return *this;
    }

  ~tracked() { --alive; }

  static auto reset() noexcept -> void
    {
    operations_left = unlimited;
    defaults_left = unlimited;
    }

private:
  static auto count_operation() -> void
    {
    if(operations_left == 0)
      throw std::runtime_error{"tracked operation"};
    --operations_left;
    }
  };

static_assert(not std::is_nothrow_move_constructible_v<tracked>);
static_assert(not std::is_nothrow_copy_constructible_v<tracked>);
static_assert(not small_vectors::concepts::is_trivially_relocatable<tracked>);

// marked as trivially relocatable by the user; counts moves, copies and living objects, so a relocation by memory
// shows as no move and no copy
struct marked_counting
  {
  static inline int alive{};
  static inline int moves{};
  static inline int copies{};
  int value{};

  explicit marked_counting(int v) noexcept : value{v} { ++alive; }

  marked_counting(marked_counting const & rh) noexcept : value{rh.value}
    {
    ++copies;
    ++alive;
    }

  marked_counting(marked_counting && rh) noexcept : value{rh.value}
    {
    ++moves;
    ++alive;
    }

  auto operator=(marked_counting const & rh) noexcept -> marked_counting & = default;
  auto operator=(marked_counting && rh) noexcept -> marked_counting & = default;

  ~marked_counting() { --alive; }
  };

consteval auto adl_decl_trivially_relocatable(marked_counting const *) -> bool { return true; }

static_assert(small_vectors::concepts::is_trivially_relocatable<marked_counting>);

struct alignas(32) aligned32
  {
  int value{};
  };

struct alignas(64) aligned64
  {
  int value{};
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
auto make_tracked(int first, int count) -> vector_type
  {
  vector_type vec;
  for(int index{}; index != count; ++index)
    vec.emplace_back(first + index);
  return vec;
  }

auto make_values(int first, int count) -> std::vector<int>
  {
  std::vector<int> result;
  for(int index{}; index != count; ++index)
    result.emplace_back(first + index);
  return result;
  }

auto is_aligned(void const * address, std::size_t alignment) noexcept -> bool
  { return reinterpret_cast<std::uintptr_t>(address) % alignment == 0u; }

// a text longer than the buffer of small_vectors::string, so each element owns heap memory
auto long_text(char letter) -> std::string { return std::string(40u, letter); }

inline constexpr int moved_from_value{-1};

// move only with a throwing move; counts living objects, the move throws when moves_left reaches 0
struct move_only_throwing
  {
  static inline int alive{};
  static inline int moves_left{unlimited};
  int value{};

  explicit move_only_throwing(int v) noexcept : value{v} { ++alive; }

  move_only_throwing(move_only_throwing const &) = delete;

  move_only_throwing(move_only_throwing && rh) : value{rh.value}
    {
    count_move();
    rh.value = moved_from_value;
    ++alive;
    }

  auto operator=(move_only_throwing const &) -> move_only_throwing & = delete;

  auto operator=(move_only_throwing && rh) -> move_only_throwing &
    {
    count_move();
    value = std::exchange(rh.value, moved_from_value);
    return *this;
    }

  ~move_only_throwing() { --alive; }

  static auto reset() noexcept -> void { moves_left = unlimited; }

private:
  static auto count_move() -> void
    {
    if(moves_left == 0)
      throw std::runtime_error{"move_only_throwing move"};
    --moves_left;
    }
  };

static_assert(std::movable<move_only_throwing>);
static_assert(not std::is_copy_constructible_v<move_only_throwing>);
static_assert(not std::is_nothrow_move_constructible_v<move_only_throwing>);
static_assert(not small_vectors::concepts::is_trivially_relocatable<move_only_throwing>);

static_assert(std::is_swappable_v<small_vectors::small_vector<std::unique_ptr<int>, uint32_t, 4u>>);
static_assert(std::is_swappable_v<small_vectors::static_vector<std::unique_ptr<int>, 4u>>);
static_assert(std::is_swappable_v<small_vectors::small_vector<move_only_throwing, uint32_t, 4u>>);
static_assert(std::is_swappable_v<small_vectors::static_vector<move_only_throwing, 4u>>);

struct not_movable
  { not_movable(not_movable &&) = delete; };

static_assert(not small_vectors::concepts::vector_constraints<not_movable>);

auto value_of(std::unique_ptr<int> const & element) -> int { return element != nullptr ? *element : moved_from_value; }

auto value_of(move_only_throwing const & element) noexcept -> int { return element.value; }

template<typename vector_type>
auto move_only_values(vector_type const & vec) -> std::vector<int>
  {
  std::vector<int> result;
  for(auto const & element: vec)
    result.emplace_back(value_of(element));
  return result;
  }

template<typename vector_type>
auto make_move_only(int first, int count) -> vector_type
  {
  using element_type = typename vector_type::value_type;
  vector_type vec;
  for(int index{}; index != count; ++index)
    if constexpr(std::same_as<element_type, std::unique_ptr<int>>)
      vec.emplace_back(std::make_unique<int>(first + index));
    else
      vec.emplace_back(first + index);
  return vec;
  }

struct swap_sizes
  {
  int left;
  int right;
  };

// swap of two small_vectors of a move only element in each pair of storages: buffer and buffer, buffer and heap,
// heap and buffer, heap and heap; the expected values are those of std::vector::swap
template<typename element_type>
auto check_move_only_small_vector_swap() -> void
  {
  using namespace boost::ut;
  using vector_type = small_vectors::small_vector<element_type, uint32_t, 4u>;
  for(auto const [left_count, right_count]: {swap_sizes{2, 3}, swap_sizes{2, 7}, swap_sizes{6, 3}, swap_sizes{6, 9}})
    {
    vector_type left{make_move_only<vector_type>(0, left_count)};
    vector_type right{make_move_only<vector_type>(100, right_count)};
    left.swap(right);
    expect(move_only_values(left) == make_values(100, right_count))
      << "sizes " << left_count << ' ' << right_count << ", size of left " << left.size();
    expect(move_only_values(right) == make_values(0, left_count))
      << "sizes " << left_count << ' ' << right_count << ", size of right " << right.size();
    }
  }

template<typename element_type>
auto check_move_only_static_vector_swap() -> void
  {
  using namespace boost::ut;
  using vector_type = small_vectors::static_vector<element_type, 8u>;
  vector_type left{make_move_only<vector_type>(0, 2)};
  vector_type right{make_move_only<vector_type>(100, 5)};
  left.swap(right);
  expect(move_only_values(left) == make_values(100, 5)) << "size of left " << left.size();
  expect(move_only_values(right) == make_values(0, 2)) << "size of right " << right.size();
  }

// growth from the buffer to the heap and from the heap to a larger heap
template<typename element_type>
auto check_move_only_growth() -> void
  {
  using namespace boost::ut;
  using vector_type = small_vectors::small_vector<element_type, uint32_t, 4u>;
  vector_type const vec{make_move_only<vector_type>(0, 20)};
  expect(move_only_values(vec) == make_values(0, 20)) << "size " << vec.size();
  }
  }  // namespace

static boost::ut::suite vector_swap_cases = []
{
  using namespace boost::ut;

  "swap_both_dynamic_exchanges_storage"_test = []
  {
    using vector_type = small_vectors::small_vector<tracked, uint32_t, 4u>;
    tracked::reset();
      {
      vector_type left{make_tracked<vector_type>(0, 6)};
      vector_type right{make_tracked<vector_type>(100, 8)};
      tracked const * const left_data{left.data()};
      tracked const * const right_data{right.data()};
      // a swap of two heap storages must not touch any element
      tracked::operations_left = 0;
      left.swap(right);
      tracked::reset();
      expect(left.data() == right_data and right.data() == left_data) << "the heap storages are not exchanged";
      expect(values_of(left) == make_values(100, 8)) << "size of left " << left.size();
      expect(values_of(right) == make_values(0, 6)) << "size of right " << right.size();
      expect(tracked::alive == 14) << "alive " << tracked::alive;
      }
    expect(tracked::alive == 0) << "alive after destruction " << tracked::alive;
  };

  "swap_without_buffer"_test = []
  {
    using vector_type = small_vectors::small_vector<tracked, uint32_t, 0u>;
    tracked::reset();
      {
      vector_type left{make_tracked<vector_type>(0, 3)};
      vector_type right;
      tracked::operations_left = 0;
      left.swap(right);
      tracked::reset();
      expect(left.empty()) << "size of left " << left.size();
      expect(values_of(right) == make_values(0, 3)) << "size of right " << right.size();
      left.swap(right);
      expect(values_of(left) == make_values(0, 3)) << "swap back, size of left " << left.size();
      expect(right.empty()) << "swap back, size of right " << right.size();
      expect(tracked::alive == 3) << "alive " << tracked::alive;
      }
    expect(tracked::alive == 0) << "alive after destruction " << tracked::alive;
  };

  "self_swap_keeps_elements"_test = []
  {
    tracked::reset();
      {
      using buffered_type = small_vectors::small_vector<tracked, uint32_t, 4u>;
      buffered_type buffered{make_tracked<buffered_type>(0, 3)};
      buffered.swap(buffered);
      expect(values_of(buffered) == make_values(0, 3)) << "buffered, size " << buffered.size();

      buffered_type dynamic{make_tracked<buffered_type>(10, 6)};
      dynamic.swap(dynamic);
      expect(values_of(dynamic) == make_values(10, 6)) << "dynamic, size " << dynamic.size();

      using no_buffer_type = small_vectors::small_vector<tracked, uint32_t, 0u>;
      no_buffer_type no_buffer{make_tracked<no_buffer_type>(20, 2)};
      no_buffer.swap(no_buffer);
      expect(values_of(no_buffer) == make_values(20, 2)) << "without buffer, size " << no_buffer.size();

      using static_type = small_vectors::static_vector<tracked, 4u>;
      static_type fixed{make_tracked<static_type>(30, 4)};
      fixed.swap(fixed);
      expect(values_of(fixed) == make_values(30, 4)) << "static_vector, size " << fixed.size();

      expect(tracked::alive == 15) << "alive " << tracked::alive;
      }
    expect(tracked::alive == 0) << "alive after destruction " << tracked::alive;
  };

  "swap_relocatable_buffered_with_dynamic"_test = []
  {
    using element_type = small_vectors::string;
    static_assert(small_vectors::concepts::is_trivially_relocatable<element_type>);
    using vector_type = small_vectors::small_vector<element_type, uint32_t, 4u>;
    std::vector<std::string> const small_values{long_text('a'), long_text('b')};
    std::vector<std::string> const large_values{
      long_text('k'), long_text('l'), long_text('m'), long_text('n'), long_text('o'), long_text('p')
    };
    auto fill = [](std::vector<std::string> const & values) -> vector_type
    {
      vector_type vec;
      for(std::string const & value: values)
        vec.emplace_back(std::string_view{value});
      return vec;
    };
    auto texts = [](vector_type const & vec) -> std::vector<std::string>
    {
      std::vector<std::string> result;
      for(element_type const & element: vec)
        result.emplace_back(element.view());
      return result;
    };
    vector_type buffered{fill(small_values)};
    vector_type dynamic{fill(large_values)};
    expect(fatal(buffered.active_storage() == small_vectors::detail::small_vector_storage_type::buffered))
      << "the left vector is not buffered";

    buffered.swap(dynamic);
    expect(texts(buffered) == large_values) << "buffered.swap(dynamic), size of left " << buffered.size();
    expect(texts(dynamic) == small_values) << "buffered.swap(dynamic), size of right " << dynamic.size();

    buffered.swap(dynamic);
    expect(texts(buffered) == small_values) << "swap back, size of left " << buffered.size();
    expect(texts(dynamic) == large_values) << "swap back, size of right " << dynamic.size();
    // a double free or a lost heap text is reported by AddressSanitizer
  };

  // basic guarantee: after a throw at any element operation every living object belongs to one of the vectors
  "swap_two_buffers_throw_at_each_operation"_test = []
  {
    using vector_type = small_vectors::small_vector<tracked, uint32_t, 8u>;
    bool completed{};
    for(int throw_at{}; throw_at != 40 and not completed; ++throw_at)
      {
      tracked::reset();
        {
        vector_type left{make_tracked<vector_type>(0, 3)};
        vector_type right{make_tracked<vector_type>(100, 6)};
        tracked::operations_left = throw_at;
        try
          {
          left.swap(right);
          completed = true;
          }
        catch(std::runtime_error const &)
          {
          }
        tracked::reset();
        expect(tracked::alive == int(left.size() + right.size()))
          << "throw at " << throw_at << ", alive " << tracked::alive << ", sizes " << left.size() << ' '
          << right.size();
        if(completed)
          {
          expect(values_of(left) == make_values(100, 6)) << "completed swap, size of left " << left.size();
          expect(values_of(right) == make_values(0, 3)) << "completed swap, size of right " << right.size();
          }
        }
      expect(tracked::alive == 0) << "throw at " << throw_at << ", alive after destruction " << tracked::alive;
      }
    expect(completed) << "the swap did not complete with 40 allowed operations";
  };

  "static_vector_swap_throw_at_each_operation"_test = []
  {
    using vector_type = small_vectors::static_vector<tracked, 8u>;
    bool completed{};
    for(int throw_at{}; throw_at != 40 and not completed; ++throw_at)
      {
      tracked::reset();
        {
        vector_type left{make_tracked<vector_type>(0, 2)};
        vector_type right{make_tracked<vector_type>(100, 5)};
        tracked::operations_left = throw_at;
        try
          {
          left.swap(right);
          completed = true;
          }
        catch(std::runtime_error const &)
          {
          }
        tracked::reset();
        expect(tracked::alive == int(left.size() + right.size()))
          << "throw at " << throw_at << ", alive " << tracked::alive << ", sizes " << left.size() << ' '
          << right.size();
        if(completed)
          {
          expect(values_of(left) == make_values(100, 5)) << "completed swap, size of left " << left.size();
          expect(values_of(right) == make_values(0, 2)) << "completed swap, size of right " << right.size();
          }
        }
      expect(tracked::alive == 0) << "throw at " << throw_at << ", alive after destruction " << tracked::alive;
      }
    expect(completed) << "the swap did not complete with 40 allowed operations";
  };
};

static boost::ut::suite vector_exception_cases = []
{
  using namespace boost::ut;

  // the element has a throwing move, so the buffer is copied; a throw leaves the source whole
  "move_construction_buffered_throwing_copy"_test = []
  {
    using vector_type = small_vectors::small_vector<tracked, uint32_t, 4u>;
    for(int throw_at{}; throw_at != 3; ++throw_at)
      {
      tracked::reset();
        {
        vector_type source{make_tracked<vector_type>(0, 3)};
        tracked::operations_left = throw_at;
        expect(throws<std::runtime_error>([&source] { vector_type const target{std::move(source)}; }))
          << "throw at " << throw_at << ": no exception";
        tracked::reset();
        expect(values_of(source) == make_values(0, 3)) << "throw at " << throw_at << ", size " << source.size();
        expect(tracked::alive == 3) << "throw at " << throw_at << ", alive " << tracked::alive;
        }
      expect(tracked::alive == 0) << "throw at " << throw_at << ", alive after destruction " << tracked::alive;
      }
  };

  // basic guarantee of the library (error policy of SMV001): every living element belongs to the vector and the
  // elements before the resize keep their values
  "resize_throwing_default_constructor"_test = []
  {
    using vector_type = small_vectors::small_vector<tracked, uint32_t, 4u>;
    for(uint32_t const new_size: {3u, 10u})
      for(int throw_at{}; throw_at != 8; ++throw_at)
        {
        tracked::reset();
          {
          vector_type vec{make_tracked<vector_type>(0, 2)};
          tracked::defaults_left = throw_at;
          bool thrown{};
          try
            {
            vec.resize(new_size);
            }
          catch(std::runtime_error const &)
            {
            thrown = true;
            }
          tracked::reset();
          expect(tracked::alive == int(vec.size()))
            << "new size " << new_size << ", throw at " << throw_at << ", alive " << tracked::alive << ", size "
            << vec.size();
          expect(fatal(vec.size() >= 2u)) << "new size " << new_size << ", throw at " << throw_at
                                          << ", old elements lost, size " << vec.size();
          expect(vec[0u].value == 0 and vec[1u].value == 1)
            << "new size " << new_size << ", throw at " << throw_at << ", old values " << vec[0u].value << ' '
            << vec[1u].value;
          if(not thrown)
            expect(vec.size() == new_size) << "new size " << new_size << ", size " << vec.size();
          }
        expect(tracked::alive == 0) << "new size " << new_size << ", throw at " << throw_at
                                    << ", alive after destruction " << tracked::alive;
        }
  };
};

static boost::ut::suite vector_alignment_cases = []
{
  using namespace boost::ut;

  "small_vector_keeps_alignment"_test = []
  {
    small_vectors::small_vector<aligned64, uint32_t, 4u> vec64;
    vec64.emplace_back();
    expect(is_aligned(vec64.data(), alignof(aligned64))) << "aligned64 in the buffer";
    for(int index{}; index != 9; ++index)
      vec64.emplace_back();
    expect(is_aligned(vec64.data(), alignof(aligned64))) << "aligned64 on the heap, capacity " << vec64.capacity();

    small_vectors::small_vector<aligned32, uint32_t, 4u> vec32;
    vec32.emplace_back();
    expect(is_aligned(vec32.data(), alignof(aligned32))) << "aligned32 in the buffer";
    for(int index{}; index != 9; ++index)
      vec32.emplace_back();
    expect(is_aligned(vec32.data(), alignof(aligned32))) << "aligned32 on the heap, capacity " << vec32.capacity();

    small_vectors::small_vector<aligned64, uint32_t, 0u> no_buffer;
    no_buffer.emplace_back();
    expect(is_aligned(no_buffer.data(), alignof(aligned64))) << "aligned64 without a buffer";
  };

  "static_vector_keeps_alignment"_test = []
  {
    small_vectors::static_vector<aligned64, 4u> vec;
    vec.emplace_back();
    expect(is_aligned(vec.data(), alignof(aligned64))) << "aligned64 in static_vector";
  };
};

static boost::ut::suite vector_allocation_failure = []
{
  using namespace boost::ut;

  // 2^60 elements of 4 bytes, no machine gives that much memory; the test runs with allocator_may_return_null=1
  "reserve_failure_keeps_elements"_test = []
  {
    // the default buffer, 5 elements
    using vector_type = small_vectors::small_vector<int, uint64_t>;
    for(int const count: {2, 8})
      {
      vector_type vec;
      for(int index{}; index != count; ++index)
        vec.push_back(index);
      uint64_t const old_capacity{vec.capacity()};
      expect(throws<std::bad_alloc>([&vec] { vec.reserve(uint64_t{1u} << 60u); }))
        << "count " << count << ": no std::bad_alloc";
      expect(vec.capacity() == old_capacity) << "count " << count << ", capacity " << vec.capacity();
      expect(std::vector<int>(vec.begin(), vec.end()) == make_values(0, count))
        << "count " << count << ", size " << vec.size();
      }
  };
};

static boost::ut::suite vector_marked_relocation = []
{
  using namespace boost::ut;

  "growth_and_swap_relocate_by_memory"_test = []
  {
    using vector_type = small_vectors::small_vector<marked_counting, uint32_t, 4u>;
    marked_counting::moves = 0;
    marked_counting::copies = 0;
      {
      vector_type vec;
      for(int index{}; index != 10; ++index)
        vec.emplace_back(index);
      expect(values_of(vec) == make_values(0, 10)) << "size after growth " << vec.size();
      expect(marked_counting::alive == 10) << "alive after growth " << marked_counting::alive;

      vector_type buffered;
      buffered.emplace_back(50);
      buffered.swap(vec);
      expect(values_of(buffered) == make_values(0, 10)) << "swap, size of left " << buffered.size();
      expect(values_of(vec) == make_values(50, 1)) << "swap, size of right " << vec.size();

      buffered.erase(buffered.begin() + 3, buffered.end());
      auto const outcome{buffered.shrink_to_fit()};
      expect(outcome == small_vectors::vector_outcome_e::no_error) << "shrink_to_fit outcome " << int(outcome);
      expect(values_of(buffered) == make_values(0, 3)) << "size after shrink_to_fit " << buffered.size();
      expect(marked_counting::alive == 4) << "alive " << marked_counting::alive;
      expect(marked_counting::moves == 0 and marked_counting::copies == 0)
        << "moves " << marked_counting::moves << ", copies " << marked_counting::copies;
      }
    expect(marked_counting::alive == 0) << "alive after destruction " << marked_counting::alive;
  };
};

static boost::ut::suite small_vector_erase_cases = []
{
  using namespace boost::ut;

  "erase_matches_std_vector"_test = []
  {
    using vector_type = small_vectors::small_vector<tracked, uint32_t, 4u>;
    struct erase_case
      {
      int count;
      int first;
      int last;
      };

    // single element: last == first + 1
    for(erase_case const item: {
          erase_case{3, 0, 1},
          erase_case{3, 1, 2},
          erase_case{3, 2, 3},
          erase_case{8, 0, 1},
          erase_case{8, 4, 5},
          erase_case{8, 7, 8},
          erase_case{8, 2, 5},
          erase_case{8, 3, 3},
          erase_case{8, 0, 8},
          erase_case{3, 0, 3},
        })
      {
      tracked::reset();
        {
        vector_type vec{make_tracked<vector_type>(0, item.count)};
        std::vector<int> oracle{make_values(0, item.count)};
        oracle.erase(oracle.begin() + item.first, oracle.begin() + item.last);
        auto const result{
          item.last == item.first + 1 ? vec.erase(vec.begin() + item.first)
                                      : vec.erase(vec.begin() + item.first, vec.begin() + item.last)
        };
        expect(values_of(vec) == oracle) << "count " << item.count << ", erase [" << item.first << ", "
                                           << item.last << "), size " << vec.size();
        expect(result == vec.begin() + item.first)
          << "count " << item.count << ", erase [" << item.first << ", " << item.last << "), returned index "
          << (result - vec.begin());
        expect(tracked::alive == int(vec.size())) << "count " << item.count << ", erase [" << item.first << ", "
                                                  << item.last << "), alive " << tracked::alive;
        }
      expect(tracked::alive == 0) << "alive after destruction " << tracked::alive;
      }
  };
};

static boost::ut::suite small_vector_constructor_cases = []
{
  using namespace boost::ut;

  "count_constructor_value_initializes"_test = []
  {
    using vector_type = small_vectors::small_vector<int, uint32_t, 4u>;
    for(uint32_t const count: {0u, 3u, 10u})
      {
      vector_type const vec(count);
      expect(std::vector<int>(vec.begin(), vec.end()) == std::vector<int>(count))
        << "count " << count << ", size " << vec.size();
      }
    tracked::reset();
      {
      small_vectors::small_vector<tracked, uint32_t, 4u> const vec(uint32_t{7u});
      expect(vec.size() == 7u and tracked::alive == 7) << "size " << vec.size() << ", alive " << tracked::alive;
      }
    expect(tracked::alive == 0) << "alive after destruction " << tracked::alive;
  };

  "iterator_constructor"_test = []
  {
    using vector_type = small_vectors::small_vector<int, uint32_t, 4u>;
    for(int const count: {0, 3, 10})
      {
      std::vector<int> const source{make_values(5, count)};
      vector_type const vec(source.begin(), source.end());
      expect(std::vector<int>(vec.begin(), vec.end()) == source) << "count " << count << ", size " << vec.size();
      }
    std::vector<int> const source{make_values(1, 6)};
    small_vectors::static_vector<int, 8u> const fixed(source.begin(), source.end());
    expect(std::vector<int>(fixed.begin(), fixed.end()) == source) << "static_vector, size " << fixed.size();
  };

  "initializer_list_constructor"_test = []
  {
    using vector_type = small_vectors::small_vector<int, uint32_t, 4u>;
    vector_type const small{1, 2, 3};
    expect(std::vector<int>(small.begin(), small.end()) == std::vector<int>{1, 2, 3}) << "size " << small.size();
    vector_type const large{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    expect(std::vector<int>(large.begin(), large.end()) == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10})
      << "size " << large.size();
    vector_type const empty_list{std::initializer_list<int>{}};
    expect(empty_list.empty()) << "size " << empty_list.size();
  };
};

static boost::ut::suite static_vector_assignment_cases = []
{
  using namespace boost::ut;

  "copy_and_move_assignment"_test = []
  {
    using vector_type = small_vectors::static_vector<tracked, 8u>;
    for(int const target_count: {0, 2, 6})
      for(int const source_count: {0, 3, 5})
        {
        tracked::reset();
          {
          vector_type target{make_tracked<vector_type>(100, target_count)};
          vector_type const source{make_tracked<vector_type>(0, source_count)};
          target = source;
          expect(values_of(target) == make_values(0, source_count))
            << "copy " << source_count << " over " << target_count << ", size " << target.size();
          expect(values_of(source) == make_values(0, source_count))
            << "copy " << source_count << " over " << target_count << ", source size " << source.size();
          expect(tracked::alive == 2 * source_count)
            << "copy " << source_count << " over " << target_count << ", alive " << tracked::alive;

          vector_type moved_target{make_tracked<vector_type>(200, target_count)};
          vector_type moved_source{make_tracked<vector_type>(0, source_count)};
          moved_target = std::move(moved_source);
          expect(values_of(moved_target) == make_values(0, source_count))
            << "move " << source_count << " over " << target_count << ", size " << moved_target.size();
          expect(tracked::alive == int(target.size() + source.size() + moved_target.size() + moved_source.size()))
            << "move " << source_count << " over " << target_count << ", alive " << tracked::alive;
          }
        expect(tracked::alive == 0) << "alive after destruction " << tracked::alive;
        }
  };

  "trivial_copy_and_move_assignment"_test = []
  {
    using vector_type = small_vectors::static_vector<int, 8u>;
    std::vector<int> const values{1, 2, 3, 4, 5};
    vector_type target(values.begin(), values.begin() + 2);
    vector_type const source(values.begin(), values.end());
    target = source;
    expect(std::vector<int>(target.begin(), target.end()) == std::vector<int>{1, 2, 3, 4, 5})
      << "copy, size " << target.size();
    vector_type moved_target(values.begin() + 4, values.end());
    vector_type moved_source(values.begin(), values.begin() + 3);
    moved_target = std::move(moved_source);
    expect(std::vector<int>(moved_target.begin(), moved_target.end()) == std::vector<int>{1, 2, 3})
      << "move, size " << moved_target.size();
  };
};

// an element that can only be moved is relocated by a move, as std::vector does with std::move_if_noexcept; a move
// that throws leaves every element alive and owned by a vector (basic guarantee)
static boost::ut::suite vector_move_only_cases = []
{
  using namespace boost::ut;

  "move_only_small_vector_swap"_test = []
  {
    check_move_only_small_vector_swap<std::unique_ptr<int>>();
    move_only_throwing::reset();
    check_move_only_small_vector_swap<move_only_throwing>();
    expect(move_only_throwing::alive == 0) << "alive after destruction " << move_only_throwing::alive;
  };

  "move_only_static_vector_swap"_test = []
  {
    check_move_only_static_vector_swap<std::unique_ptr<int>>();
    move_only_throwing::reset();
    check_move_only_static_vector_swap<move_only_throwing>();
    expect(move_only_throwing::alive == 0) << "alive after destruction " << move_only_throwing::alive;
  };

  "move_only_growth"_test = []
  {
    check_move_only_growth<std::unique_ptr<int>>();
    move_only_throwing::reset();
    check_move_only_growth<move_only_throwing>();
    expect(move_only_throwing::alive == 0) << "alive after destruction " << move_only_throwing::alive;
  };

  // 4 elements fill the buffer, so the next one moves them to the heap; 6 elements fill the heap after the growth
  "move_only_growth_throw_at_each_move"_test = []
  {
    using vector_type = small_vectors::small_vector<move_only_throwing, uint32_t, 4u>;
    for(int const start_count: {4, 6})
      {
      bool completed{};
      for(int throw_at{}; throw_at != 40 and not completed; ++throw_at)
        {
        move_only_throwing::reset();
          {
          vector_type vec{make_move_only<vector_type>(0, start_count)};
          while(vec.size() != vec.capacity())
            vec.emplace_back(int(vec.size()));
          auto const size_before{vec.size()};
          move_only_throwing::moves_left = throw_at;
          try
            {
            vec.emplace_back(1000);
            completed = true;
            }
          catch(std::runtime_error const &)
            {
            }
          move_only_throwing::reset();
          expect(move_only_throwing::alive == int(vec.size()))
            << "start " << start_count << ", throw at " << throw_at << ", alive " << move_only_throwing::alive
            << ", size " << vec.size();
          if(completed)
            {
            std::vector<int> expected{make_values(0, int(size_before))};
            expected.emplace_back(1000);
            expect(move_only_values(vec) == expected) << "completed, size " << vec.size();
            }
          else
            expect(vec.size() == size_before) << "start " << start_count << ", throw at " << throw_at << ", size "
                                              << vec.size() << " expected " << size_before;
          }
        expect(move_only_throwing::alive == 0)
          << "throw at " << throw_at << ", alive after destruction " << move_only_throwing::alive;
        }
      expect(completed) << "start " << start_count << ": the growth did not complete with 40 allowed moves";
      }
  };

  "move_only_move_construction_and_assignment"_test = []
  {
    using small_type = small_vectors::small_vector<move_only_throwing, uint32_t, 4u>;
    using static_type = small_vectors::static_vector<move_only_throwing, 4u>;
    move_only_throwing::reset();
      {
      small_type small_source{make_move_only<small_type>(0, 3)};
      small_type const small_target{std::move(small_source)};
      expect(move_only_values(small_target) == make_values(0, 3)) << "small_vector, size " << small_target.size();
      small_type small_assigned{make_move_only<small_type>(100, 2)};
      small_assigned = make_move_only<small_type>(10, 3);
      expect(move_only_values(small_assigned) == make_values(10, 3))
        << "small_vector assignment, size " << small_assigned.size();

      static_type static_source{make_move_only<static_type>(0, 3)};
      static_type const static_target{std::move(static_source)};
      expect(move_only_values(static_target) == make_values(0, 3)) << "static_vector, size " << static_target.size();
      static_type static_assigned{make_move_only<static_type>(100, 2)};
      static_assigned = make_move_only<static_type>(10, 3);
      expect(move_only_values(static_assigned) == make_values(10, 3))
        << "static_vector assignment, size " << static_assigned.size();

      auto const sizes_sum{
        small_source.size() + small_target.size() + small_assigned.size() + static_source.size() + static_target.size()
        + static_assigned.size()
      };
      expect(move_only_throwing::alive == int(sizes_sum))
        << "alive " << move_only_throwing::alive << " expected " << sizes_sum;
      }
    expect(move_only_throwing::alive == 0) << "alive after destruction " << move_only_throwing::alive;
  };

  "move_only_move_construction_throw_at_each_move"_test = []
  {
    using small_type = small_vectors::small_vector<move_only_throwing, uint32_t, 4u>;
    using static_type = small_vectors::static_vector<move_only_throwing, 4u>;
    for(int throw_at{}; throw_at != 3; ++throw_at)
      {
      move_only_throwing::reset();
        {
        small_type small_source{make_move_only<small_type>(0, 3)};
        static_type static_source{make_move_only<static_type>(0, 3)};
        move_only_throwing::moves_left = throw_at;
        expect(throws<std::runtime_error>([&small_source] { small_type const target{std::move(small_source)}; }))
          << "small_vector, throw at " << throw_at << ": no exception";
        move_only_throwing::moves_left = throw_at;
        expect(throws<std::runtime_error>([&static_source] { static_type const target{std::move(static_source)}; }))
          << "static_vector, throw at " << throw_at << ": no exception";
        move_only_throwing::reset();
        expect(small_source.size() == 3u and static_source.size() == 3u)
          << "throw at " << throw_at << ", sizes " << small_source.size() << ' ' << static_source.size();
        expect(move_only_throwing::alive == 6) << "throw at " << throw_at << ", alive " << move_only_throwing::alive;
        }
      expect(move_only_throwing::alive == 0)
        << "throw at " << throw_at << ", alive after destruction " << move_only_throwing::alive;
      }
  };

  "move_only_move_assignment_throw_at_each_move"_test = []
  {
    using small_type = small_vectors::small_vector<move_only_throwing, uint32_t, 4u>;
    using static_type = small_vectors::static_vector<move_only_throwing, 4u>;
    for(int throw_at{}; throw_at != 3; ++throw_at)
      {
      move_only_throwing::reset();
        {
        small_type small_target{make_move_only<small_type>(100, 2)};
        small_type small_source{make_move_only<small_type>(0, 3)};
        static_type static_target{make_move_only<static_type>(100, 2)};
        static_type static_source{make_move_only<static_type>(0, 3)};
        move_only_throwing::moves_left = throw_at;
        expect(throws<std::runtime_error>([&small_target, &small_source] { small_target = std::move(small_source); }))
          << "small_vector, throw at " << throw_at << ": no exception";
        move_only_throwing::moves_left = throw_at;
        expect(
          throws<std::runtime_error>([&static_target, &static_source] { static_target = std::move(static_source); })
        ) << "static_vector, throw at "
          << throw_at << ": no exception";
        move_only_throwing::reset();
        auto const sizes_sum{small_target.size() + small_source.size() + static_target.size() + static_source.size()};
        expect(move_only_throwing::alive == int(sizes_sum))
          << "throw at " << throw_at << ", alive " << move_only_throwing::alive << " expected " << sizes_sum;
        }
      expect(move_only_throwing::alive == 0)
        << "throw at " << throw_at << ", alive after destruction " << move_only_throwing::alive;
      }
  };

  "move_only_swap_throw_at_each_move"_test = []
  {
    using small_type = small_vectors::small_vector<move_only_throwing, uint32_t, 4u>;
    using static_type = small_vectors::static_vector<move_only_throwing, 8u>;
    for(auto const [left_count, right_count]: {swap_sizes{2, 3}, swap_sizes{2, 7}, swap_sizes{6, 3}})
      {
      bool completed{};
      for(int throw_at{}; throw_at != 40 and not completed; ++throw_at)
        {
        move_only_throwing::reset();
          {
          small_type left{make_move_only<small_type>(0, left_count)};
          small_type right{make_move_only<small_type>(100, right_count)};
          move_only_throwing::moves_left = throw_at;
          try
            {
            left.swap(right);
            completed = true;
            }
          catch(std::runtime_error const &)
            {
            }
          move_only_throwing::reset();
          expect(move_only_throwing::alive == int(left.size() + right.size()))
            << "sizes " << left_count << ' ' << right_count << ", throw at " << throw_at << ", alive "
            << move_only_throwing::alive << ", sizes after " << left.size() << ' ' << right.size();
          if(completed)
            {
            expect(move_only_values(left) == make_values(100, right_count)) << "completed, size " << left.size();
            expect(move_only_values(right) == make_values(0, left_count)) << "completed, size " << right.size();
            }
          }
        expect(move_only_throwing::alive == 0)
          << "throw at " << throw_at << ", alive after destruction " << move_only_throwing::alive;
        }
      expect(completed) << "sizes " << left_count << ' ' << right_count << ": the swap did not complete";
      }

    bool completed{};
    for(int throw_at{}; throw_at != 40 and not completed; ++throw_at)
      {
      move_only_throwing::reset();
        {
        static_type left{make_move_only<static_type>(0, 2)};
        static_type right{make_move_only<static_type>(100, 5)};
        move_only_throwing::moves_left = throw_at;
        try
          {
          left.swap(right);
          completed = true;
          }
        catch(std::runtime_error const &)
          {
          }
        move_only_throwing::reset();
        expect(move_only_throwing::alive == int(left.size() + right.size()))
          << "static_vector, throw at " << throw_at << ", alive " << move_only_throwing::alive;
        }
      expect(move_only_throwing::alive == 0)
        << "static_vector, throw at " << throw_at << ", alive after destruction " << move_only_throwing::alive;
      }
    expect(completed) << "static_vector: the swap did not complete";
  };
};

// the constructor from iterators declares std::input_iterator like std::vector; the expected values come from
// std::vector constructed from the same iterators
static boost::ut::suite vector_input_iterator_constructor = []
{
  using namespace boost::ut;
  using small_vectors::detail::small_vector_storage_type;

  // counts 0 and 3 stay in the buffer of 4 elements, 10 goes to the heap
  "list_constructor"_test = []
  {
    using vector_type = small_vectors::small_vector<int, uint32_t, 4u>;
    for(int const count: {0, 3, 10})
      {
      std::vector<int> const values{make_values(5, count)};
      std::list<int> const source{values.begin(), values.end()};
      std::vector<int> const expected{source.begin(), source.end()};
      vector_type const vec{source.begin(), source.end()};
      expect(std::vector<int>{vec.begin(), vec.end()} == expected) << "count " << count << ", size " << vec.size();
      auto const expected_storage{count > 4 ? small_vector_storage_type::dynamic : small_vector_storage_type::buffered};
      expect(vec.active_storage() == expected_storage) << "count " << count << ": storage";
      }
    std::list<int> const source{1, 2, 3, 4, 5, 6};
    std::vector<int> const expected{source.begin(), source.end()};
    small_vectors::static_vector<int, 8u> const fixed{source.begin(), source.end()};
    expect(std::vector<int>{fixed.begin(), fixed.end()} == expected) << "static_vector, size " << fixed.size();
  };

  "forward_list_constructor"_test = []
  {
    std::forward_list<int> const source{7, 8, 9, 10, 11, 12};
    std::vector<int> const expected{source.begin(), source.end()};
    small_vectors::small_vector<int, uint32_t, 4u> const vec{source.begin(), source.end()};
    expect(std::vector<int>{vec.begin(), vec.end()} == expected) << "small_vector, size " << vec.size();
    small_vectors::static_vector<int, 8u> const fixed{source.begin(), source.end()};
    expect(std::vector<int>{fixed.begin(), fixed.end()} == expected) << "static_vector, size " << fixed.size();
  };

  "istream_iterator_constructor"_test = []
  {
    std::string const text{"4 8 15 16 23 42"};
    std::istringstream expected_stream{text};
    std::vector<int> const expected{std::istream_iterator<int>{expected_stream}, std::istream_iterator<int>{}};

    std::istringstream small_stream{text};
    small_vectors::small_vector<int, uint32_t, 4u> const vec{
      std::istream_iterator<int>{small_stream}, std::istream_iterator<int>{}
    };
    expect(std::vector<int>{vec.begin(), vec.end()} == expected) << "small_vector, size " << vec.size();

    std::istringstream static_stream{text};
    small_vectors::static_vector<int, 8u> const fixed{
      std::istream_iterator<int>{static_stream}, std::istream_iterator<int>{}
    };
    expect(std::vector<int>{fixed.begin(), fixed.end()} == expected) << "static_vector, size " << fixed.size();
  };

  // long texts own heap memory, a moved text leaves its source empty
  "move_iterator_constructor_moves_elements"_test = []
  {
    auto const make_source = []
    {
      std::list<std::string> source;
      for(char const letter: {'a', 'b', 'c', 'd', 'e', 'f'})
        source.emplace_back(long_text(letter));
      return source;
    };
    auto const count_empty = [](std::list<std::string> const & source)
    {
      int result{};
      for(std::string const & text: source)
        result += text.empty() ? 1 : 0;
      return result;
    };

    std::list<std::string> small_source{make_source()};
    std::vector<std::string> const expected{small_source.begin(), small_source.end()};
    small_vectors::small_vector<std::string, uint32_t, 4u> const vec{
      std::make_move_iterator(small_source.begin()), std::make_move_iterator(small_source.end())
    };
    expect(std::vector<std::string>{vec.begin(), vec.end()} == expected) << "small_vector, size " << vec.size();
    expect(count_empty(small_source) == 6) << "small_vector: empty sources " << count_empty(small_source);

    std::list<std::string> static_source{make_source()};
    small_vectors::static_vector<std::string, 8u> const fixed{
      std::make_move_iterator(static_source.begin()), std::make_move_iterator(static_source.end())
    };
    expect(std::vector<std::string>{fixed.begin(), fixed.end()} == expected) << "static_vector, size " << fixed.size();
    expect(count_empty(static_source) == 6) << "static_vector: empty sources " << count_empty(static_source);

    std::list<marked_counting> counted_source;
    for(int index{}; index != 6; ++index)
      counted_source.emplace_back(index);
    marked_counting::copies = 0;
    small_vectors::small_vector<marked_counting, uint32_t, 4u> const counted{
      std::make_move_iterator(counted_source.begin()), std::make_move_iterator(counted_source.end())
    };
    expect(values_of(counted) == make_values(0, 6)) << "marked_counting, size " << counted.size();
    expect(marked_counting::copies == 0) << "marked_counting: copies " << marked_counting::copies;
    small_vectors::static_vector<marked_counting, 8u> const counted_fixed{
      std::make_move_iterator(counted_source.begin()), std::make_move_iterator(counted_source.end())
    };
    expect(values_of(counted_fixed) == make_values(0, 6))
      << "marked_counting static_vector, size " << counted_fixed.size();
    expect(marked_counting::copies == 0) << "marked_counting static_vector: copies " << marked_counting::copies;
  };

  // the full static_vector reports the missing space as insert does, no element is left alive
  "static_vector_over_capacity"_test = []
  {
    tracked::reset();
      {
      std::list<tracked> source;
      for(int index{}; index != 10; ++index)
        source.emplace_back(index);
      using fixed_type = small_vectors::static_vector<tracked, 8u>;
      expect(throws<std::bad_alloc>([&source] { fixed_type const fixed{source.begin(), source.end()}; }))
        << "no std::bad_alloc";
      expect(tracked::alive == 10) << "alive " << tracked::alive;
      }
    expect(tracked::alive == 0) << "alive after destruction " << tracked::alive;
  };

  // the copy of each element and each relocation by copy throws in turn; the constructed elements are destroyed and
  // the memory is released (asan reports a leak)
  "element_exception_leaves_nothing_alive"_test = []
  {
    tracked::reset();
    std::list<tracked> source;
    for(int index{}; index != 10; ++index)
      source.emplace_back(index);

    bool small_completed{};
    for(int throw_at{}; throw_at != 200 and not small_completed; ++throw_at)
      {
      tracked::operations_left = throw_at;
      try
        {
        small_vectors::small_vector<tracked, uint32_t, 4u> const vec{source.begin(), source.end()};
        tracked::reset();
        small_completed = true;
        expect(values_of(vec) == make_values(0, 10)) << "small_vector, throw at " << throw_at;
        }
      catch(std::runtime_error const &)
        {
        }
      tracked::reset();
      expect(tracked::alive == 10) << "small_vector, throw at " << throw_at << ", alive " << tracked::alive;
      }
    expect(small_completed) << "small_vector: the construction did not complete";

    bool static_completed{};
    for(int throw_at{}; throw_at != 200 and not static_completed; ++throw_at)
      {
      tracked::operations_left = throw_at;
      try
        {
        small_vectors::static_vector<tracked, 16u> const fixed{source.begin(), source.end()};
        tracked::reset();
        static_completed = true;
        expect(values_of(fixed) == make_values(0, 10)) << "static_vector, throw at " << throw_at;
        }
      catch(std::runtime_error const &)
        {
        }
      tracked::reset();
      expect(tracked::alive == 10) << "static_vector, throw at " << throw_at << ", alive " << tracked::alive;
      }
    expect(static_completed) << "static_vector: the construction did not complete";
  };
};

auto main() -> int { return boost::ut::cfg<>.run(); }

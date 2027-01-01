// Tests of cases that had no test before the review of the test coverage (SMV001 coverage-review, part C): swap of
// two dynamic vectors, of vectors without a buffer and with itself, swap of two buffers with a throwing element,
// construction by move with a throwing copy, resize with a throwing default constructor, elements with a large
// alignment, a failed allocation, relocation of a type marked as trivially relocatable, erase, the constructors with
// a count, from iterators and from an initializer list, and the assignments of static_vector.
// The expected values come from std::vector and std::string.
#include <small_vectors/small_vector.h>
#include <small_vectors/static_vector.h>
#include <small_vectors/basic_string.h>

#include <unit_test_core.h>

#include <cstdint>
#include <new>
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

auto main() -> int { return boost::ut::cfg<>.run(); }

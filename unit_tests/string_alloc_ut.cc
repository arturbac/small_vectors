#include <small_vectors/basic_string.h>
#include <unit_test_core.h>

#include <cstddef>
#include <new>
#include <string_view>

using boost::ut::operator""_test;
using boost::ut::expect;
using boost::ut::throws;

namespace
  {
// The library allocates the dynamic buffer of a string with the nothrow aligned operator new and gets a null pointer
// when the allocation fails. The replacement below makes that failure happen on demand; a replaceable global function
// has no parameters for it, so the switch is a global of this test executable only.
bool fail_allocation{};

struct allocation_failure_scope
  {
  allocation_failure_scope() noexcept { fail_allocation = true; }

  allocation_failure_scope(allocation_failure_scope const &) = delete;
  auto operator=(allocation_failure_scope const &) -> allocation_failure_scope & = delete;

  ~allocation_failure_scope() { fail_allocation = false; }
  };

constexpr std::string_view long_text{
  "0123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789"
};
  }  // namespace

auto operator new(std::size_t size, std::align_val_t alignment, std::nothrow_t const &) noexcept -> void *
  {
  if(fail_allocation)
    return nullptr;
  try
    {
    return ::operator new(size, alignment);
    }
  catch(std::bad_alloc const &)
    {
    return nullptr;
    }
  }

//----------------------------------------------------------------------------------------------------------------------
int main()
  {
  using string = small_vectors::string;

  "string_alloc_construct"_test = []
  {
    allocation_failure_scope const failure;
    expect(throws<std::bad_alloc>([] { string const s(long_text.begin(), long_text.end()); }))
      << "construction of a long string without memory throws std::bad_alloc";
  };

  "string_alloc_assign"_test = []
  {
    string s{std::string_view{"short"}.begin(), std::string_view{"short"}.end()};
    allocation_failure_scope const failure;
    expect(throws<std::bad_alloc>([&s] { s.assign(long_text); })) << "assign without memory throws std::bad_alloc";
    expect(s.view() == std::string_view{"short"}) << "string after failed assign: " << s.view();
  };

  "string_alloc_reserve"_test = []
  {
    string s{std::string_view{"short"}.begin(), std::string_view{"short"}.end()};
    auto const capacity{s.capacity()};
    allocation_failure_scope const failure;
    expect(throws<std::bad_alloc>([&s] { s.reserve(400u); })) << "reserve without memory throws std::bad_alloc";
    expect(s.view() == std::string_view{"short"}) << "string after failed reserve: " << s.view();
    expect(s.capacity() == capacity) << "capacity after failed reserve: " << s.capacity() << " expected " << capacity;
  };

  "string_alloc_append"_test = []
  {
    string s{std::string_view{"short"}.begin(), std::string_view{"short"}.end()};
    allocation_failure_scope const failure;
    expect(throws<std::bad_alloc>([&s] { s.append(long_text); })) << "append without memory throws std::bad_alloc";
    expect(s.view() == std::string_view{"short"}) << "string after failed append: " << s.view();
  };

  "string_alloc_insert"_test = []
  {
    string s{std::string_view{"short"}.begin(), std::string_view{"short"}.end()};
    allocation_failure_scope const failure;
    expect(throws<std::bad_alloc>([&s] { s.insert(2u, long_text); })) << "insert without memory throws std::bad_alloc";
    expect(s.view() == std::string_view{"short"}) << "string after failed insert: " << s.view();
  };

  "string_alloc_shrink_to_fit"_test = []
  {
    string s{long_text.begin(), long_text.end()};
    s.reserve(400u);
    auto const capacity{s.capacity()};
    allocation_failure_scope const failure;
    expect(throws<std::bad_alloc>([&s] { s.shrink_to_fit(); })) << "shrink_to_fit without memory throws std::bad_alloc";
    expect(s.view() == long_text) << "string after failed shrink_to_fit: " << s.view();
    expect(s.capacity() == capacity) << "capacity after failed shrink_to_fit: " << s.capacity() << " expected "
                                     << capacity;
  };
  }

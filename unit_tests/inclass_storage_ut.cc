#include <small_vectors/inclass_storage.h>
#include <small_vectors/basic_string.h>
#include <small_vectors/stream/basic_string.h>

#include <unit_test_core.h>
#include <stdexcept>
#include <string>
#include <type_traits>
#ifdef __clang__
#pragma clang diagnostic ignored "-Wglobal-constructors"
#pragma clang diagnostic ignored "-Wexit-time-destructors"
#endif

using namespace boost::ut;
using small_vectors::inclass_store_t;

struct test_trivial_struct
  {
  int content;
  };

static_assert(std::alignment_of_v<test_trivial_struct> == alignof(test_trivial_struct), "Alignment mismatch.");
using namespace std::string_view_literals;

static suite<"inclass_store_trivial_tests"> inclass_store_trivial_tests = []
{
  using inclass_trivial_store
    = inclass_store_t<test_trivial_struct, sizeof(test_trivial_struct), alignof(test_trivial_struct)>;
  "default_constructor"_test = []
  {
    inclass_trivial_store store;
    expect(eq(store->content, 0));
  };
  "parameterized_constructor"_test = []
  {
    inclass_trivial_store store{10};
    expect(eq(10, store->content));
  };
  "copy_constructor"_test = []
  {
    inclass_trivial_store const original{-10};
    inclass_trivial_store const copy{original};
    expect(eq(-10, copy->content));
  };
  "move_constructor"_test = []
  {
    inclass_trivial_store original{0xfffffe};
    inclass_trivial_store const moved{std::move(original)};
    expect(eq(0xfffffe, moved->content));
  };

  "copy_assignment"_test = []
  {
    inclass_trivial_store original{0xfffffe};
    inclass_trivial_store copy;
    copy = original;
    expect(eq(0xfffffe, (*copy).content));
  };

  "move_assignment"_test = []
  {
    inclass_trivial_store original{0xfffffe};
    inclass_trivial_store moved;
    moved = std::move(original);
    expect(eq(0xfffffe, (*moved).content));
  };
};
constexpr auto test_text
  = "Lorem ipsum dolor sit amet, consectetur adipiscing elit. Duis sit amet dictum neque."
    " Aliquam erat volutpat. Vivamus bibendum pretium eros, eu porta libero dictum ut."
    " Vivamus feugiat nisi elit, quis finibus risus pellentesque non. Cras accumsan felis quis dolor malesuada,"
    " eu consequat velit malesuada."sv;

struct test_non_trivial_struct
  {
  std::string content;
  };

static suite<"inclass_store_non_trivial_tests"> inclass_store_non_trivial_tests = []
{
  using inclass_string_store
    = inclass_store_t<test_non_trivial_struct, sizeof(test_non_trivial_struct), alignof(test_non_trivial_struct)>;

  "default_constructor"_test = []
  {
    inclass_string_store store;
    expect(store->content.empty());
  };

  "parameterized_constructor"_test = []
  {
    inclass_string_store store{std::string{test_text}};
    expect(eq(test_text, (*store).content));
  };

  "copy_constructor"_test = []
  {
    inclass_string_store const original{std::string{test_text}};
    inclass_string_store copy{original};
    expect(eq(test_text, (*copy).content));
  };

  "move_constructor"_test = []
  {
    inclass_string_store original{std::string{test_text}};
    inclass_string_store const moved{std::move(original)};
    expect(eq(test_text, (*moved).content));
  };

  "copy_assignment"_test = []
  {
    inclass_string_store original{std::string{test_text}};
    inclass_string_store copy;
    copy = original;
    expect(eq(test_text, (*copy).content));
  };

  "move_assignment"_test = []
  {
    inclass_string_store original{std::string{test_text}};
    inclass_string_store moved;
    moved = std::move(original);
    expect(eq(test_text, (*moved).content));
  };
};

struct test_multi_arg_struct
  {
  std::string content;
  int integral;
  };

static suite<"inclass_store_multi_arg_struct"> inclass_store_multi_arg_struct = []
{
  using inclass_string_store = inclass_store_t<test_multi_arg_struct>;

  "default_constructor"_test = []
  {
    inclass_string_store store;
    expect(store->content.empty());
  };

  "parameterized_constructor"_test = []
  {
    inclass_string_store store{std::string{test_text}, 0x1f55aafe};
    expect(eq(test_text, (*store).content));
    expect(eq(0x1f55aafe, store->integral));
  };
};
struct forward_struct_t;

struct test_pimpl
  {
  using inclass_foraward_store = small_vectors::inclass_storage_t<forward_struct_t, 48, 8>;
  inclass_foraward_store store;

  // explicit test_pimpl(inclass_foraward_store const & data);
  test_pimpl();
  explicit test_pimpl(forward_struct_t && data);
  explicit test_pimpl(std::string_view s, int i);
  test_pimpl(test_pimpl const &);
  test_pimpl(test_pimpl &&) noexcept;
  ~test_pimpl();
  test_pimpl & operator=(test_pimpl const &);
  test_pimpl & operator=(test_pimpl &&);

  auto operator->() const noexcept [[clang::lifetimebound]] -> forward_struct_t const *;
  auto operator->() noexcept [[clang::lifetimebound]] -> forward_struct_t *;
  };

struct forward_struct_t
  {
  small_vectors::string content;
  int integral;
  };

static_assert(sizeof(forward_struct_t) == 48);

// test_pimpl::test_pimpl(inclass_foraward_store const & data) : store{data} {}
test_pimpl::test_pimpl() : store{small_vectors::inclass_storage::default_construct<inclass_foraward_store>()} {}

test_pimpl::~test_pimpl() { small_vectors::inclass_storage::destroy(store); }

test_pimpl::test_pimpl(test_pimpl const & other) : store{small_vectors::inclass_storage::copy_construct(other.store)} {}

test_pimpl::test_pimpl(test_pimpl && other) noexcept :
    store{small_vectors::inclass_storage::move_construct(std::move(other.store))}
  {
  }

test_pimpl & test_pimpl::operator=(test_pimpl const & other)
  {
  small_vectors::inclass_storage::copy_assign(store, other.store);
  return *this;
  }

test_pimpl & test_pimpl::operator=(test_pimpl && other)
  {
  small_vectors::inclass_storage::move_assign(store, std::move(other.store));
  return *this;
  }

test_pimpl::test_pimpl(forward_struct_t && data) :
    store{small_vectors::inclass_storage::construct_from<inclass_foraward_store>(std::move(data))}
  {
  }

test_pimpl::test_pimpl(std::string_view s, int i) :
    store{small_vectors::inclass_storage::construct_from<inclass_foraward_store>(
      small_vectors::string{s}, i

    )}
  {
  }

auto test_pimpl::operator->() const noexcept -> forward_struct_t const *
  {
  return small_vectors::inclass_storage::ptr(store);
  }

auto test_pimpl::operator->() noexcept -> forward_struct_t * { return small_vectors::inclass_storage::ptr(store); }

static suite<"inclass_forward__struct"> inclass_forward_struct = []
{
  "default_constructor"_test = []
  {
    test_pimpl store;
    expect(store->content.empty());
  };
  "copy_constructor"_test = []
  {
    test_pimpl const original{test_text, 0x55aaff};
    test_pimpl copy{original};
    expect(eq(test_text, copy->content));
    expect(eq(0x55aaff, copy->integral));
  };
  "move_constructor"_test = []
  {
    test_pimpl original{test_text, 0x55aaff};
    test_pimpl const moved{std::move(original)};
    expect(eq(test_text, moved->content));
    expect(eq(0x55aaff, moved->integral));
  };
  "copy_assignment"_test = []
  {
    test_pimpl original{forward_struct_t{small_vectors::string{test_text}, 0x55aaff}};
    test_pimpl copy;
    copy = original;
    expect(eq(test_text, copy->content));
    expect(eq(0x55aaff, copy->integral));
  };
  "move_assignment"_test = []
  {
    test_pimpl original{forward_struct_t{small_vectors::string{test_text}, 0x55aaff}};
    test_pimpl moved;
    moved = std::move(original);
    expect(eq(test_text, moved->content));
    expect(eq(0x55aaff, moved->integral));
  };
};

struct lifetime_counter
  {
  int constructed;
  int destroyed;

  [[nodiscard]]
  constexpr auto alive() const noexcept -> int
    { return constructed - destroyed; }
  };

struct throwing_move_counted
  {
  int value;
  bool throw_on_move;
  lifetime_counter * counter;

  throwing_move_counted(
    int v, bool should_throw, lifetime_counter & c [[clang::lifetimebound]]
  ) :
      value{v},
      throw_on_move{should_throw},
      counter{&c}
    { ++counter->constructed; }

  throwing_move_counted(throwing_move_counted && other) :
      value{other.value},
      throw_on_move{other.throw_on_move},
      counter{other.counter}
    {
    if(other.throw_on_move)
      throw std::runtime_error{"move construction"};
    ++counter->constructed;
    }

  auto operator=(throwing_move_counted && other) -> throwing_move_counted &
    {
    if(other.throw_on_move)
      throw std::runtime_error{"move assignment"};
    value = other.value;
    return *this;
    }

  ~throwing_move_counted() { ++counter->destroyed; }
  };

struct trivial_assign_counted
  {
  int value;
  lifetime_counter * counter;

  trivial_assign_counted(
    int v, lifetime_counter & c [[clang::lifetimebound]]
  ) noexcept :
      value{v},
      counter{&c}
    { ++counter->constructed; }

  trivial_assign_counted(trivial_assign_counted const & other) noexcept : value{other.value}, counter{other.counter}
    { ++counter->constructed; }

  auto operator=(trivial_assign_counted const &) noexcept -> trivial_assign_counted & = default;
  auto operator=(trivial_assign_counted &&) noexcept -> trivial_assign_counted & = default;

  ~trivial_assign_counted() { ++counter->destroyed; }
  };

static_assert(std::is_trivially_move_assignable_v<trivial_assign_counted>);
static_assert(not std::is_trivially_destructible_v<trivial_assign_counted>);

static suite<"inclass_store_move_assignment_lifetime"> inclass_store_move_assignment_lifetime = []
{
  "throwing_move_assignment_keeps_target_alive"_test = []
  {
    using store_type = inclass_store_t<throwing_move_counted>;
    lifetime_counter counter{};
      {
      store_type target{1, false, counter};
      store_type source{2, true, counter};
      expect(throws<std::runtime_error>([&target, &source] { target = std::move(source); }))
        << "move assignment throws";
      expect(counter.alive() == 2) << "alive after exception " << counter.alive() << " constructed "
                                   << counter.constructed << " destroyed " << counter.destroyed;
      }
    expect(counter.destroyed == counter.constructed)
      << "constructed " << counter.constructed << " destroyed " << counter.destroyed;
  };

  "trivial_move_assignment_destroys_once"_test = []
  {
    using store_type = inclass_store_t<trivial_assign_counted>;
    lifetime_counter counter{};
      {
      store_type target{1, counter};
      store_type source{2, counter};
      target = std::move(source);
      expect(target->value == 2) << "value after move assignment " << target->value;
      expect(counter.alive() == 2) << "alive after move assignment " << counter.alive() << " constructed "
                                   << counter.constructed << " destroyed " << counter.destroyed;
      }
    expect(counter.destroyed == counter.constructed)
      << "constructed " << counter.constructed << " destroyed " << counter.destroyed;
  };
};

struct trivial_ops_counted
  {
  int value;
  int * destroyed;

  trivial_ops_counted() noexcept = default;

  constexpr trivial_ops_counted(int v, int & d [[clang::lifetimebound]]) noexcept : value{v}, destroyed{&d} {}

  trivial_ops_counted(trivial_ops_counted const &) noexcept = default;
  trivial_ops_counted(trivial_ops_counted &&) noexcept = default;
  auto operator=(trivial_ops_counted const &) noexcept -> trivial_ops_counted & = default;
  auto operator=(trivial_ops_counted &&) noexcept -> trivial_ops_counted & = default;

  ~trivial_ops_counted()
    {
    if(destroyed != nullptr)
      ++*destroyed;
    }
  };

static_assert(not std::is_trivially_default_constructible_v<trivial_ops_counted>);
static_assert(not std::is_trivially_copy_constructible_v<trivial_ops_counted>);
static_assert(not std::is_trivially_move_constructible_v<trivial_ops_counted>);
static_assert(std::is_trivially_copy_assignable_v<trivial_ops_counted>);
static_assert(std::is_trivially_move_assignable_v<trivial_ops_counted>);
static_assert(not std::is_trivially_destructible_v<trivial_ops_counted>);
static_assert(not std::is_trivially_copyable_v<trivial_ops_counted>);

static suite<"inclass_store_trivial_operations_lifetime"> inclass_store_trivial_operations_lifetime = []
{
  "store_constructs_and_assigns_objects"_test = []
  {
    using store_type = inclass_store_t<trivial_ops_counted>;
    int destroyed{};
      {
      store_type const empty;
      store_type const source{7, destroyed};
      store_type copy{source};
      store_type const moved{std::move(copy)};
      store_type target{1, destroyed};
      target = source;
      expect(empty->value == 0 and empty->destroyed == nullptr)
        << "value after default construction " << empty->value << " counter set " << (empty->destroyed != nullptr);
      expect(moved->value == 7) << "value after move construction " << moved->value;
      expect(target->value == 7) << "value after copy assignment " << target->value;
      expect(destroyed == 0) << "destroyed before the end of the scope " << destroyed;
      }
    expect(destroyed == 4) << "destroyed " << destroyed << " of 4 objects with a counter";
  };

  "free_functions_construct_and_assign_objects"_test = []
  {
    using storage_type = small_vectors::
      inclass_storage_t<trivial_ops_counted, sizeof(trivial_ops_counted), alignof(trivial_ops_counted)>;
    namespace storage = small_vectors::inclass_storage;
    int destroyed{};
    auto empty{storage::default_construct<storage_type>()};
    auto source{storage::construct_from<storage_type>(7, destroyed)};
    auto copy{storage::copy_construct(source)};
    auto moved{storage::move_construct(std::move(copy))};
    auto copy_target{storage::construct_from<storage_type>(1, destroyed)};
    storage::copy_assign(copy_target, source);
    auto move_source{storage::construct_from<storage_type>(3, destroyed)};
    auto move_target{storage::construct_from<storage_type>(2, destroyed)};
    storage::move_assign(move_target, std::move(move_source));
    expect(storage::ptr(empty)->value == 0 and storage::ptr(empty)->destroyed == nullptr)
      << "value after default construction " << storage::ptr(empty)->value << " counter set "
      << (storage::ptr(empty)->destroyed != nullptr);
    expect(storage::ptr(moved)->value == 7) << "value after move construction " << storage::ptr(moved)->value;
    expect(storage::ptr(copy_target)->value == 7) << "value after copy assignment " << storage::ptr(copy_target)->value;
    expect(storage::ptr(move_target)->value == 3) << "value after move assignment " << storage::ptr(move_target)->value;
    expect(destroyed == 0) << "destroyed before destroy " << destroyed;
    storage::destroy(empty);
    storage::destroy(source);
    storage::destroy(copy);
    storage::destroy(moved);
    storage::destroy(copy_target);
    storage::destroy(move_source);
    storage::destroy(move_target);
    expect(destroyed == 6) << "destroyed " << destroyed << " of 6 objects with a counter";
  };
};

struct trivially_copyable_pair
  {
  int first;
  int second;
  };

static_assert(std::is_trivially_copyable_v<trivially_copyable_pair>);
static_assert(std::is_trivially_destructible_v<trivially_copyable_pair>);

static suite<"inclass_storage_trivially_copyable"> inclass_storage_trivially_copyable = []
{
  "free_functions_copy_bytes_of_trivially_copyable_type"_test = []
  {
    using storage_type = small_vectors::
      inclass_storage_t<trivially_copyable_pair, sizeof(trivially_copyable_pair), alignof(trivially_copyable_pair)>;
    namespace storage = small_vectors::inclass_storage;
    auto source{storage::construct_from<storage_type>(7, -11)};
    auto copy{storage::copy_construct(source)};
    expect(storage::ptr(copy)->first == 7 and storage::ptr(copy)->second == -11)
      << "value after copy construction " << storage::ptr(copy)->first << ' ' << storage::ptr(copy)->second;
    auto moved{storage::move_construct(std::move(copy))};
    expect(storage::ptr(moved)->first == 7 and storage::ptr(moved)->second == -11)
      << "value after move construction " << storage::ptr(moved)->first << ' ' << storage::ptr(moved)->second;
    auto copy_target{storage::construct_from<storage_type>(1, 2)};
    storage::copy_assign(copy_target, source);
    expect(storage::ptr(copy_target)->first == 7 and storage::ptr(copy_target)->second == -11)
      << "value after copy assignment " << storage::ptr(copy_target)->first << ' ' << storage::ptr(copy_target)->second;
    auto move_source{storage::construct_from<storage_type>(3, -4)};
    auto move_target{storage::construct_from<storage_type>(5, 6)};
    storage::move_assign(move_target, std::move(move_source));
    expect(storage::ptr(move_target)->first == 3 and storage::ptr(move_target)->second == -4)
      << "value after move assignment " << storage::ptr(move_target)->first << ' ' << storage::ptr(move_target)->second;
  };
};

int main()
  {
  // Running the tests
  return boost::ut::cfg<>.run();
  }

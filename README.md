# small_vectors 
![MIT](https://img.shields.io/badge/license-MIT-blue.svg) ![CMake](https://github.com/arturbac/fixed_math/workflows/CMake/badge.svg)
![language](https://img.shields.io/badge/language-C%2B%2B23-red.svg) 

C++23 utilities library

## Features
- **implements 2 relocation optimizations** - clang triviall relocatation (from trait __is_trivially_relocatable) and trivially_destructible_after_move by annotating non trivial classes with adl function
- **Static Vector**: Trivially copyable for types that are trivially copyable, enabling compiler optimizations such as `memcpy` for copying operations (since v3.0.3-devel).
- **Address Independence**: static vectors and static string offer in-class storage, making them address-independent and suitable for interprocess data exchange.
- **Dynamic and Custom Sized Storage**: Small vectors support dynamic memory allocation with customizable size types. Static vectors adjust the minimal size type based on the number of elements.
- **Constant Evaluation**: Static vectors can be fully evaluated at compile time for trivial element types.
- **Basic String with Dual Storage**: Provides a basic string implementation with both dynamic and static in-class storage options. The static storage variant is address-independent.
- **Basic Fixed String**: Enables manipulation of constant evaluated string literals.
- **Expected/Unexpected**: since v5.0.0 `<small_vectors/utils/expected.h>` is removed; `cxx23::expected` is in the separate library [cxx23_expected](https://github.com/arturbac/cxx23_expected) (header `<cxx23/expected.h>`, target `cxx23_expected::cxx23_expected`). The containers relocate `cxx23::expected` by copying the memory when its value and its error allow it: cxx23_expected declares `adl_decl_trivially_relocatable` for it. The library itself does not depend on cxx23_expected; the unit tests of a standalone build fetch it through CPM, the option `SMALL_VECTORS_FETCH_EXPECTED` (default: `ON` only in a standalone build) turns this off together with the test of the relocation.

- **Lifetime of views**: the accessors that return a view, a pointer or an iterator into a container are marked `[[clang::lifetimebound]]`, so clang reports a view that outlives its container. Where the lifetime analysis of clang can not follow the storage (`std::launder`, memory from the heap, a view built from a pointer and a size), `small_vectors::tied_to(owner, value)` from `<small_vectors/lifetime.h>` returns `value` and ties its lifetime to `owner`; the caller guarantees that `value` lives no longer than `owner`. It is a function object, so argument dependent lookup never finds it: call it qualified, and an unqualified `tied_to` of another library called with small_vectors types is not ambiguous with it.

## Minor Utility Features
- **Meta Packed Struct**: Supports bit-packing data with strong typing. Version 2.3.0 introduced signed type support.
- **Strong Type Wrapping**: Allows for the strong type wrapping of primitive types.
- **Unaligned Access**: Functions for memory unaligned access are fully capable of being executed at compile time starting with v2.4.2.

## Interprocess Features
- **Fork Wrapper**: Simplifies process spawning with an interface similar to `std::async`.
- **Shared Memory Utilities**: Facilitates the construction and access of data in shared interprocess memory with automated memory access indexing to prevent errors.

### examples

#### small_vector and static_vector
```C++

#include <coll/static_vector.h>

//static vector with in buffer class memory for 10 elements
coll::static_vector<uint32_t,10u> vec10;

//small vector with in buffer class memory for coll::union_min_number_of_elements<int32_t,uint8_t>

coll::small_vector<int32_t,uint8_t> vec10;

//equivalent for std::vector<int32_t> with size type eq size_t and not in class buffer memory
coll::small_vector<int32_t,size_t,0> vec10;

```

#### memutil::unaligned
```C++
consteval auto make_version_data(string_view sub_ver, string_view data_ver, uint16_t ver_minor, uint16_t comp_minor)
  {
  constexpr auto converter = [](char c) noexcept -> std::byte { return static_cast<std::byte>(c); };
  std::array<std::byte, map_version_t::map_version_raw_size> res{};
  auto it{ranges::transform(sub_ver, res.begin(), converter).out};
  *it = std::byte(' ');  // make space
  ++it;
  it = ranges::transform(data_ver, it, converter).out;
  *it = std::byte{};
  it = ranges::next(res.begin(), map_version_t::map_version_name_chars);
  it = memutil::unaligned_store<uint16_t>(it, expected_version_major);
  it = memutil::unaligned_store<uint16_t>(it, expected_version_minor);
  it = memutil::unaligned_store<uint16_t>(it, expected_version_major);
  memutil::unaligned_store<uint16_t>(it, expected_cmp_minor);
  return res;
  }
static constexpr std::array<std::byte, map_version_t::map_version_raw_size> 
  polska_6_1451_6_18{ make_version_data("Polska", "2403", 1451, 18)};
```
#### shared mem utils
example using static vector, basic_static_string between processes with memory offset table declaration
```C++
//used types between processes
struct foo
  {
  int a,a_;
  double b;
  int64_t c;
  };

using message = coll::static_u8string<512>;
using vector_type = coll::static_vector<uint32_t,128u>;

// memory offset table
using foo_obj_decl = ip::shared_type_decl<foo>;
using shared_vector_decl = ip::shared_type_decl<vector_type,foo_obj_decl>;
using ref_obj_decl = ip::shared_type_decl<int,shared_vector_decl>;
using message_decl = ip::shared_type_decl<message,ref_obj_decl>;

bip::mapped_region region ( shm, bip::read_write );

// construct objects in main process
foo & foo_obj{*ip::construct_at<foo_obj_decl>(region, foo{.a=1,.a_=0,.b=0.5, .c=0xffffffff })};
auto & ref_obj{*ip::construct_at<ref_obj_decl>(region, 2u)};
auto & ref_string { *ip::construct_at<message_decl>(region, u8"message hello world"sv) };
vector_type & vector_obj{ *ip::construct_at<shared_vector_decl>(region) };
resize(vector_obj,1);
front(vector_obj) = 2;

//alter data at forked process
auto child = ip::fork([](std::string_view shared_mem_name )
  {
  bip::shared_memory_object shm_obj{ bip::open_only, shared_mem_name.data() , bip::read_write };
  bip::mapped_region cregion{ shm_obj, bip::read_write };
  
  //reference shared objects
  foo & cfoo_obj{ ip::ref<foo_obj_decl>(cregion) };
  vector_type & vector { ip::ref<shared_vector_decl>(cregion) };
  auto & cref_string { ip::ref<message_decl>(cregion) };
  auto & cref_obj{ip::ref<ref_obj_decl>(cregion)};

  //read write data
  ut::expect( cfoo_obj.a == 1 );
  ut::expect( cfoo_obj.b == 0.5 );
  ut::expect( cfoo_obj.c == 0xffffffff );
  cfoo_obj.a = 2;
  cfoo_obj.b = 1.5;
  cfoo_obj.c = -0x1ffffffff;
  
  ut::expect(size(vector) == 1u );
  ut::expect(front(vector) == 2u );
  ut::expect(resize(vector,128) == coll::vector_outcome_e::no_error ) >> ut::fatal;
  pop_back(vector);
  std::iota(begin(vector), end(vector), 2);
  
  ut::expect( cref_string.view() == u8"message hello world"sv );
  cref_string = u8"hello world from child"sv;
  cref_obj += 2;

  return true;
  },
  shmem_name );

// check modified data at forked process
ut::expect(child->join()) >> ut::fatal;
ut::expect( foo_obj.a == 2 );
ut::expect( foo_obj.b == 1.5 );
ut::expect( foo_obj.c == -0x1ffffffff );

ut::expect( ref_string.view() == u8"hello world from child"sv );

ut::expect(ref_obj == 4 );

ut::expect(size(vector_obj) == 127u );
ut::expect(front(vector_obj) == 2 );
ut::expect(back(vector_obj) == 128 );
```

#### meta_packed_struct
```C++
enum struct mbs_fields 
  {
    field_1, field_2, field_3, field_4
  };
enum struct example_enum_value : uint8_t
  { value0 = 0, value1, value2, value3 };

using enum mbs_fields;
// pack bit struct
using mixed_bitfiled_struct3 = 
    meta_packed_struct<
      member<uint8_t,mbs_fields::field_1,4>,
      member<bool,mbs_fields::field_2,1>,
      member<uint64_t ,mbs_fields::field_3,56>,
      member<example_enum_value, mbs_fields::field_4,3>
      >;
mixed_bitfiled_struct3 mbs;
get<field_3>(mbs) = (0x1llu<<56)-1;
constexpr_test(get<field_1>(mbs) == 0 );
constexpr_test(get<field_2>(mbs) == false );
constexpr_test(get<field_3>(mbs) == (0x1llu<<56)-1 );
constexpr_test(get<field_4>(mbs) == example_enum_value{} );

auto packed_value = pack_value<uint64_t>(mbs);
constexpr_test(packed_value == 0b00'11111111111111111111111111111111111111111111111111111111'0'0000 );

// unpack bitstruct
using mixed_bitfiled_struct2 = 
  meta_packed_struct<
    member<uint8_t,mbs_fields::field_1,4>,
    member<bool,mbs_fields::field_2,1>,
    member<uint16_t ,mbs_fields::field_3,16>,
    member<example_enum_value, mbs_fields::field_4,3>
    >;
constexpr auto fcount = filed_count<mixed_bitfiled_struct2>();
constexpr_test(fcount == 4);
constexpr auto s_bit_width = bit_width<mixed_bitfiled_struct2>();
constexpr_test(s_bit_width == 24);
uint32_t packed_value{ 0b011000011111111000010010 };
auto mbs{ unpack_value<mixed_bitfiled_struct2>(packed_value) };

constexpr_test(get<field_1>(mbs) == 0x02 );
constexpr_test(get<field_2>(mbs) == true );
constexpr_test(get<field_3>(mbs) == 0x0ff0 );
constexpr_test(get<field_4>(mbs) == value3 );
```
## Changes of behaviour in 5.0.0

Version 5.0.0 changes the behaviour of existing functions. Code that moves from 4.0.0 checks the points below.

### Build and packaging
- **Inline namespace**: the library is in `small_vectors::inline v5_0` (4.0.0 and earlier: `v3_3`), so code built
  against 4.0.0 and code built against 5.0.0 do not share symbol names in one program.
- **`<small_vectors/utils/expected.h>` removed**: `cxx23::expected` comes from
  [cxx23_expected](https://github.com/arturbac/cxx23_expected). A program that uses small_vectors together with
  simple_enum needs a simple_enum release that also takes `cxx23::expected` from cxx23_expected (simple_enum 2.0.0
  or newer); simple_enum 1.x with its own copy of expected (API 3) stops the build with `#error`.
- **CMake**: the minimum is CMake 4.3 when small_vectors is a subproject and CMake 4.4 for a standalone build and the
  presets.
- **Installed CMake package**: the package configuration files are installed only with
  `SMALL_VECTORS_EXPORT_CMAKE_TARGETS=ON` (the default); `small_vectorsTargets.cmake` is installed into
  `CMAKE_INSTALL_LIBDIR` next to `small_vectorsConfig.cmake`.
- **Options of the unit tests**: `SMALL_VECTORS_ENABLE_UNIT_TESTS`, `SMALL_VECTORS_FETCH_EXPECTED` and
  `SMALL_VECTORS_COVERAGE` exist only in a standalone build; a project above gets no cache entries from them.

### Containers
- **Element type**: `small_vector` and `static_vector` require an element type that is movable or copyable and
  destructible; a type without a move and without a copy is rejected at compile time.
- **static_vector push_back**: `push_back` (member and free function) of a full `static_vector` throws
  `std::bad_alloc` and leaves the vector unchanged, like `small_vector::push_back` when the allocation fails; 4.0.0
  dropped the element without any report. `emplace_back( vec, args ... )` returns
  `vector_outcome_e::out_of_storage` instead of throwing.
- **Constructor with a count**: `small_vector(count)` throws `std::bad_alloc` when the allocation fails and is no
  longer `noexcept`; 4.0.0 returned an empty vector. A size whose allocation overflows `size_t` also throws
  `std::bad_alloc`.
- **Constructors from input iterators** accept every `std::input_iterator` (for example of `std::list` or a stream);
  non random access iterators append the elements one by one and throw `std::bad_alloc` when the space ends.
- **reserve** accepts a capacity equal to `max_size()`, like `std::vector::reserve`.
- **emplace before existing elements** constructs the new element with parentheses, `T(args...)`, not with braces,
  so a constructor taking `std::initializer_list` is not chosen there.
- **Move only elements** (no copy, a move that may throw) are moved during growth, move construction, move
  assignment and swap, like `std::move_if_noexcept` in `std::vector`; a throw leaves the basic guarantee.
- **swap** requires `std::movable` instead of `std::copyable` and is `noexcept` only when swapping the elements
  is `noexcept`; 4.0.0 declared it `noexcept` always.
- **noexcept of insert and emplace** follows the operations on the element: insert from iterators to
  lvalues is `noexcept` only with a `noexcept` copy, `static_vector::emplace_back` only with a `noexcept`
  construction of the element.
- **insert of a long range**: a source range longer than `size_type` can hold gives
  `vector_outcome_e::out_of_storage` (`std::bad_alloc` in `small_vector::insert`); 4.0.0 cut the count, so
  `static_vector` wrote past its buffer and `small_vector` inserted only a part.
- **noexcept of moves**: the move constructor, move assignment and `assign(&&)` are `noexcept` when the element
  relocates without exception (a `noexcept` move or a `noexcept` copy), no longer by the assignment of the
  element; `std::vector` of such vectors moves them at reallocation where 4.0.0 copied them.
- **static_vector::emplace with `vector_tune_e::unchecked`** is `noexcept` only with a `noexcept` construction
  and assignment of the element; 4.0.0 declared it `noexcept` always.

### Strings
- **erase** with an index past the end is a contract violation: the error handler reports it and the program
  ends with `std::abort`, as for an element access out of range (with `SMALL_VECTORS_CHECK_VALID_ELEMENT_ACCESS`,
  on by default).
- **Length checks**: append, insert, replace, assign and the fill constructors throw `std::length_error` before the
  string changes when the new length does not fit in `size_type` or in the storage of a `static_string`.
- **replace** with a count past the end of the string stops at the end, like `std::basic_string::replace`.
- **Failed allocation** throws `std::bad_alloc` and leaves the string unchanged.

### Algorithms
- **algo/bwt**: `encode` and `decode` are no longer `noexcept`; they allocate work buffers and pass
  `std::bad_alloc` to the caller.

## Compilers

The minimum is C++23 with clang 22 or gcc 15, and CMake 4.3 (4.4 for a standalone build and the presets).

### Workflows tested in the CI
- `cmake --workflow --preset="clang-22-release"` with libstdc++ of gcc 15, C++23
- `cmake --workflow --preset="clang-22-libc++release"`, C++23
- `cmake --workflow --preset="clang-23-release"` with libstdc++ of gcc 16, C++23
- `cmake --workflow --preset="clang-23-libc++release"`, C++23
- `cmake --workflow --preset="gcc-15-release"`, C++23
- `cmake --workflow --preset="gcc-16-release"`, C++23

### MSVC
- Tested intermittently

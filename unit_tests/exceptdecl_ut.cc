#include <small_vectors/exceptdecl/nothrow_emplace.h>
#include <small_vectors/exceptdecl/nothrow_emplace_back.h>
#include <small_vectors/exceptdecl/nothrow_insert.h>
#include <exceptdecl_test_types.h>
#include <unit_test_core.h>

#include <string>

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
  }  // namespace

auto main() -> int { return boost::ut::cfg<>.run(); }

#include <rgn/navigation/foundation/generational_handle.h>
#include <rgn/navigation/foundation/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/memory/shared_budget_allocator.h>
#include <rgn/navigation/foundation/navigation_identifier.h>

#include <cstddef>
#include <type_traits>

namespace {
struct HostTag {};
using Handle = rgn::GenerationalHandle<HostTag>;
using Budget = rgn::RetainedMemoryBudget;
using Allocator = rgn::foundation_detail::SharedBudgetAllocator<int>;
static_assert(!Handle{}.valid());
static_assert(Handle{0, 1}.valid());
static_assert(std::is_constructible_v<Budget, std::size_t>);
static_assert(std::is_constructible_v<Allocator, const Budget*>);
static_assert(rgn::NavigationIdentifier<HostTag>::fromValue(42).value() == 42);
} // namespace

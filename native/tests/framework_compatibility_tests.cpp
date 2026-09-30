#include <beyond_the_stars/navigation/foundation/generational_handle.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_identifier.h>

#include <cstddef>
#include <type_traits>

namespace {
struct HostTag {};
using Handle = beyond_the_stars::GenerationalHandle<HostTag>;
using Budget = beyond_the_stars::RetainedMemoryBudget;
using Allocator = beyond_the_stars::foundation_detail::SharedBudgetAllocator<int>;
static_assert(!Handle{}.valid());
static_assert(Handle{0, 1}.valid());
static_assert(std::is_constructible_v<Budget, std::size_t>);
static_assert(std::is_constructible_v<Allocator, const Budget*>);
static_assert(beyond_the_stars::NavigationIdentifier<HostTag>::fromValue(42).value() == 42);
} // namespace

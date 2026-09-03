#include <beyond_the_stars/navigation/ground/ground_query_trace_scope.h>

#include <utility>

namespace beyond_the_stars::ground::detail {
namespace {

thread_local bool queryTraceCollectionEnabled{true};

} // namespace

GroundQueryTraceSuppression::GroundQueryTraceSuppression() noexcept
    : previous_(std::exchange(queryTraceCollectionEnabled, false)) {}

GroundQueryTraceSuppression::~GroundQueryTraceSuppression() {
    queryTraceCollectionEnabled = previous_;
}

bool groundQueryTraceCollectionEnabled() noexcept {
    return queryTraceCollectionEnabled;
}

} // namespace beyond_the_stars::ground::detail

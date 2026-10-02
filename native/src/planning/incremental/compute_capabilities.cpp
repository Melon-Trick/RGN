#include <rgn/planning/incremental/compute/backend_registry.h>
#include <rgn/planning/incremental/compute_modes.h>

#include "rgn/planning/incremental/navigation_compute_backend.h"
#include "rgn/planning/incremental/navigation_incremental_routes.h"

namespace rgn {
NavigationComputeCapabilities navigationComputeCapabilities(NavigationComputeBackend backend,
                                                            IncrementalAlgorithm algorithm) {
    if (!compute_detail::supports(algorithm, backend))
        return {NavigationComputeSupport::notSupported,
                false,
                false,
                false,
                0,
                {},
                "unsupported algorithm/backend combination"};
    const auto* registration = compute_detail::batchBackendRegistration(backend);
    if (!registration)
        return {NavigationComputeSupport::notSupported,
                false,
                false,
                false,
                0,
                {},
                "unknown compute backend"};
    try {
        return registration->capabilities();
    } catch (const NavigationComputeNotSupported& error) {
        return {NavigationComputeSupport::notSupported, false, false, false, 0, {}, error.what()};
    }
}
} // namespace rgn

#pragma once
#include <cstdint>
#include <stdexcept>
#include <string>

namespace beyond_the_stars {
enum class NavigationComputeBackend : std::uint32_t {
    cpu,
    vulkan
};
enum class IncrementalAlgorithm : std::uint32_t;
enum class NavigationComputeSupport : std::uint32_t {
    supported,
    notSupported
};
struct NavigationComputeCapabilities {
    NavigationComputeSupport support{NavigationComputeSupport::notSupported};
    bool hardware{}, binary64Costs{}, timestamps{};
    std::uint64_t maximumStorageBytes{};
    std::string device, message;
};
class NavigationComputeNotSupported final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
/// Uses the same device admission as creation. No CPU fallback for a requested GPU backend.
[[nodiscard]] NavigationComputeCapabilities
navigationComputeCapabilities(NavigationComputeBackend backend, IncrementalAlgorithm algorithm);
} // namespace beyond_the_stars

#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {

/// Sparse bit-matrix of cross-volume region reachability.
class VolumeRegionMatrix final {
public:
    /// Largest region identifier representable by one 64-bit mask.
    static constexpr std::uint8_t maximumRegionId = 63;
    static constexpr std::uint16_t maximumVolumeId = 1023;

    [[nodiscard]] bool setRegionReference(std::uint8_t localRegionId,
                                          std::uint16_t targetVolumeId,
                                          std::uint8_t targetRegionId);
    [[nodiscard]] bool hasReference(std::uint8_t localRegionId,
                                    std::uint16_t targetVolumeId,
                                    std::uint8_t targetRegionId) const noexcept;
    [[nodiscard]] std::uint64_t referenceMask(std::uint8_t localRegionId,
                                              std::uint16_t targetVolumeId) const noexcept;
    [[nodiscard]] bool setReferenceMask(std::uint8_t localRegionId,
                                        std::uint16_t targetVolumeId,
                                        std::uint64_t regionMask);
    [[nodiscard]] bool clearRegionReferences(std::uint8_t localRegionId);
    [[nodiscard]] std::vector<std::uint16_t> referencedVolumes(std::uint8_t localRegionId) const;
    [[nodiscard]] std::size_t relationCount() const noexcept {
        return sparseReferences_.size();
    }

private:
    [[nodiscard]] static constexpr bool valid(std::uint8_t localRegionId,
                                              std::uint16_t targetVolumeId) noexcept {
        return localRegionId <= maximumRegionId && targetVolumeId <= maximumVolumeId;
    }
    [[nodiscard]] static constexpr std::uint16_t encodeKey(std::uint8_t localRegionId,
                                                           std::uint16_t targetVolumeId) noexcept {
        return static_cast<std::uint16_t>((std::uint32_t{targetVolumeId} << 6U) | localRegionId);
    }
    static constexpr void decodeKey(std::uint16_t key,
                                    std::uint8_t& localRegionId,
                                    std::uint16_t& targetVolumeId) noexcept {
        localRegionId = static_cast<std::uint8_t>(key & 0x3FU);
        targetVolumeId = static_cast<std::uint16_t>(key >> 6U);
    }

    std::unordered_map<std::uint16_t, std::uint64_t> sparseReferences_;
};

} // namespace beyond_the_stars

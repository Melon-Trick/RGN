#include <beyond_the_stars/navigation/topology/volume_region_matrix.h>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace beyond_the_stars {

bool VolumeRegionMatrix::setRegionReference(std::uint8_t localRegionId,
                                            std::uint16_t targetVolumeId,
                                            std::uint8_t targetRegionId) {
    if (!valid(localRegionId, targetVolumeId) || targetRegionId > maximumRegionId)
        return false;
    sparseReferences_[encodeKey(localRegionId, targetVolumeId)] |= std::uint64_t{1}
                                                                   << targetRegionId;
    return true;
}

bool VolumeRegionMatrix::hasReference(std::uint8_t localRegionId,
                                      std::uint16_t targetVolumeId,
                                      std::uint8_t targetRegionId) const noexcept {
    if (!valid(localRegionId, targetVolumeId) || targetRegionId > maximumRegionId)
        return false;
    const auto found = sparseReferences_.find(encodeKey(localRegionId, targetVolumeId));
    return found != sparseReferences_.end()
           && (found->second & (std::uint64_t{1} << targetRegionId)) != 0;
}

std::uint64_t VolumeRegionMatrix::referenceMask(std::uint8_t localRegionId,
                                                std::uint16_t targetVolumeId) const noexcept {
    if (!valid(localRegionId, targetVolumeId))
        return 0;
    const auto found = sparseReferences_.find(encodeKey(localRegionId, targetVolumeId));
    return found == sparseReferences_.end() ? 0 : found->second;
}

bool VolumeRegionMatrix::setReferenceMask(std::uint8_t localRegionId,
                                          std::uint16_t targetVolumeId,
                                          std::uint64_t regionMask) {
    if (!valid(localRegionId, targetVolumeId))
        return false;
    const std::uint16_t key = encodeKey(localRegionId, targetVolumeId);
    if (regionMask == 0)
        sparseReferences_.erase(key);
    else
        sparseReferences_[key] = regionMask;
    return true;
}

bool VolumeRegionMatrix::clearRegionReferences(std::uint8_t localRegionId) {
    if (localRegionId > maximumRegionId)
        return false;
    std::erase_if(sparseReferences_, [&](const auto& entry) {
        std::uint8_t decodedRegion{};
        std::uint16_t decodedVolume{};
        decodeKey(entry.first, decodedRegion, decodedVolume);
        static_cast<void>(decodedVolume);
        return decodedRegion == localRegionId;
    });
    return true;
}

std::vector<std::uint16_t> VolumeRegionMatrix::referencedVolumes(std::uint8_t localRegionId) const {
    std::vector<std::uint16_t> result;
    if (localRegionId > maximumRegionId)
        return result;
    for (const auto& [key, mask] : sparseReferences_) {
        if (mask == 0)
            continue;
        std::uint8_t decodedRegion{};
        std::uint16_t decodedVolume{};
        decodeKey(key, decodedRegion, decodedVolume);
        if (decodedRegion == localRegionId)
            result.push_back(decodedVolume);
    }
    std::sort(result.begin(), result.end());
    return result;
}

} // namespace beyond_the_stars

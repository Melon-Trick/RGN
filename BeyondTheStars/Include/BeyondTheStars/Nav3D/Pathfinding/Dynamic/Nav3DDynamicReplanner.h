#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPathLibrary.h>

#include <cstddef>

namespace beyond_the_stars {

enum class Nav3DReplanLevel {
    localAvoidance,
    partialReplan,
    fullReplan,
    failed,
};

struct Nav3DReplanSettings {
    std::size_t maximumValidatedSegments{64};
    std::size_t maximumRepairCandidates{16};
    bool enablePartialReplan{true};

    [[nodiscard]] bool valid() const noexcept {
        return maximumValidatedSegments > 0 && maximumRepairCandidates > 0;
    }
};

struct Nav3DReplanResult {
    Nav3DReplanLevel level{Nav3DReplanLevel::failed};
    PathResult query{};
    std::size_t rejoinPointIndex{};
    std::size_t validatedSegments{};

    [[nodiscard]] explicit operator bool() const noexcept {
        return level != Nav3DReplanLevel::failed && static_cast<bool>(query);
    }
};

class Nav3DDynamicReplanner final {
public:
    [[nodiscard]] Nav3DReplanResult repair(
        const Volume& volume, const Path& currentPath, Vec3 currentPosition,
        Vec3 goal, const QueryOptions& queryOptions = {},
        const Nav3DReplanSettings& settings = {}) const;
};

} // namespace beyond_the_stars

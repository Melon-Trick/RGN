#pragma once

#include <BeyondTheStars/Nav3D/Pathfinding/Core/Nav3DPath.h>

namespace beyond_the_stars {

void shortcut(Path& path, const Volume& volume, float agentRadius = 0.0F);
void smooth(Path& path, const Volume& volume, std::uint32_t subdivisions,
            float agentRadius = 0.0F);

} // namespace beyond_the_stars

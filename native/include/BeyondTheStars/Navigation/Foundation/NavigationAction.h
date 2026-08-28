#pragma once

#include <cstdint>

namespace beyond_the_stars {

enum class NavAction : std::uint8_t {
    none,
    openDoor,
    climb,
    swim,
    enterVent,
    takeCover,
    jump,
    land,
    changeGravity,
    teleport,
    count,
};

} // namespace beyond_the_stars

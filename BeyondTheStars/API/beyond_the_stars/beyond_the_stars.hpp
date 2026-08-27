#pragma once

// Compatibility entry point; new code should include BeyondTheStars/Nav3D/Nav3D.h.
#include <BeyondTheStars/Nav3D/Nav3D.h>
#include <beyond_the_stars/navigation.hpp>

#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
#include <beyond_the_stars/avoidance.hpp>
#endif

#if defined(BEYONDTHESTARS_HAS_GROUND)
#include <beyond_the_stars/ground.hpp>
#endif

#include <beyond_the_stars/motion/avoidance/reciprocal/physical_modes.h>

#include <plane.h>
#include <vector3.h>
namespace beyond_the_stars::avoidance_detail {
Plane reciprocalBrakingPlane(const ReciprocalPair& pair){
    const float distance=abs(pair.relativePosition);
    if(!(distance>pair.combinedRadius))return orcaMotionPlane(pair);
    Plane plane;
    plane.normal=-pair.relativePosition/distance;
    const float minimum=-(distance-pair.combinedRadius)/pair.timeHorizon;
    const float correction=pair.responsibility*(minimum-plane.normal*pair.relativeVelocity);
    plane.point=pair.velocity+correction*plane.normal;
    return plane;
}
} // namespace beyond_the_stars::avoidance_detail

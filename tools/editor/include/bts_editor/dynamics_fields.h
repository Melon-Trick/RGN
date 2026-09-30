#pragma once
#include <bts_editor/actors/dynamics.h>
namespace bts_editor {
template <class T, class Visit>
void visitVehicle(T& value, Visit visit) {
#define FIELD(member, label) visit(#member, label, value.member)
    FIELD(mass, "Masse (kg)");
    FIELD(wheelBase, "Empattement (m)");
    FIELD(trackWidth, "Voie (m)");
    FIELD(centerOfMassHeight, "Centre de masse (m)");
    FIELD(wheelRadius, "Rayon roue (m)");
    FIELD(maximumEngineForce, "Force moteur (N)");
    FIELD(maximumBrakeForce, "Freinage (N)");
    FIELD(aerodynamicDrag, "Trainee");
    FIELD(rollingResistance, "Resistance roulement (N)");
    FIELD(maximumSteeringRadians, "Braquage (rad)");
    FIELD(finalDriveRatio, "Rapport final");
    FIELD(idleEngineSpeed, "Ralenti (rad/s)");
    FIELD(redlineEngineSpeed, "Regime maximal (rad/s)");
    FIELD(gearRatios, "Rapports de boite");
#undef FIELD
}
template <class T, class Visit>
void visitSixDof(T& value, Visit visit) {
#define FIELD(member, label) visit(#member, label, value.member)
    FIELD(mass, "Masse (kg)");
    FIELD(inertia, "Inertie (kg m2)");
    FIELD(maximumThrust, "Poussee (N)");
    FIELD(maximumLift, "Portance commandee (N)");
    FIELD(wingArea, "Surface alaire (m2)");
    FIELD(liftCoefficient, "Coefficient portance");
    FIELD(dragCoefficient, "Coefficient trainee");
    FIELD(maximumControlTorque, "Couple (N m)");
    FIELD(stallSpeed, "Decrochage (m/s)");
    FIELD(gravityScale, "Facteur gravite");
#undef FIELD
}
template <class T, class Visit>
void visitEnvironment(T& value, Visit visit) {
#define FIELD(member, label) visit(#member, label, value.member)
    FIELD(gravity, "Gravite (m/s2)");
    FIELD(surfaceNormal, "Normale du support");
    FIELD(surfaceFriction, "Friction");
    FIELD(fluidDensity, "Densite fluide (kg/m3)");
    FIELD(grounded, "Au sol");
#undef FIELD
}
} // namespace bts_editor

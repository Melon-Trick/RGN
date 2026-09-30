#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>

#include <memory>
#include <stdexcept>

#include <bts_editor/actors/dynamics.h>

namespace bts_editor {
using namespace beyond_the_stars;
bool ActorDynamics::valid() const {
    NavigationTransform orientation;
    orientation.forward = forward;
    orientation.up = up;
    return kind >= DynamicsKind::kinematic && kind <= DynamicsKind::registered
           && (kind != DynamicsKind::registered || !modelName.empty()) && vehicle.valid()
           && sixDof.valid() && environment.valid() && orientation.valid() && driver.valid();
}
std::shared_ptr<const INavigationMotionModel>
resolveModel(const ActorDynamics& settings, const NavigationMotionModelRegistry& registered) {
    if (!settings.valid())
        throw std::invalid_argument("Configuration dynamique invalide");
    if (settings.kind == DynamicsKind::kinematic)
        return {};
    if (settings.kind == DynamicsKind::registered) {
        auto model = registered.resolve(NavigationMotionModelId::fromName(settings.modelName));
        if (!model || !model->valid())
            throw std::invalid_argument("Modele dynamique non enregistre");
        return model;
    }
    if (settings.kind == DynamicsKind::vehicle)
        return std::make_shared<GroundVehicleMotionModel>(settings.vehicle);
    return std::make_shared<SixDofMotionModel>(settings.sixDof);
}
} // namespace bts_editor

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "ground_scene.h"
#include <rgn/navigation/execution.h>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace rgn_tests {
namespace execution_capture_format {
inline constexpr auto header =
    "kind,case,model,sequence,time,x,y,z,x2,y2,z2,px,py,pz,pvx,pvy,pvz,nav_work,physics_work\n";
// state: x/y/z = actual position, x2/y2/z2 = actual velocity; p/pv are
// predicted position/velocity. floor/obstacle: first/second triplets = corners.
inline constexpr auto state = "state", floor = "floor", obstacle = "obstacle", origin = "origin";
}
// Explicit development-only writer. Fixed fixture catalogue, caller-owned path
// and byte cap, write/flush failures are fatal. Never used by kernel runtime.
class ExecutionCapture {
public:
    ExecutionCapture(const char* path, std::size_t maximumBytes) : maximumBytes_(maximumBytes) {
        output_.exceptions(std::ios::badbit | std::ios::failbit);
        output_.open(path, std::ios::trunc);
        write(execution_capture_format::header);
    }
    void geometry(const std::string& name, const GroundScene& scene) {
        row(execution_capture_format::origin, name, "", 0, 0, scene.origin, {}, {}, {}, 0, 0);
        for (const auto& p : scene.host.platforms)
            row(execution_capture_format::floor,
                name,
                "",
                0,
                0,
                {p.x0, scene.host.physics.shape.envelope().minimum().y, p.z0},
                {p.x1, scene.host.physics.shape.envelope().minimum().y, p.z1},
                {},
                {},
                0,
                0);
        for (const auto& box : scene.host.physics.obstacles)
            row(execution_capture_format::obstacle,
                name,
                "",
                0,
                0,
                box.minimum(),
                box.maximum(),
                {},
                {},
                0,
                0);
    }
    void state(const std::string& name,
               const MovementCommand& command,
               const MovementObservation& actual,
               const MovementSample& predicted,
               std::string_view model,
               std::uint64_t nav,
               std::uint64_t physics) {
        row(execution_capture_format::state,
            name,
            model,
            command.sequence(),
            actual.time,
            actual.state.position,
            actual.state.velocity,
            predicted.position,
            predicted.velocity,
            nav,
            physics);
    }
    void close() {
        output_.flush();
        output_.close();
    }

private:
    void write(const std::string& value) {
        sceneRequire(value.size() <= maximumBytes_ - used_, "capture byte limit");
        output_ << value;
        used_ += value.size();
    }
    void row(std::string_view kind,
             const std::string& name,
             std::string_view model,
             std::uint64_t sequence,
             double time,
             Vec3 a,
             Vec3 b,
             Vec3 p,
             Vec3 v,
             std::uint64_t nav,
             std::uint64_t physics) {
        sceneRequire(name.find_first_of(",\n\r\"") == std::string::npos
                         && model.find_first_of(",\n\r\"") == std::string_view::npos,
                     "fixture capture label");
        std::ostringstream out;
        out << std::setprecision(17) << kind << ',' << name << ',' << model << ',' << sequence
            << ',' << time;
        for (auto value : {a.x, a.y, a.z, b.x, b.y, b.z, p.x, p.y, p.z, v.x, v.y, v.z})
            out << ',' << value;
        out << ',' << nav << ',' << physics << '\n';
        write(out.str());
    }
    std::ofstream output_;
    std::size_t maximumBytes_, used_{};
};
inline std::string_view movementLabel(const GroundScene& scene, const MovementModel& model) {
    const std::array names{demo::keys::walk, demo::keys::jump, demo::keys::dash};
    for (std::size_t i = 0; i < scene.choices.size(); ++i)
        if (scene.choices[i].model.get() == &model)
            return names[i];
    throw std::runtime_error("unknown fixture model label");
}
} // namespace rgn_tests

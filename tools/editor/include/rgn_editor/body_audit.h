#pragma once
#include <memory>
#include <optional>
#include <span>

#include <rgn_editor/actors/definition.h>

namespace rgn_editor {
using rgn::Triangle;
struct BodyContact {
    Vec3 position{};
    float penetration{}, fraction{};
    Vec3 normal{};
};
// Collision queries against source geometry, independent of the navigation mesh.
// These are swept rigid shapes, not a gravity/contact-response simulation.
// Actor shapes follow actorCollisionShape: only known BodyKind identities, with
// finite strictly positive dimensions. Invalid identities/dimensions throw;
// they never select another primitive implicitly. Feet anchors are world-space.
// Anchors and derived centres/displacements must remain finite in binary32,
// as must the swept displacement norm. Invalid/unrepresentable queries throw
// before collision dispatch; they never certify an empty collision result.
class BodyAudit {
public:
    explicit BodyAudit(std::span<const Triangle> geometry);
    ~BodyAudit();
    BodyAudit(const BodyAudit&) = delete;
    BodyAudit& operator=(const BodyAudit&) = delete;
    BodyAudit(BodyAudit&&) = delete;
    BodyAudit& operator=(BodyAudit&&) = delete;
    [[nodiscard]] std::optional<BodyContact>
    terrain(const ActorDefinition& actor, Vec3 from, Vec3 to) const;
    [[nodiscard]] static std::optional<BodyContact> actors(const ActorDefinition& first,
                                                           Vec3 firstFrom,
                                                           Vec3 firstTo,
                                                           const ActorDefinition& second,
                                                           Vec3 secondFrom,
                                                           Vec3 secondTo);
    // Immutable Jolt query mesh, local collectors and shapes; shared ownership can be
    // read from workers while its owner pins remain alive. Finish jobs before global teardown.
    [[nodiscard]] bool concurrentQueries() const noexcept {
        return true;
    }
    // Explicit contact tolerance, unrelated to Recast's cell size/height.
    static constexpr float penetrationTolerance = .001F;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};
} // namespace rgn_editor

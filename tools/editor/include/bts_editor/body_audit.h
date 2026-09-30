#pragma once
#include <memory>
#include <optional>
#include <span>

#include <bts_editor/actors/definition.h>

namespace bts_editor {
using beyond_the_stars::Triangle;
struct BodyContact {
    Vec3 position{};
    float penetration{}, fraction{};
    Vec3 normal{};
};
// Collision queries against source geometry, independent of the navigation mesh.
// These are swept rigid shapes, not a gravity/contact-response simulation.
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
} // namespace bts_editor

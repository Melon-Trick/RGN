#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

namespace rgn::test_lab::test::ground {
enum class GroundStepKind {
    tracking,
    sequence
};

// A proposed center sweep from an already captured/prepared source. References
// last only for admit(); target/time/interval come from that SAME prediction.
// This is not a terrain/dynamics certificate, publication or physics command.
struct GroundStepAdmissionRequest {
    const PhysicsState& source;
    Vec3 target;
    float time, interval;
    GroundStepKind kind;
};

// Extra coordination gate, borrowed synchronously from journey composition.
// It may inspect the proposed sweep and retain owned decision/diagnostic values;
// no request reference, World, cursor or execution authority may escape. The
// caller serializes source/coordination mutations through application. No
// reentry, implicit retry, permission renewal or work refund on refusal/throw.
// A false result is terminal for this proposal; its owning implementation keeps
// the original typed cause. Passing it grants ONLY this additional check, never
// source validity, host permission or external physical success. Both tracking
// and sequence owners still validate and acknowledge their sole actual apply.
// O(1) own forwarding/borrow; query, diagnostic allocation and reclamation costs
// belong to implementations. No speculative rollout or CPU gain added here.
class IGroundStepAdmission {
public:
    IGroundStepAdmission() = default;
    virtual ~IGroundStepAdmission() = default;
    IGroundStepAdmission(const IGroundStepAdmission&) = delete;
    IGroundStepAdmission& operator=(const IGroundStepAdmission&) = delete;
    IGroundStepAdmission(IGroundStepAdmission&&) = delete;
    IGroundStepAdmission& operator=(IGroundStepAdmission&&) = delete;
    [[nodiscard]] virtual bool admit(const GroundStepAdmissionRequest&) const = 0;
};

// Historical uncoordinated fixtures explicitly omit this extra check. Null is
// not a reservation certificate or physics permission, and creates no owner.
[[nodiscard]] inline bool admitGroundStep(const IGroundStepAdmission* admission,
                                          const GroundStepAdmissionRequest& candidate) {
    return !admission || admission->admit(candidate);
}
} // namespace rgn::test_lab::test::ground

#pragma once
#include <rgn/planning/core/navigation_path.h>

#include <cassert>
#include <span>
#include <utility>

namespace rgn::trajectory_detail {
/// Synchronous selection between two existing, exclusively owned fitting buffers.
/// Equal-sized, disjoint positions/private-workspace spans remain stable throughout
/// this object's lifetime. Factors may change during ordinary repair, then remain
/// stable. The workspace contains the original proposal, never the authored Path.
/// Only after repairs close may selection exchange those private positions. Other
/// PathPoint metadata and factors are never mutated. The caller retains all buffers,
/// source/execution guards, certification and publication; no callback is invoked.
class CurveCertificationCandidates final {
    enum class Selection {
        ordinary,
        original,
        repaired
    };
    std::span<Vec3> positions_;
    std::span<const float> factors_;
    std::span<PathPoint> alternate_;
    Selection selection_{Selection::ordinary};
    bool hasRepaired_{};

public:
    CurveCertificationCandidates(std::span<Vec3> positions,
                                 std::span<const float> factors,
                                 std::span<PathPoint> privateWorkspace) noexcept
        : positions_(positions), factors_(factors), alternate_(privateWorkspace) {
        assert(positions_.size() == factors_.size() && positions_.size() == alternate_.size());
    }
    CurveCertificationCandidates(const CurveCertificationCandidates&) = delete;
    CurveCertificationCandidates& operator=(const CurveCertificationCandidates&) = delete;
    CurveCertificationCandidates(CurveCertificationCandidates&&) = delete;
    CurveCertificationCandidates& operator=(CurveCertificationCandidates&&) = delete;
    ~CurveCertificationCandidates() = default;
    [[nodiscard]] bool refining() const noexcept {
        return selection_ != Selection::ordinary;
    }
    [[nodiscard]] float tangentFactor(std::size_t index) const noexcept {
        return selection_ == Selection::original ? 1.0F : factors_[index];
    }
    void selectOriginal() noexcept {
        assert(selection_ == Selection::ordinary);
        // N knots: O(N) comparisons/exchanges, O(1) added storage, no allocation,
        // admission, reclamation or callback. The existing O(N) private proposal
        // workspace becomes the repaired position buffer; original tangent factors
        // are the multiplicative identity and repaired factors stay untouched.
        // This replaces an O(N) admitted snapshot with borrowed views, preserving
        // previously sufficient memory caps. Authored source data and metadata do
        // not participate. Geometry, tangent computation, publication and teardown
        // retain their own costs. No CPU speedup is claimed; retained evidence:
        // test/benchmarks/reports/curve-repaired-certificate-20261020/README.md.
        for (std::size_t index = 0; index < positions_.size(); ++index) {
            hasRepaired_ |=
                positions_[index] != alternate_[index].position || factors_[index] != 1.0F;
            std::swap(positions_[index], alternate_[index].position);
        }
        selection_ = Selection::original;
    }
    [[nodiscard]] bool selectRepaired() noexcept {
        // O(N) exchanges, O(1) added storage and no foreign work. Advance once:
        // neither an identical candidate nor this repaired state may be rearmed.
        if (selection_ != Selection::original || !hasRepaired_)
            return false;
        for (std::size_t index = 0; index < positions_.size(); ++index)
            std::swap(positions_[index], alternate_[index].position);
        selection_ = Selection::repaired;
        return true;
    }
};
} // namespace rgn::trajectory_detail

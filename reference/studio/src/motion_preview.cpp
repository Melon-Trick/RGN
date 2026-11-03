#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include <rgn_editor/motion_preview.h>

#include "rgn/motion/trajectory/motion_plan.h"
#include "rgn/navigation/foundation/navigation_types.h"

namespace rgn_editor {
std::size_t MotionPreview::bytes() const {
    // Count the allocated vector headers here; their point payloads are added below.
    std::size_t result =
        sizeof(MotionPreview)
        + spans.capacity() * sizeof(spans.front()); // NOLINT(bugprone-sizeof-container)
    for (const auto& span : spans)
        result += span.capacity() * sizeof(rgn::Vec3);
    return result;
}
std::shared_ptr<const MotionPreview> captureMotionPreview(const rgn::MotionPlan* plan) {
    if (!plan)
        return {};
    auto preview = std::make_shared<MotionPreview>();
    std::size_t remaining = 16'384;
    for (std::size_t i = 0; i < plan->segmentCount(); ++i) {
        const auto segment = plan->segment(i);
        const auto* curve = segment ? segment->trajectory() : nullptr;
        if (!curve)
            continue;
        const auto count = std::min(remaining, std::max<std::size_t>(2, curve->sampleCount()));
        if (count < 2) {
            preview->truncated = true;
            break;
        }
        preview->truncated |= count < curve->sampleCount();
        auto& positions = preview->spans.emplace_back();
        positions.reserve(count);
        const float spacing = curve->length() / static_cast<float>(count - 1);
        preview->length += curve->length();
        float previous = 0;
        for (std::size_t j = 0; j < count; ++j) {
            const auto sample =
                curve->sampleNormalized(static_cast<float>(j) / static_cast<float>(count - 1));
            if (!sample) {
                preview->truncated = true;
                break;
            }
            positions.push_back(sample->position);
            preview->maximumCurvature = std::max(preview->maximumCurvature, sample->curvature);
            if (j > 0)
                preview->bendingEnergy +=
                    .5F * spacing * (previous * previous + sample->curvature * sample->curvature);
            previous = sample->curvature;
        }
        remaining -= count;
    }
    return preview;
}
namespace {
struct HeldPreview {
    rgn::RetainedMemoryBudget::Reservation storage;
    std::shared_ptr<const MotionPreview> value;
};
} // namespace
std::shared_ptr<const MotionPreview>
captureMotionPreview(const rgn::MotionPlan* source,
                     const std::shared_ptr<rgn::RetainedMemoryBudget>& budget) {
    using rgn::Vec3;
    using rgn::foundation_detail::MemoryBudgetExceeded;
    using rgn::foundation_detail::SharedBudgetAllocator;
    if (!source)
        return {};
    if (!budget)
        throw std::invalid_argument("preview admission requires a ledger");
    const auto& plan = *source;
    std::size_t bytes = sizeof(MotionPreview);
    const auto add = [&](std::size_t count, std::size_t size) {
        if (count > (std::numeric_limits<std::size_t>::max() - bytes) / size)
            throw MemoryBudgetExceeded{};
        bytes += count * size;
    };
    bool curved{};
    for (std::size_t i = 0; i < plan.segmentCount(); ++i) {
        const auto segment = plan.segment(i);
        const auto* curve = segment ? segment->trajectory() : nullptr;
        if (!curve)
            continue;
        curved = true;
        add(1, sizeof(std::vector<Vec3>));
        add(std::max<std::size_t>(2, curve->sampleCount()), sizeof(Vec3));
    }
    // Capture curves through the existing native-plan consumer; no second smoother.
    // Reserve header growth conservatively: std::vector's allocation is implementation
    // dependent, so create the guide's single span directly for a discrete plan and
    // require a single retained segment for a curved plan (the construction contract).
    if (curved && plan.segmentCount() != 1)
        throw std::invalid_argument("guidance preview requires one retained segment");
    if (!curved) {
        add(1, sizeof(std::vector<Vec3>));
        add(plan.path().points.size(), sizeof(Vec3));
    }
    auto lease = budget->tryReserve(bytes);
    if (!lease)
        throw MemoryBudgetExceeded{};
    auto held = std::allocate_shared<HeldPreview>(SharedBudgetAllocator<HeldPreview>(budget.get()));
    held->storage = std::move(*lease);
    if (curved) {
        held->value = captureMotionPreview(&plan);
    } else {
        auto view = std::make_shared<MotionPreview>();
        auto& span = view->spans.emplace_back();
        span.reserve(plan.path().points.size());
        for (const auto& point : plan.path().points)
            span.push_back(point.position);
        held->value = std::move(view);
    }
    // O(P) sampling/copying and admitted O(P) payload, P native preview points.
    // The alias shares one lease until UI/timeline releases the last preview; it
    // retains neither source plan nor support. Allocator metadata/small make_shared
    // control block are excluded, as for the legacy preview facade; no RSS bound.
    const auto* value = held->value.get();
    return {std::move(held), value};
}
} // namespace rgn_editor

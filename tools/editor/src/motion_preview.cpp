#include <algorithm>
#include <cstddef>
#include <memory>

#include <bts_editor/motion_preview.h>

#include "beyond_the_stars/motion/trajectory/motion_plan.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace bts_editor {
std::size_t MotionPreview::bytes() const {
    // Count the allocated vector headers here; their point payloads are added below.
    std::size_t result =
        sizeof(MotionPreview)
        + spans.capacity() * sizeof(spans.front()); // NOLINT(bugprone-sizeof-container)
    for (const auto& span : spans)
        result += span.capacity() * sizeof(beyond_the_stars::Vec3);
    return result;
}
std::shared_ptr<const MotionPreview>
captureMotionPreview(const beyond_the_stars::MotionPlan* plan) {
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
} // namespace bts_editor

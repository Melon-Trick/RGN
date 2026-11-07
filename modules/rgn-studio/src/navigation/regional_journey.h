// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "journey.h"
#include "scene/regional_recovery.h"

namespace rgn::studio {
// Fixed development scene. The normal physical host owns all effects and the
// same regional builder is used before and after the observed interruption.
class RegionalJourney final : public JourneyControl {
public:
    RegionalJourney(const PreviewScene&,
                    RegionalRecoverySettings,
                    double impulse,
                    std::pmr::memory_resource&);
    ~RegionalJourney();
    void frame(double elapsed);
    bool finished() const noexcept;
    bool request(JourneyAction) noexcept override;
    bool requestEdit(const PreviewDefinition&, const JourneySettings&) override {
        return false;
    }
    EditReport editReport() const noexcept override;
    const JourneySettings& settings() const noexcept override;
    const NavigationConfiguration& configuration() const noexcept override;
    JourneyReport report() const noexcept override;
    JourneyView view() const noexcept override;

private:
    struct Attempt;
    std::unique_ptr<Attempt> attempt_;
};
}

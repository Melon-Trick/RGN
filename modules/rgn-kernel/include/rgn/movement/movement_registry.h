// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace rgn {
namespace movementModels {
inline constexpr std::string_view walk="rgn.walk",jump="rgn.jump",dash="rgn.dash",flight="rgn.flight";
}
// Configured models belong to the profile/composition. Starts empty: no hidden
// behavior defaults. Resolve models before expansion, retain them across queries.
// Registration/lookup are externally serialized; keys are never replaced.
class MovementRegistry {
public:
    bool add(std::string key,std::shared_ptr<const MovementModel> model);
    std::shared_ptr<const MovementModel> find(std::string_view key) const noexcept;
private:
    // Standard transparent ordered lookup needs no temporary key allocation.
    // For N keys of length K: O(K log N) comparisons, O(sum K+N) retained map
    // storage, excluding model/control/allocator costs. Not an optimization claim.
    std::map<std::string,std::shared_ptr<const MovementModel>,std::less<>> models_;
};
} // namespace rgn

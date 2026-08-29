#pragma once

#include <beyond_the_stars/navigation/runtime/motion/navigation_motion_model.h>

#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

class NavigationMotionModelRegistry final {
public:
    NavigationMotionModelRegistry();
    ~NavigationMotionModelRegistry();
    NavigationMotionModelRegistry(NavigationMotionModelRegistry&&) noexcept;
    NavigationMotionModelRegistry& operator=(NavigationMotionModelRegistry&&) noexcept;
    NavigationMotionModelRegistry(const NavigationMotionModelRegistry&) = delete;
    NavigationMotionModelRegistry& operator=(const NavigationMotionModelRegistry&) = delete;

    bool registerModel(NavigationMotionModelId id,
                       std::shared_ptr<const INavigationMotionModel> model);
    bool unregisterModel(NavigationMotionModelId id);
    [[nodiscard]] std::shared_ptr<const INavigationMotionModel> resolve(
        NavigationMotionModelId id) const;
    [[nodiscard]] std::vector<NavigationMotionModelId> ids() const;
    void clear();

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars

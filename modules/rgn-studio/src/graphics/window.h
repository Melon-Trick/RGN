// Original RGN code; see modules/LICENSE.
#pragma once
#include "application/settings.h"
#include "application/view.h"
#include <functional>

namespace rgn::studio {
// Synchronous desktop owner (Windows/Linux). Borrows settings/view until return;
// initializes and destroys GUI/graphics once on the calling window thread.
// No persistent output except an explicit capture destination in Settings.
// terminal observes the final state once during cleanup, before GPU teardown;
// it is borrowed for the call and must not actuate or reenter this owner.
[[nodiscard]] int runDesktop(const Settings& settings,
                             IStudioView& view,
                             const std::function<void(double)>& update,
                             const std::function<void()>& terminal);
[[nodiscard]] bool captureFrame(const Settings& settings, std::string& error);
} // namespace rgn::studio

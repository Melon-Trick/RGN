// Original RGN code; see modules/LICENSE.
#pragma once
#include <cstdint>
#include "settings.h"
#include "navigation/journey.h"

namespace rgn::studio {
struct Frame {
    int width;
    int height;
    std::uint64_t index;
    double elapsedSeconds;
};
enum class ViewCommand {
    none,
    close
};
// Draw only inside the owner's active GUI frame, on its window thread. Frame
// data is borrowed for this call. Commands request effects; the window owner
// applies them. No navigation state or execution authority is held by a view.
class IStudioView {
public:
    virtual ~IStudioView() = default;
    virtual void initializeGraphics() = 0;
    virtual void releaseGraphics() noexcept = 0;
    virtual ViewCommand draw(const Frame& frame) = 0;
};
class Workspace final : public IStudioView {
public:
    Workspace(const Settings& settings, const PreviewScene& scene, IJourneyControl& journey)
        : settings_(settings), scene_(scene), camera_(settings.camera), journey_(journey),
          draft_(scene.definition()), draftSettings_(journey.settings()),
          draftRevision_(scene.revision()) {}
    void initializeGraphics() override;
    void releaseGraphics() noexcept override;
    ViewCommand draw(const Frame& frame) override;

private:
    const Settings& settings_;
    const PreviewScene& scene_;
    Camera camera_;
    IJourneyControl& journey_;
    std::unique_ptr<IViewportRenderer> renderer_;
    bool layoutInitialized_{};
    bool framed_{}, showGround_{true};
    PreviewDefinition draft_;
    JourneySettings draftSettings_;
    SourceRevision draftRevision_;
    bool invalidBox_{};
};
} // namespace rgn::studio

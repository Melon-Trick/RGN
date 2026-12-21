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
class StudioView {
public:
    virtual ~StudioView() = default;
    virtual void initializeGraphics() = 0;
    virtual void releaseGraphics() noexcept = 0;
    virtual ViewCommand draw(const Frame& frame) = 0;
};
const char* commandName(MovementCommandKind) noexcept;
const char* receiptName(ExecutionReceiptStatus) noexcept;
class Workspace final : public StudioView {
public:
    Workspace(const Settings& settings, const PreviewScene& scene, JourneyControl& journey)
        : settings_(settings), scene_(scene), camera_(settings.camera), journey_(journey),
          draft_(scene.definition()), draftSettings_(journey.settings()),
          draftRevision_(scene.revision()), freeLook_{settings.camera.yaw, settings.camera.pitch},
          playerLook_(freeLook_), playerView_(settings.playerView) {}
    void initializeGraphics() override;
    void releaseGraphics() noexcept override;
    ViewCommand draw(const Frame& frame) override;

private:
    void drawInspection(const JourneyReport&);
    std::size_t selectedPhase_{}, selectedEdge_{};
    std::optional<SegmentReplay> reference_;
    std::optional<SourceRevision> referenceAttempt_;
    bool referenceFailed_{};
    void drawDestinations(const JourneyReport&);
    const Settings& settings_;
    const PreviewScene& scene_;
    Camera camera_;
    JourneyControl& journey_;
    std::unique_ptr<ViewportRenderer> renderer_;
    bool layoutInitialized_{};
    bool framed_{}, showGround_{true};
    PreviewDefinition draft_;
    JourneySettings draftSettings_;
    SourceRevision draftRevision_;
    std::optional<SourceRevision> destinationDraftRevision_;
    JourneyDestinations destinationDraft_{};
    bool invalidBox_{};
    GazeAngles freeLook_, playerLook_;
    bool playerView_{};
};
} // namespace rgn::studio

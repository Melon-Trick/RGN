// Original RGN code; see modules/LICENSE.
#pragma once
#include <cstdint>

namespace rgn::studio {
struct Frame {
    int width;
    int height;
    std::uint64_t index;
    double elapsedSeconds;
};
enum class ViewCommand { none, close };
// Draw only inside the owner's active GUI frame, on its window thread. Frame
// data is borrowed for this call. Commands request effects; the window owner
// applies them. No navigation state or execution authority is held by a view.
class IStudioView {
public:
    virtual ~IStudioView() = default;
    virtual ViewCommand draw(const Frame& frame) = 0;
};
class Workspace final : public IStudioView {
public:
    explicit Workspace(float inspectorShare) : inspectorShare_(inspectorShare) {}
    ViewCommand draw(const Frame& frame) override;
private:
    float inspectorShare_;
    bool layoutInitialized_{};
};
} // namespace rgn::studio

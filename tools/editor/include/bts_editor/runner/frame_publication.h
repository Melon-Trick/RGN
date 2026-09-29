#pragma once
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace bts_editor {
struct ActorState;
/// Visible terminal metadata staged by command preparation. The controller/plan
/// remains private live analysis; no action session or motion model is copied.
struct ActorFramePublication {
    std::size_t targetIndex{}, completedLegs{}, completedCycles{}, previousActions{};
    float waitRemaining{};
    bool runnable{}, arrived{}, parked{};
    std::string status;
    void capture(const ActorState&);
    void exchange(ActorState&) noexcept;
};
/// Temporarily exposes the last committed terminal state during an asynchronous
/// frame. Exchange/resume cannot allocate; storage is reused between frames.
class FramePublication final {
public:
    void capture(std::span<const ActorState>);
    void suspend(std::span<ActorState>) noexcept;
    void resume(std::span<ActorState>) noexcept;

private:
    std::vector<ActorFramePublication> actors_;
    bool suspended_{};
};
} // namespace bts_editor

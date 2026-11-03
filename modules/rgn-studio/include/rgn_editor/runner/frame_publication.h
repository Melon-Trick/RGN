#pragma once
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace rgn_editor {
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
/// Caller-owned terminal metadata preparation for a complete actor frame.
/// Publish/exchange/resume cannot allocate; storage is reused between frames.
/// Prepared views borrow until capture or publication. The owner serializes all
/// access and publishes only after the shared motion transaction succeeds.
/// Asynchronous suspension still exposes the last committed terminal state.
class FramePublication final {
public:
    void capture(std::span<const ActorState>);
    [[nodiscard]] std::span<ActorFramePublication> prepared() noexcept;
    void publish(std::span<ActorState>) noexcept;
    void suspend(std::span<ActorState>) noexcept;
    void resume(std::span<ActorState>) noexcept;

private:
    std::vector<ActorFramePublication> actors_;
    enum class State {
        empty,
        prepared,
        suspended
    };
    State state_{State::empty};
};
} // namespace rgn_editor

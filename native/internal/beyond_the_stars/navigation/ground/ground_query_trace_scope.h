#pragma once

namespace beyond_the_stars::ground::detail {

/// Temporarily disables provider-local query traces for a composed query that owns its diagnostics.
class GroundQueryTraceSuppression final {
public:
    GroundQueryTraceSuppression() noexcept;
    GroundQueryTraceSuppression(const GroundQueryTraceSuppression&) = delete;
    GroundQueryTraceSuppression& operator=(const GroundQueryTraceSuppression&) = delete;
    GroundQueryTraceSuppression(GroundQueryTraceSuppression&&) = delete;
    GroundQueryTraceSuppression& operator=(GroundQueryTraceSuppression&&) = delete;
    ~GroundQueryTraceSuppression();

private:
    bool previous_{};
};

[[nodiscard]] bool groundQueryTraceCollectionEnabled() noexcept;

} // namespace beyond_the_stars::ground::detail

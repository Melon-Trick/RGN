// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/neighborhood.h>
#include <algorithm>
#include <vector>

namespace rgn::studio::simulation {
enum class NeighborSample {
    forecast,
    observed
};

struct ExternalNeighborBounds {
    SourceRevision revision;
    double validUntil, maximumSpeed;
    friend bool operator==(const ExternalNeighborBounds&, const ExternalNeighborBounds&) = default;
};

struct ExternalNeighborCapture {
    NeighborStatus status;
    SourceRevision frame{};
    std::optional<Aabb> coverage{};
};

// Borrowed only during capture. A declined offer invalidates the whole sample.
class ExternalNeighborSink {
public:
    ExternalNeighborSink(std::pmr::vector<NeighborObservation>& output, std::size_t limit) noexcept
        : output_(output), remaining_(limit) {}
    ExternalNeighborSink(const ExternalNeighborSink&) = delete;
    ExternalNeighborSink& operator=(const ExternalNeighborSink&) = delete;
    std::size_t remaining() const noexcept {
        return remaining_;
    }
    bool overflowed() const noexcept {
        return overflowed_;
    }
    [[nodiscard]] bool offer(const NeighborObservation& actor) {
        if (!remaining_) {
            overflowed_ = true;
            return false;
        }
        if (output_.size() == output_.capacity()) {
            // Bounded geometric growth for G controlled and E external rows.
            // Amortized O(1) insertion, O(G+E) storage and O(G+E) copy at growth.
            // The configured actor limit bounds the requested capacity.
            const auto size = output_.size();
            output_.reserve(size + std::min(std::max(size, std::size_t{1}), remaining_));
        }
        output_.push_back(actor);
        --remaining_;
        return true;
    }

private:
    std::pmr::vector<NeighborObservation>& output_;
    std::size_t remaining_;
    bool overflowed_{};
};

// Owner-thread input, borrowed by the consumer. The host promises the configured
// displacement limits through bounds.validUntil. Observation availability and
// that promise are independent. Capture is read-only and cannot actuate or
// reenter the consumer. It offers external records at time, with
// complete coverage on success. Forecast records are provisional planning input.
class ExternalNeighborFeed {
public:
    virtual ~ExternalNeighborFeed() = default;
    virtual std::optional<ExternalNeighborBounds> bounds() const noexcept = 0;
    virtual ExternalNeighborCapture
    capture(double time, NeighborSample, ExternalNeighborSink&, WorkContext&) const = 0;
};
}

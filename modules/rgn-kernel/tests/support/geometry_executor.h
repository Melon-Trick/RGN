// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/regional_geometry_streaming.h>

namespace rgn_tests {
// The test drives worker completions explicitly between owner frames.
struct FixtureGeometryExecutor final : rgn::RegionalGeometryExecutor {
    explicit FixtureGeometryExecutor(std::size_t capacity) {
        queued.reserve(capacity);
        completed.reserve(capacity);
    }

    std::unique_ptr<rgn::RegionalGeometryTask>
    submit(std::unique_ptr<rgn::RegionalGeometryTask> task) noexcept override {
        if (reject || queued.size() == queued.capacity())
            return task;
        queued.push_back(std::move(task));
        return {};
    }

    std::unique_ptr<rgn::RegionalGeometryTask> poll() noexcept override {
        if (completed.empty())
            return {};
        auto task = std::move(completed.back());
        completed.pop_back();
        return task;
    }

    void stop() noexcept override {
        queued.clear();
        completed.clear();
        ++stops;
    }

    void finish(std::size_t index) {
        auto task = std::move(queued.at(index));
        queued.erase(queued.begin() + static_cast<std::ptrdiff_t>(index));
        task->run();
        completed.push_back(std::move(task));
    }

    std::vector<std::unique_ptr<rgn::RegionalGeometryTask>> queued, completed;
    bool reject{};
    std::size_t stops{};
};
} // namespace rgn_tests

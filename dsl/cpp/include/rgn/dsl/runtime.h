// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/dsl/navigation/trip.h>
#include <atomic>
#include <thread>

namespace rgn::dsl {
// One stable address per mission owner. The application keeps this object,
// the startup grant and the driver alive until settlement and lease release.
class LocalHost {
public:
    LocalHost(std::uint64_t owner,
              MovementBody body,
              NavigationProfile profile,
              NavigationContext world,
              std::shared_ptr<RobotHost> sensors,
              MovementCommandTarget& driver,
              RobotJourneyLimits limits,
              WorkContext& startup,
              MissionTime start) noexcept;
    LocalHost(const LocalHost&) = delete;
    LocalHost& operator=(const LocalHost&) = delete;
    [[nodiscard]] MovementBody body() const noexcept {
        return body_;
    }
    [[nodiscard]] Result<Trip> recover() noexcept;
    [[nodiscard]] AccessIssue access() const noexcept;

private:
    friend class RuntimeBuilder;
    friend class Travel;
    friend class Trip;
    std::uint64_t owner_;
    MovementBody body_;
    NavigationProfile profile_;
    NavigationContext world_;
    std::shared_ptr<RobotHost> sensors_;
    MovementCommandTarget& driver_;
    RobotJourneyLimits limits_;
    WorkContext& startup_;
    MissionTime start_;
    std::optional<RobotJourney> journey_;
    const std::thread::id thread_{std::this_thread::get_id()};
    std::atomic_bool leased_{};
    bool busy_{};
    bool settled_{};
};

class Robot {
public:
    [[nodiscard]] Travel travelTo(MissionValue destination) const noexcept {
        return Travel(host_, destination);
    }

private:
    friend class RobotBuilder;
    explicit Robot(LocalHost& host) noexcept : host_(host) {}
    LocalHost& host_;
};

class RobotBuilder {
public:
    [[nodiscard]] Result<Robot> build() const noexcept;

private:
    friend class Runtime;
    RobotBuilder(LocalHost& host, MovementBody body) noexcept : host_(host), body_(body) {}
    LocalHost& host_;
    MovementBody body_;
};

class Runtime {
public:
    [[nodiscard]] RobotBuilder robot(MovementBody body) const noexcept {
        return RobotBuilder(host_, body);
    }

private:
    friend class RuntimeBuilder;
    explicit Runtime(LocalHost& host) noexcept : host_(host) {}
    LocalHost& host_;
};

class RuntimeBuilder {
public:
    RuntimeBuilder& host(LocalHost& host) noexcept {
        host_ = &host;
        return *this;
    }
    [[nodiscard]] Result<Runtime> build() const noexcept;

private:
    LocalHost* host_{};
};
}

namespace rgn {
[[nodiscard]] inline dsl::RuntimeBuilder runtime() noexcept {
    return {};
}
}

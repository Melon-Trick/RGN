// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <numbers>
#include <string_view>
#include <thread>
namespace {
void require(bool value, const char* message) {
    if (!value) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}
RgnSteeringKey key(const char* value) {
    return {value, std::strlen(value)};
}
const RgnSteeringEpoch when{{1, 1}, 2};
const RgnSteeringFacingSettings facingSettings{2, 4, 100};
RgnSteeringInput input() {
    RgnSteeringInput result{};
    result.configuration = {5, 2};
    result.epoch = &when;
    result.interval = .25;
    result.maximumSpeed = 10;
    result.maximumAcceleration = 100;
    result.slowingRadius = 1;
    result.facing = &facingSettings;
    result.maximumTerms = 3;
    result.maximumKeyBytes = 64;
    result.work = 2048;
    return result;
}
RgnSteeringExtendedComposition observation() {
    RgnSteeringExtendedComposition result{};
    result.axes.target.position = {10, 0, 0};
    return result;
}
RgnSteeringRecipeInput setup(const RgnSteeringKey* linear) {
    RgnSteeringRecipeInput result{};
    result.linear = linear;
    result.maximumKeyBytes = 128;
    result.maximumBytes = 8192;
    result.work = 2048;
    return result;
}
struct Owner {
    RgnSteeringRecipe* handle{};
    RgnSteeringRecipeReport report{};
    explicit Owner(RgnSteeringRecipeInput settings) {
        require(rgnSteeringRecipeCreate(&settings, &handle, &report) == rgnReady && handle,
                "create recipe");
    }
    ~Owner() {
        require(rgnSteeringRecipeDestroy(handle) == rgnReady, "destroy live owner");
    }
};
void axes() {
    const auto seek = key("rgn.seek");
    Owner owner(setup(&seek));
    RgnSteeringRecipeInfo info{};
    require(rgnSteeringRecipeInspect(owner.handle, &info) == rgnReady
                && std::string_view(info.linear.data, info.linear.bytes) == "rgn.seek"
                && !info.radial.data && !info.drive.data && !info.normalVelocity,
            "inspect native choices");
    auto request = input();
    auto intent = observation();
    RgnSteeringExtendedReport actual{};
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &actual) == rgnReady,
            "supply linear");
    const auto& preference = actual.preference;
    require(preference.hasVelocity && preference.velocity.x == request.maximumSpeed
                && preference.velocity.y == 0 && preference.velocity.z == 0
                && preference.configuration.identity == request.configuration.identity
                && preference.configuration.revision == request.configuration.revision,
            "seek reaches the configured speed along the observed X axis");
}
void ownership() {
    char mutableKey[] = "rgn.seek";
    auto selected = key(mutableKey);
    Owner owner(setup(&selected));
    std::memset(mutableKey, 'x', sizeof(mutableKey) - 1);
    selected = {};
    RgnSteeringRecipeInfo info{};
    require(rgnSteeringRecipeInspect(owner.handle, &info) == rgnReady
                && std::string_view(info.linear.data, info.linear.bytes) == "rgn.seek",
            "copied key");
    std::thread other([&] {
        require(rgnSteeringRecipeInspect(owner.handle, &info) == rgnWrongThread
                    && !info.linear.data,
                "thread inspect");
        require(rgnSteeringRecipeDestroy(owner.handle) == rgnWrongThread, "thread destroy");
    });
    other.join();
    auto request = input();
    auto intent = observation();
    RgnSteeringExtendedReport output{};
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output) == rgnReady,
            "still alive");
}
void validity() {
    const auto seek = key("rgn.seek");
    Owner owner(setup(&seek));
    auto request = input();
    auto intent = observation();
    RgnSteeringExtendedReport output{};
    intent.linear = key("rgn.flee");
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output)
                    == rgnInvalid
                && !output.preference.hasVelocity,
            "conflict never overwritten");
    intent.linear = {nullptr, 1};
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output)
                == rgnInvalid,
            "malformed null");
    intent.linear = {"", 0};
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output)
                == rgnInvalid,
            "explicit empty");
    intent.linear = {};
    intent.axes.radial = seek;
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output)
                == rgnInvalid,
            "new axis forbidden");
    const auto unknown = key("unknown");
    auto settings = setup(&unknown);
    RgnSteeringRecipe* refused{};
    RgnSteeringRecipeReport report{};
    require(rgnSteeringRecipeCreate(&settings, &refused, &report) == rgnUnsupported && !refused
                && report.issue == rgnSteeringUnknownStrategy && !report.residentBytes,
            "unknown atomic");
    settings = setup(&seek);
    settings.radial = &seek;
    require(rgnSteeringRecipeCreate(&settings, &refused, &report) == rgnInvalid && !refused,
            "incompatible bases");
}
void resources() {
    const auto seek = key("rgn.seek");
    auto settings = setup(&seek);
    Owner baseline(settings);
    const auto exactWork = baseline.report.work;
    const auto exactBytes = baseline.report.peakBytes;
    require(exactWork > 1 && exactBytes > 0 && baseline.report.handleBytes > 0
                && baseline.report.quotaControlBytes > 0,
            "visible resources");
    settings.work = exactWork;
    settings.maximumBytes = exactBytes;
    Owner exact(settings);
    RgnSteeringRecipe* refused{};
    RgnSteeringRecipeReport report{};
    --settings.work;
    require(rgnSteeringRecipeCreate(&settings, &refused, &report) == rgnWorkLimit && !refused,
            "one setup credit less");
    ++settings.work;
    --settings.maximumBytes;
    require(rgnSteeringRecipeCreate(&settings, &refused, &report) == rgnMemoryLimit && !refused,
            "one byte less");
    auto request = input();
    auto intent = observation();
    RgnSteeringExtendedReport output{};
    require(rgnSteeringRecipeCompose(exact.handle, &request, &intent, nullptr, &output) == rgnReady,
            "compose baseline");
    request.work = output.preference.work;
    require(rgnSteeringRecipeCompose(exact.handle, &request, &intent, nullptr, &output) == rgnReady,
            "exact shared grant");
    --request.work;
    require(rgnSteeringRecipeCompose(exact.handle, &request, &intent, nullptr, &output)
                    == rgnWorkLimit
                && !output.preference.hasVelocity,
            "no grant growth");
    std::printf("setup work=%llu payload=%llu control=%llu handle=%llu\n",
                (unsigned long long)exactWork,
                (unsigned long long)exactBytes,
                (unsigned long long)baseline.report.quotaControlBytes,
                (unsigned long long)baseline.report.handleBytes);
}
void composition() {
    const auto driveKey = key("rgn.move-velocity"), faceKey = key("rgn.face-target");
    auto settings = setup(nullptr);
    settings.drive = &driveKey;
    settings.facing = &faceKey;
    Owner owner(settings);
    auto request = input();
    auto intent = observation();
    RgnSteeringFacingObservation observed{};
    observed.forward = {0, 0, 1};
    observed.epoch = when;
    RgnSteeringFacing facing{};
    facing.observed = &observed;
    RgnSteeringDrive drive{};
    drive.kind = rgnSteeringDriveVelocity;
    drive.value.velocity = {2, 0, 0};
    drive.epoch = when;
    intent.axes.facing = &facing;
    intent.drive = &drive;
    RgnSteeringExtendedReport output{};
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output) == rgnReady
                && output.preference.hasVelocity && output.preference.hasAngularVelocity,
            "nested absent keys");
    const auto& velocity = output.preference.velocity;
    const auto& turn = output.preference.angularVelocity;
    require(velocity.x == 2 && velocity.y == 0 && velocity.z == 0 && turn.x == 0 && turn.z == 0
                && std::abs(turn.y - std::numbers::pi / (2 * facingSettings.responseTime)) < 1e-11,
            "a quarter turn in the configured response time composes with the drive");
    observed.epoch.time -= .25;
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output) == rgnStale
                && output.preference.issue == rgnSteeringStaleFacing
                && !output.preference.hasVelocity,
            "no refresh");
    observed.epoch = when;
    intent.axes.facing = nullptr;
    require(rgnSteeringRecipeCompose(owner.handle, &request, &intent, nullptr, &output)
                == rgnMissingData,
            "missing block");
    const auto spring = key("rgn.spring");
    Owner springOwner(setup(&spring));
    auto springIntent = observation();
    RgnSteeringTargetMotion motion{};
    motion.frame = when.frame;
    motion.observation = {2, 1};
    motion.sampledAt = when.time;
    motion.validUntil = when.time + 1;
    springIntent.axes.target.motion = &motion;
    const RgnSteeringSpringSettings gains{4, 4, .5, nullptr};
    require(rgnSteeringRecipeCompose(springOwner.handle, &request, &springIntent, &gains, &output)
                    == rgnReady
                && output.preference.hasVelocity,
            "shared spring settings");
}
}
int main(int argc, char** argv) {
    require(argc == 2, "one category required");
    const std::string_view category = argv[1];
    if (category == "axes")
        axes();
    else if (category == "ownership")
        ownership();
    else if (category == "validity")
        validity();
    else if (category == "resources")
        resources();
    else if (category == "composition")
        composition();
    else
        require(false, "unknown category");
}

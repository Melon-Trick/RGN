// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "passage_streaming.h"
#include "passage_regions.h"
#include <rgn/planning/regional_geometry_streaming.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>

namespace rgn::studio::navigation_detail {
namespace {
using Status = SearchSourceStatus;
using Clock = std::chrono::steady_clock;

class SceneGeometry final : public RegionalGeometryBuilder {
public:
    SceneGeometry(const PreviewDefinition& definition, Aabb bounds, Vec3 origin)
        : definition_(definition), bounds_(bounds), origin_(origin) {}

    RegionalGeometryProduct build(const RegionalGeometryKey& key,
                                  RegionalGeometryReservation reservation,
                                  WorkBudget& work,
                                  std::pmr::memory_resource& memory) override {
        const auto required = key.domain == NavigationSourceDomain::ground
                                  ? RecastGroundBuilder::controlBytes()
                                  : SparseVolumeBuilder::controlBytes();
        if (required > reservation.maximumExternalBytes)
            return {Status::memoryLimit, {}};
        auto built = buildPassageGeometry(
            bounds_, definition_, index_, origin_, key.region, work, memory, nullptr);
        workUsed_.store(work.used(), std::memory_order_relaxed);
        return built;
    }

    std::uint64_t workUsed() const noexcept {
        return workUsed_.load(std::memory_order_relaxed);
    }

    void attachIndex(const BoxIndex& index) noexcept {
        index_ = &index;
    }

private:
    // The scenario retains its immutable scene until after its worker joins.
    const PreviewDefinition& definition_;
    const Aabb bounds_;
    const Vec3 origin_;
    const BoxIndex* index_{};
    std::atomic_uint64_t workUsed_{};
};

class SceneWorker final : public RegionalGeometryExecutor {
public:
    SceneWorker() : thread_([this] { run(); }) {}
    ~SceneWorker() override {
        stop();
    }

    // One in-flight stream task. Submit and poll take O(1) steps and storage
    // without allocation or waiting for the worker lock. Geometry work and
    // memory are charged by the native task outside this handoff.
    std::unique_ptr<RegionalGeometryTask>
    submit(std::unique_ptr<RegionalGeometryTask> task) noexcept override {
        std::unique_lock lock(mutex_, std::try_to_lock);
        if (!lock || closed_ || pending_ || completed_)
            return task;
        pending_ = std::move(task);
        wake_.notify_one();
        return {};
    }

    std::unique_ptr<RegionalGeometryTask> poll() noexcept override {
        std::unique_lock lock(mutex_, std::try_to_lock);
        return lock ? std::move(completed_) : nullptr;
    }

    void stop() noexcept override {
        {
            std::lock_guard lock(mutex_);
            closed_ = true;
        }
        wake_.notify_one();
        if (thread_.joinable())
            thread_.join();
        pending_.reset();
        completed_.reset();
    }

private:
    void run() {
        std::unique_lock lock(mutex_);
        for (;;) {
            wake_.wait(lock, [this] { return closed_ || pending_; });
            if (closed_)
                return;
            auto task = std::move(pending_);
            lock.unlock();
            task->run();
            lock.lock();
            completed_ = std::move(task);
        }
    }

    std::mutex mutex_;
    std::condition_variable wake_;
    std::unique_ptr<RegionalGeometryTask> pending_, completed_;
    bool closed_{};
    std::thread thread_;
};

std::shared_ptr<SceneGeometry> sceneGeometry(const PreviewScene& scene,
                                             const RegionalPassageSettings& settings,
                                             std::size_t tile) {
    const auto origin = settings.passageStride * static_cast<double>(tile);
    const auto bounds = Aabb::fromCorners(settings.regionBounds.minimum() + origin,
                                          settings.regionBounds.maximum() + origin);
    if (!bounds)
        throw std::invalid_argument("Invalid streamed passage bounds");
    return std::make_shared<SceneGeometry>(scene.definition(), *bounds, origin);
}
}

struct PassageStreaming::Run final : RegionalGeometryRevisionView {
    Run(const PreviewScene& scene,
        const RegionalPassageSettings& settings,
        std::size_t tile,
        SourceRevision physicalRevision,
        std::pmr::memory_resource& upstream)
        : key{scene.revision(),
              physicalRevision,
              scene.revision(),
              scene.definition().domain == SceneDomain::ground ? NavigationSourceDomain::ground
                                                               : NavigationSourceDomain::volume},
          frameWork(settings.streaming->frameWork),
          control(settings.streaming->controlBytes, upstream),
          builder(sceneGeometry(scene, settings, tile)),
          cache(
              std::make_shared<QuotaResource>(settings.streaming->cacheBytes, upstream), 1, *this),
          stream(
              cache,
              worker,
              builder,
              {1,
               1,
               0,
               {settings.maximumDetailBytes,
                key.domain == NavigationSourceDomain::ground ? RecastGroundBuilder::controlBytes()
                                                             : SparseVolumeBuilder::controlBytes()},
               settings.streaming->constructionWork},
              control) {}

    RegionalGeometryFreshness inspect(const RegionalGeometryKey& candidate,
                                      WorkBudget& work) noexcept override {
        if (!work.consume(1))
            return {Status::workLimit};
        return {candidate == key ? Status::ready : Status::stale};
    }

    const RegionalGeometryKey key;
    const std::uint64_t frameWork;
    QuotaResource control;
    std::shared_ptr<SceneGeometry> builder;
    RegionalGeometryCache cache;
    SceneWorker worker;
    RegionalGeometryStreaming stream;
    PassageStreamingReport report;
    std::size_t inFlight{};
    bool requested{};
};

PassageStreaming::PassageStreaming(const PreviewScene& scene,
                                   const RegionalPassageSettings& settings,
                                   std::size_t tile,
                                   SourceRevision physicalRevision,
                                   std::pmr::memory_resource& upstream)
    : run_(std::make_unique<Run>(scene, settings, tile, physicalRevision, upstream)) {}

PassageStreaming::~PassageStreaming() = default;

bool PassageStreaming::matches(SourceRevision revision) const noexcept {
    return run_->report.publications != 0 && run_->key.region == revision;
}

void PassageStreaming::attachIndex(const BoxIndex& index) noexcept {
    // Setup precedes the first ownership transfer through the worker mutex.
    if (!run_->report.frames)
        run_->builder->attachIndex(index);
}

bool PassageStreaming::request() noexcept {
    if (run_->requested || run_->report.publications)
        return false;
    run_->requested = true;
    return true;
}

void PassageStreaming::cancel() noexcept {
    run_->requested = false;
}

std::optional<Status> PassageStreaming::advance() noexcept {
    auto& run = *run_;
    if (!run.requested && run.inFlight == 0)
        return {};
    const RegionalStreamingObservation observation{run.key, {}};
    const std::span<const RegionalStreamingObservation> requests =
        run.requested ? std::span{&observation, 1}
                      : std::span<const RegionalStreamingObservation>{};
    WorkBudget work(run.frameWork);
    const auto start = Clock::now();
    const auto frame = run.stream.advance(requests, {1, 1, ++run.report.frames}, work);
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start);
    run.report.maximumOwnerNanoseconds =
        std::max(run.report.maximumOwnerNanoseconds, static_cast<std::uint64_t>(elapsed.count()));
    run.inFlight = frame.inFlight;
    run.report.submissions += frame.submitted;
    run.report.publications += frame.published;
    run.report.discarded += frame.discarded;
    run.report.ownerWork += work.used();
    if (run.requested && (frame.status != Status::ready || frame.published)) {
        run.requested = false;
        return frame.status;
    }
    return {};
}

RegionalGeometryAcquisition PassageStreaming::lookup(WorkBudget& work) {
    auto acquisition = run_->cache.lookup(run_->key, work);
    if (acquisition.status == Status::ready)
        ++run_->report.acquisitions;
    return acquisition;
}

PassageStreamingReport PassageStreaming::report() const noexcept {
    auto result = run_->report;
    const auto residence = run_->cache.residence();
    result.residentBytes = residence.residentBytes;
    result.peakBytes = residence.peakBytes;
    result.reservedBytes = residence.reservedBytes;
    result.controlBytes = run_->control.resident();
    result.constructionWork = run_->builder->workUsed();
    return result;
}
}

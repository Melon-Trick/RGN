// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/regional_geometry_streaming.h>
#include <condition_variable>
#include <mutex>

namespace rgn_java::jni::navigation::regional {
// A bounded handoff to host workers. The owner never waits on the queue in a
// frame. Only retirement waits for work already taken by a worker.
class StreamingJobs final : public rgn::RegionalGeometryExecutor {
public:
    StreamingJobs(std::size_t capacity, std::pmr::memory_resource& memory)
        : pending_(capacity, memory), completed_(capacity, memory), capacity_(capacity) {}

    std::unique_ptr<rgn::RegionalGeometryTask>
    submit(std::unique_ptr<rgn::RegionalGeometryTask> task) noexcept override {
        std::unique_lock lock(mutex_, std::try_to_lock);
        if (!lock || stopped_ || pending_.size() + completed_.size() + running_ == capacity_)
            return task;
        pending_.push(std::move(task));
        return {};
    }

    std::unique_ptr<rgn::RegionalGeometryTask> poll() noexcept override {
        std::unique_lock lock(mutex_, std::try_to_lock);
        return lock ? completed_.pop() : nullptr;
    }

    bool runOne() {
        std::unique_ptr<rgn::RegionalGeometryTask> task;
        {
            std::lock_guard lock(mutex_);
            if (stopped_ || pending_.size() == 0)
                return false;
            task = pending_.pop();
            ++running_;
        }
        task->run();
        {
            std::lock_guard lock(mutex_);
            if (stopped_)
                task.reset();
            else
                completed_.push(std::move(task));
            --running_;
            retired_.notify_all();
        }
        return true;
    }

    void stop() noexcept override {
        std::unique_lock lock(mutex_);
        stopped_ = true;
        retired_.wait(lock, [&] { return running_ == 0; });
        while (pending_.pop()) {}
        while (completed_.pop()) {}
    }

private:
    class Ring {
    public:
        Ring(std::size_t capacity, std::pmr::memory_resource& memory) : slots_(capacity, &memory) {}
        std::size_t size() const noexcept {
            return count_;
        }
        // O(1) moves with fixed O(C) storage for C slots, no frame allocation
        // or geometry destruction. The queue excludes a push at capacity.
        void push(std::unique_ptr<rgn::RegionalGeometryTask> task) noexcept {
            slots_[(head_ + count_) % slots_.size()] = std::move(task);
            ++count_;
        }
        std::unique_ptr<rgn::RegionalGeometryTask> pop() noexcept {
            if (count_ == 0)
                return {};
            auto task = std::move(slots_[head_]);
            head_ = (head_ + 1) % slots_.size();
            --count_;
            return task;
        }

    private:
        std::pmr::vector<std::unique_ptr<rgn::RegionalGeometryTask>> slots_;
        std::size_t head_{}, count_{};
    };

    std::mutex mutex_;
    std::condition_variable retired_;
    Ring pending_, completed_;
    std::size_t capacity_, running_{};
    bool stopped_{};
};
} // namespace rgn_java::jni::navigation::regional

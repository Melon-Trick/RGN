// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "movement_world.h"
#include <rgn/navigation/navigation.h>
#include <rgn/support/quota_resource.h>
#include <memory>
#include <thread>
#include <utility>

struct RgnSessionHandle {
    const std::thread::id owner{std::this_thread::get_id()};
    std::shared_ptr<rgn_c::HostMovementWorld> current;
    std::unique_ptr<rgn::WorkBudget> planningWork, admissionWork;
    const std::size_t maximumMemoryBytes;
    rgn::QuotaResource memory;
    // The session borrows both grants and memory; tear it down first.
    std::unique_ptr<rgn::NavigationSession> session;

    void retainAdmission(bool committed, std::unique_ptr<rgn::WorkBudget> grant) noexcept {
        if (committed)
            admissionWork = std::move(grant);
    }

    RgnSessionHandle(std::uint64_t work, std::size_t memoryBytes)
        : planningWork(std::make_unique<rgn::WorkBudget>(work)), maximumMemoryBytes(memoryBytes),
          memory(memoryBytes, *std::pmr::new_delete_resource()) {}
};

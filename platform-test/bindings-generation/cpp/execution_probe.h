// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/execution.h>
#include <memory>

namespace rgn_probe {
struct ExecutionSetup {
    rgn::MovementChecks checks;
    rgn::MovementExecutionSettings execution;
    std::uint64_t navigationWork, physicsWork;
    std::size_t memoryBytes;
    bool ground;
};
// Development host transport faults, never fabricated authority states.
enum class ReceiptDelivery {
    confirmed,
    lost,
    exceptionAfterEffect
};
class ExecutionAssembly {
public:
    explicit ExecutionAssembly(const ExecutionSetup&);
    ~ExecutionAssembly();
    ExecutionAssembly(const ExecutionAssembly&) = delete;
    ExecutionAssembly& operator=(const ExecutionAssembly&) = delete;
    rgn::ExecutionReport report() const noexcept;
    rgn::MovementObservation observation() const;
    bool hasPending() const noexcept;
    bool stopping() const noexcept;
    std::uint64_t pendingSequence() const;
    std::uint64_t appliedCommands() const noexcept;
    std::uint64_t physicsSteps() const noexcept;
    std::uint64_t navigationUsed() const noexcept;
    std::uint64_t physicsUsed() const noexcept;
    rgn::ExecutionUpdate propose(double step);
    rgn::ExecutionUpdate apply(ReceiptDelivery delivery);
    rgn::ExecutionUpdate reconcile();
    rgn::ExecutionUpdate requestInterruption() noexcept;
    void safetyTick(double step);

private:
    struct Impl;
    std::unique_ptr<Impl> data_;
};
struct ExecutionAccess {
    static bool released(const ExecutionAssembly&) noexcept;
    static void requireReleased(const ExecutionAssembly&);
};
}

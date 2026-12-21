// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "mixed_pilot.h"
#include <functional>

namespace receipt_test {
using namespace rgn_tests::mixed_pilot;
enum class Fault {
    none = 0,
    lost = 11,
    duplicate = 12,
    late = 13,
    takeover = 14,
    callback = 28
};

// Faults happen after the driver applied its first advance. Keep at most
// two real receipts. Delayed responses never invoke the driver a second time.
struct ReceiptTarget final : MovementCommandTarget {
    Pilot& pilot;
    Fault fault;
    std::optional<ExecutionReceipt> previous, advance;
    bool pending{};
    unsigned reconciliations{};
    std::function<void()> duringSubmit;

    ReceiptTarget(Pilot& pilot, Fault fault, std::optional<ExecutionReceipt> previous)
        : pilot(pilot), fault(fault), previous(previous) {}

    MovementObservation observe(MovementBody body, WorkContext& work) override {
        return pilot.observe(body, work);
    }

    ExecutionReceipt submit(const MovementCommand& command, WorkContext& work) override {
        require(!pending, "resubmission before reconciliation");
        if (duringSubmit && command.sequence() == 2)
            duringSubmit();
        auto receipt = pilot.submit(command, work);
        if (receipt.sequence == 1 && fault == Fault::duplicate)
            previous = receipt;
        if (receipt.sequence != 2)
            return receipt;
        require(command.kind() == MovementCommandKind::advance && receipt.observation
                    && receipt.observation->state.velocity != Vec3{},
                "fault must follow physical motion");
        advance = receipt;
        if (fault == Fault::none)
            return receipt;
        pending = true;
        if (fault == Fault::callback)
            throw std::runtime_error("receipt channel closed");
        if (fault == Fault::duplicate || fault == Fault::late)
            return previous.value();
        return {receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown, {}, {}};
    }

    ExecutionReceipt
    reconcile(SourceRevision execution, std::uint64_t sequence, WorkContext& work) override {
        require(pending && advance && execution == advance->execution
                    && sequence == advance->sequence && work.work.consume(1),
                "only reconcile the missing receipt");
        ++reconciliations;
        pending = false;
        return *advance;
    }

    void verifyPending(const RobotJourneyStep& step, const RobotJourney& journey) const {
        const auto* command = journey.pendingMovement();
        require(command && command->execution() == advance->execution
                    && command->sequence() == advance->sequence && pilot.effects.size() == 2,
                "original movement remains pending");
        if (fault == Fault::duplicate || fault == Fault::late) {
            require(step.event == ExecutionEvent::ignored
                        && step.status == DecisionStatus::invalidInput,
                    "mismatched receipt must be ignored");
            require(fault == Fault::late ? previous->execution != advance->execution
                                               && previous->sequence == advance->sequence
                                         : previous->execution == advance->execution
                                               && previous->sequence != advance->sequence,
                    "receipt mismatch on the intended axis");
        } else {
            const auto expected =
                fault == Fault::callback ? DecisionStatus::callbackFailure : DecisionStatus::ready;
            require(step.event == ExecutionEvent::awaitingReceipt && step.status == expected,
                    "ambiguous effect requires reconciliation");
        }
    }
};
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "smoothing_callback.h"
#include "borrow_token.h"
#include "plan.h"

namespace {
using namespace rgn;
using namespace rgn_java;

struct ActivePass {
    uint64_t token;
    SmoothingPass& pass;
    WorkContext& context;
    std::pmr::vector<SmoothingKnot> knots;
    bool busy{};
};

thread_local ActivePass* activePass{};

MovementStatus callbackStatus(RgnStatus status) noexcept {
    using enum MovementStatus;
    switch (status) {
        case rgnReady:
            return ready;
        case rgnRefused:
            return refused;
        case rgnUnsupported:
            return unsupported;
        case rgnStale:
            return stale;
        case rgnWorkLimit:
            return workLimit;
        case rgnMemoryLimit:
            return memoryLimit;
        case rgnNumericRange:
            return numericRange;
        case rgnInvalid:
            return invalidInput;
        default:
            return callbackFailure;
    }
}

RgnStatus operate(uint64_t token, auto operation) noexcept {
    auto* scope = activePass;
    if (!scope || scope->token != token)
        return rgnStale;
    if (scope->busy)
        return rgnReentrant;
    scope->busy = true;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{scope->busy};
    try {
        if (!scope->context.work.consume(1))
            return rgnWorkLimit;
        return operation(*scope);
    } catch (const std::bad_alloc&) {
        return rgnMemoryLimit;
    } catch (...) {
        return rgnCallbackFailure;
    }
}

RgnStatus trial(uint64_t token, RgnSmoothingTrial* output, auto operation) noexcept {
    if (!output)
        return rgnInvalid;
    *output = {};
    output->status = operate(token, [&](ActivePass& scope) {
        const auto result = operation(scope);
        output->accepted = result.accepted ? 1U : 0U;
        return wire(result.status);
    });
    return output->status;
}
} // namespace

bool rgn_java::addSmoothing(SmoothingRegistry& registry,
                            std::string key,
                            RgnSmoothingCallback callback,
                            void* user) {
    return registry.add(std::move(key), [=](SmoothingPass& pass, WorkContext& context) {
        if (activePass)
            return MovementStatus::callbackFailure;
        if (!context.work.consume(1))
            return MovementStatus::workLimit;
        const auto token = borrowToken();
        if (!token)
            return MovementStatus::numericRange;
        ActivePass scope{token, pass, context, std::pmr::vector<SmoothingKnot>(&context.memory)};
        activePass = &scope;
        struct Leave {
            ~Leave() {
                activePass = nullptr;
            }
        } leave;
        uint64_t used{};
        const auto status =
            callback(user, token, context.work.limit() - context.work.used(), &used);
        return context.work.consume(used) ? callbackStatus(status) : MovementStatus::workLimit;
    });
}

RgnStatus rgnSmoothingPassRead(uint64_t token, RgnSmoothingPassInfo* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return operate(token, [&](ActivePass& scope) -> RgnStatus {
        const auto& pass = scope.pass;
        const auto& work = scope.context.work;
        *output = {pass.phases().size(),
                   pass.position(),
                   pass.windowEnd(),
                   pass.attemptsRemaining(),
                   work.limit() - work.used(),
                   pass.settings().maximumScratchBytes,
                   pass.reshapingAllowed() ? 1U : 0U,
                   0};
        return rgnReady;
    });
}

RgnStatus rgnSmoothingPassSettings(uint64_t token, RgnNavigationSmoothingInfo* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return operate(token, [&](ActivePass& scope) {
        *output = smoothingInfo(scope.pass.settings());
        return rgnReady;
    });
}
RgnStatus rgnSmoothingPassKey(uint64_t token, uint64_t index, RgnSteeringKey* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return operate(token, [&](ActivePass& scope) {
        const auto keys = scope.pass.settings().strategies();
        if (index >= keys.size())
            return rgnAbsent;
        const auto& key = keys[index];
        *output = {key.data(), key.size()};
        return rgnReady;
    });
}

RgnStatus rgnSmoothingPassPhase(uint64_t token, uint64_t index, RgnSmoothingPhase* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    return operate(token, [&](ActivePass& scope) -> RgnStatus {
        const auto phases = scope.pass.phases();
        if (index >= phases.size())
            return rgnAbsent;
        const auto& phase = phases[index];
        *output = {wire(phase.candidate), phase.begin, phase.end};
        return rgnReady;
    });
}

RgnStatus rgnSmoothingPassKeep(uint64_t token) {
    return operate(token, [](ActivePass& scope) { return wire(scope.pass.keep()); });
}

RgnStatus rgnSmoothingPassShortcut(uint64_t token, uint64_t end, RgnSmoothingTrial* output) {
    return trial(token, output, [&](ActivePass& scope) { return scope.pass.shortcut(end); });
}

namespace {
RgnStatus reshape(uint64_t token,
                  const RgnSmoothingKnot* knots,
                  uint64_t count,
                  const RgnSmoothingCurveConstraints* constraints,
                  RgnSmoothingTrial* output) {
    return trial(token, output, [&](ActivePass& scope) -> SmoothingTrial {
        if (constraints && (constraints->reserved || constraints->zeroBoundaryAcceleration > 1))
            return {MovementStatus::invalidInput, false};
        if (!scope.pass.reshapingAllowed())
            return {MovementStatus::unsupported, false};
        const auto span = scope.pass.windowEnd() - scope.pass.position();
        if (!knots || !count || count >= span)
            return {MovementStatus::invalidInput, false};
        if (!scope.context.work.consume(count))
            return {MovementStatus::workLimit, false};
        // N knots take O(N) conversion time. Reuse the callback-local
        // buffer across trials so equal-sized trials add no scratch. Growth
        // is bounded by the native resource. Physical work is separate.
        scope.knots.resize(count);
        for (std::size_t i = 0; i < count; ++i) {
            const auto& knot = knots[i];
            scope.knots[i] = {vector(knot.position), vector(knot.velocity), knot.time};
        }
        return constraints ? scope.pass.reshape(scope.knots,
                                                {constraints->maximumAccelerationError,
                                                 constraints->zeroBoundaryAcceleration != 0})
                           : scope.pass.reshape(scope.knots);
    });
}
} // namespace
RgnStatus rgnSmoothingPassReshape(uint64_t token,
                                  const RgnSmoothingKnot* knots,
                                  uint64_t count,
                                  RgnSmoothingTrial* output) {
    return reshape(token, knots, count, nullptr, output);
}
RgnStatus rgnSmoothingPassReshapeConstrained(uint64_t token,
                                             const RgnSmoothingKnot* knots,
                                             uint64_t count,
                                             const RgnSmoothingCurveConstraints* constraints,
                                             RgnSmoothingTrial* output) {
    if (!constraints)
        return trial(token, output, [](ActivePass&) {
            return SmoothingTrial{MovementStatus::invalidInput, false};
        });
    return reshape(token, knots, count, constraints, output);
}

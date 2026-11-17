// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "model.h"
#include "wire.h"
#include "../declared_input.h"
#include "../host_movement.h"
#include <rgn/support/quota_resource.h>
#include <rgn/movement/sampled_movement.h>

using namespace rgn;
using namespace rgn_java;

RgnStatus rgn_java::access(const RgnMovementModel* model) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!model)
        return rgnInvalid;
    return model->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}

RgnStatus rgnMovementModelInspect(const RgnMovementModel* model, RgnMovementModelReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    if (const auto status = access(model); status != rgnReady)
        return status;
    *output = model->report;
    return rgnReady;
}

RgnStatus rgnMovementModelBorrowCallbacks(const RgnMovementModel* model) {
    if (const auto status = access(model); status != rgnReady)
        return status;
    const CallGuard call;
    return borrowHostMovementCallbacks(*model->model);
}

RgnStatus rgnMovementModelDestroy(RgnMovementModel* model) {
    if (const auto status = access(model); status != rgnReady)
        return status;
    if (model->ownsCallbacks && model->model.use_count() != 1)
        return rgnAuthorityUnresolved;
    const CallGuard call;
    delete model;
    return rgnReady;
}

RgnStatus rgnSampledMovementModelCreate(const RgnSampledMove* input,
                                        const RgnSampledStep* steps,
                                        uint64_t count,
                                        RgnRevision source,
                                        uint64_t body,
                                        uint64_t credits,
                                        uint64_t conversionBytes,
                                        uint64_t maximumHandleBytes,
                                        RgnMovementModel** output,
                                        RgnMovementModelReport* report) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output || !report)
        return rgnInvalid;
    *output = nullptr;
    *report = {};
    if (!input || (count && !steps) || !count || input->firstStep || input->stepCount != count
        || !source.identity || !source.revision || !body)
        return rgnInvalid;
    if (count > PTRDIFF_MAX / sizeof(SampledMovementStep)
        || count > PTRDIFF_MAX / sizeof(RgnSampledStep))
        return rgnMemoryLimit;
    report->model = input->model;
    report->handleBytes = sizeof(RgnMovementModel);
    if (report->handleBytes > maximumHandleBytes)
        return rgnMemoryLimit;
    const CallGuard call;
    WorkBudget work(credits);
    QuotaResource scratch(conversionBytes, *std::pmr::new_delete_resource());
    const auto finish = [&](RgnStatus status) {
        report->work = work.used();
        report->conversionPeakBytes = scratch.peak();
        return status;
    };
    try {
        // S trace steps: O(S) conversion work and scratch. Native trace
        // copying/validation uses the same cumulative grant and its own cap;
        // shared trace storage and allocator metadata are not handleBytes.
        if (!work.consume(count))
            return finish(rgnWorkLimit);
        auto created =
            convertSampledMove(*input, {steps, count}, revision(source), work, {body}, scratch);
        report->detail = movement_wire::detail(created.status);
        if (!created.model)
            return finish(wire(created.status));
        auto model = std::make_unique<RgnMovementModel>();
        model->model = std::move(created.model);
        finish(rgnReady);
        model->report = *report;
        *output = model.release();
        return rgnReady;
    } catch (const QuotaResource::LimitExceeded&) {
        return finish(rgnMemoryLimit);
    } catch (const std::bad_alloc&) {
        return finish(rgnAllocationFailure);
    } catch (...) {
        return finish(rgnNativeFailure);
    }
}

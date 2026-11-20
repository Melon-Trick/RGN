// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "values.h"
#include "../../movement/values.h"
#include <rgn/support/quota_resource.h>
#include <bit>

namespace rgn_java::jni::navigation::execution {
jobject samples(JNIEnv& env,
                rgn::MovementWorld* world,
                const rgn::MovementCommand* pending,
                jlong sequence,
                jobject revision,
                jobject limits) {
    reserveLocals(env);
    Record bounded(env, limits);
    rgn::WorkBudget work(size(bounded.wide("work")));
    const auto cap = size(bounded.wide("scratchBytes"));
    rgn::QuotaResource memory(cap, *std::pmr::new_delete_resource());
    auto detail = rgn::MovementStatus::ready;
    bool sampled = false;
    const char* code = "ABSENT";
    rgn::MovementSample begin{}, end{};
    if (world && pending && pending->sequence() == std::bit_cast<std::uint64_t>(sequence)
        && pending->kind() == rgn::MovementCommandKind::advance) {
        const auto source = movement::readRevision(env, revision);
        if (source != pending->candidate().sourceRevision() || source != world->revision())
            detail = rgn::MovementStatus::stale;
        else {
            // Constant two native samples. Scratch peaks per sample, under
            // the caller's aggregate cap; native model work is cumulative.
            // No movement grant, command, model root or Java curve is added.
            const auto first = rgn::sampleMovement(*pending->model(),
                                                   pending->candidate(),
                                                   pending->begin(),
                                                   *world,
                                                   cap,
                                                   work,
                                                   memory);
            detail = first.status;
            if (detail == rgn::MovementStatus::ready) {
                const auto last = rgn::sampleMovement(*pending->model(),
                                                      pending->candidate(),
                                                      pending->end(),
                                                      *world,
                                                      cap,
                                                      work,
                                                      memory);
                detail = last.status;
                if (detail == rgn::MovementStatus::ready) {
                    begin = first.sample;
                    end = last.sample;
                    sampled = true;
                }
            }
        }
        code = nullptr;
    }
    if (work.exhausted())
        detail = rgn::MovementStatus::workLimit;
    else if (memory.exhausted())
        detail = rgn::MovementStatus::memoryLimit;
    else if (memory.allocationFailed())
        detail = rgn::MovementStatus::allocationFailure;
    if (Call::current()->failed()) {
        detail = rgn::MovementStatus::callbackFailure;
        code = nullptr;
    }
    sampled = sampled && detail == rgn::MovementStatus::ready;
    const auto output = construct(
        env,
        "rgn/internal/jni/navigation/execution/NativeExecution$Samples",
        "(Lrgn/support/Status;Lrgn/movement/MovementStatus;JJLjava/util/Optional;Ljava/util/Optional;Ljava/util/Optional;)V",
        code ? status(env, code) : movement::publicStatus(env, detail),
        movement::movementStatus(env, detail),
        static_cast<jlong>(work.used()),
        static_cast<jlong>(memory.peak()),
        optional(env, sampled ? movement::sample(env, begin) : nullptr),
        optional(env, sampled ? movement::sample(env, end) : nullptr),
        optional(env, Call::current()->cause()));
    Call::current()->resultOwnsCause(Call::current()->cause());
    return output;
}
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "action_values.h"
#include "payload.h"
#include "values.h"
#include <array>

namespace rgn_java::jni::mission {
namespace {
constexpr char scopeSignature[] = "Lrgn/mission/MissionAction$Scope;";
constexpr char ticketSignature[] = "Lrgn/mission/MissionAction$Ticket;";
constexpr char kindSignature[] = "Lrgn/mission/MissionAction$ReceiptKind;";

rgn::MissionActionTicket readActionTicket(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {readActionScope(env, input.object("scope", scopeSignature)),
            std::bit_cast<std::uint64_t>(input.wide("attempt")),
            size(input.wide("invocation"))};
}

rgn::MissionActionReceiptKind readReceiptKind(JNIEnv& env, jobject value) {
    using Kind = rgn::MissionActionReceiptKind;
    constexpr std::array kinds{std::pair{Kind::accepted, "ACCEPTED"},
                               std::pair{Kind::rejected, "REJECTED"},
                               std::pair{Kind::succeeded, "SUCCEEDED"},
                               std::pair{Kind::failed, "FAILED"},
                               std::pair{Kind::cancelled, "CANCELLED"}};
    for (const auto& [kind, name] : kinds)
        if (enumMatches(env, value, "rgn/mission/MissionAction$ReceiptKind", name, kindSignature))
            return kind;
    throw std::invalid_argument("Unknown mission action receipt kind");
}

jobject actionCommand(JNIEnv& env, rgn::MissionActionCommand value) {
    return enumValue(env,
                     "rgn/mission/MissionAction$Command",
                     value == rgn::MissionActionCommand::start ? "START" : "STOP",
                     "Lrgn/mission/MissionAction$Command;");
}
}

rgn::MissionActionScope readActionScope(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {std::bit_cast<std::uint64_t>(input.wide("owner")),
            std::bit_cast<std::uint64_t>(input.wide("generation"))};
}

rgn::MissionActionRunLimits readActionRunLimits(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {size(input.wide("maximumConcurrent")), size(input.wide("maximumBytes"))};
}

rgn::MissionActionReceipt readActionReceipt(JNIEnv& env, jobject value) {
    Record input(env, value);
    return {readActionTicket(env, input.object("ticket", ticketSignature)),
            readReceiptKind(env, input.object("kind", kindSignature)),
            readOptionalPayload(env, input.object("value", "Ljava/util/Optional;"))};
}

jobject actionPhase(JNIEnv& env, rgn::MissionActionPhase value) {
    using Phase = rgn::MissionActionPhase;
    const auto label = [value] {
        switch (value) {
            case Phase::idle:
                return "IDLE";
            case Phase::running:
                return "RUNNING";
            case Phase::stopping:
                return "STOPPING";
            case Phase::succeeded:
                return "SUCCEEDED";
            case Phase::failed:
                return "FAILED";
            case Phase::cancelled:
                return "CANCELLED";
        }
        throw std::invalid_argument("Unknown mission action phase");
    }();
    return enumValue(
        env, "rgn/mission/MissionAction$Phase", label, "Lrgn/mission/MissionAction$Phase;");
}

jobject actionWait(JNIEnv& env, rgn::MissionActionWait value) {
    using Wait = rgn::MissionActionWait;
    const auto label = [value] {
        switch (value) {
            case Wait::none:
                return "NONE";
            case Wait::receipt:
                return "RECEIPT";
            case Wait::resource:
                return "RESOURCE";
            case Wait::concurrency:
                return "CONCURRENCY";
        }
        throw std::invalid_argument("Unknown mission action wait reason");
    }();
    return enumValue(
        env, "rgn/mission/MissionAction$Wait", label, "Lrgn/mission/MissionAction$Wait;");
}

jobject actionTicket(JNIEnv& env, rgn::MissionActionTicket value) {
    return construct(env,
                     "rgn/mission/MissionAction$Ticket",
                     "(Lrgn/mission/MissionAction$Scope;JJ)V",
                     construct(env,
                               "rgn/mission/MissionAction$Scope",
                               "(JJ)V",
                               std::bit_cast<jlong>(value.scope.owner),
                               std::bit_cast<jlong>(value.scope.generation)),
                     std::bit_cast<jlong>(value.attempt),
                     static_cast<jlong>(value.invocation));
}

jobject actionOrder(JNIEnv& env, const rgn::MissionActionOrder& value) {
    return construct(
        env,
        "rgn/mission/MissionAction$Order",
        "(Lrgn/mission/MissionAction$Command;Lrgn/mission/MissionAction$Ticket;Lrgn/mission/MissionAction$Id;Lrgn/mission/MissionValue;)V",
        actionCommand(env, value.command),
        actionTicket(env, value.ticket),
        construct(
            env, "rgn/mission/MissionAction$Id", "(J)V", std::bit_cast<jlong>(value.action.value)),
        payload(env, value.input));
}

jobject actionPoll(JNIEnv& env, const rgn::MissionActionPoll& value) {
    return construct(
        env,
        "rgn/mission/MissionAction$Poll",
        "(Lrgn/mission/MissionStatus;Lrgn/mission/MissionAction$Phase;Lrgn/mission/MissionAction$Wait;Ljava/util/Optional;)V",
        status(env, value.status),
        actionPhase(env, value.phase),
        actionWait(env, value.wait),
        optional(env, value.order ? actionOrder(env, *value.order) : nullptr));
}
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "robot_peer.h"
#include "../movement/values.h"
#include "../navigation/values.h"
#include "rgn_internal_jni_mission_NativeTrace.h"
#include <algorithm>
#include <array>
#include <bit>

namespace rgn_java::jni::mission {
namespace {
using TraceStatus = rgn::RobotTraceStatus;
using Bytes = std::span<const std::byte>;
jobject traceStatus(JNIEnv& env, const char* name) {
    return enumValue(env, "rgn/mission/RobotTrace$Status", name, "Lrgn/mission/RobotTrace$Status;");
}
jobject traceStatus(JNIEnv& env, TraceStatus value) {
    constexpr std::array names{"READY",
                               "COMPLETE",
                               "BYTE_LIMIT",
                               "MISSING_DATA",
                               "INVALID",
                               "UNSUPPORTED_VERSION",
                               "DECISION_MISMATCH",
                               "COMMAND_MISMATCH",
                               "RECEIPT_MISMATCH",
                               "TERMINAL_MISMATCH"};
    return traceStatus(env, names.at(static_cast<std::size_t>(value)));
}
std::size_t length(JNIEnv& env, jbyteArray input) {
    required(env, input);
    const auto count = env.GetArrayLength(input);
    pending(env);
    return size(count);
}
void copyBytes(JNIEnv& env, jbyteArray input, std::span<std::byte> output) {
    if (!output.empty()) {
        env.GetByteArrayRegion(
            input, 0, static_cast<jsize>(output.size()), reinterpret_cast<jbyte*>(output.data()));
        pending(env);
    }
}
jbyteArray bytes(JNIEnv& env, Bytes data) {
    auto result = checked(env, env.NewByteArray(static_cast<jsize>(data.size())));
    if (!data.empty()) {
        env.SetByteArrayRegion(result,
                               0,
                               static_cast<jsize>(data.size()),
                               reinterpret_cast<const jbyte*>(data.data()));
        pending(env);
    }
    return result;
}
// Check both lengths before allocating. A single temporary buffer backs the
// two borrowed spans only during header encoding or comparison, O(C + G).
struct Descriptor {
    std::vector<std::byte> storage;
    std::optional<rgn::RobotTraceScenario> read(JNIEnv& env, jobject source, std::size_t cap) {
        Record value(env, source);
        const auto config = static_cast<jbyteArray>(value.object("configuration", "[B"));
        const auto geometry = static_cast<jbyteArray>(value.object("geometry", "[B"));
        const auto first = length(env, config), second = length(env, geometry);
        if (first > cap || second > cap - first)
            return {};
        storage.resize(first + second);
        const auto data = std::span(storage);
        copyBytes(env, config, data.first(first));
        copyBytes(env, geometry, data.subspan(first));
        const auto revision = [&](const char* name) {
            return movement::readRevision(env, value.object(name, "Lrgn/support/Revision;"));
        };
        return rgn::RobotTraceScenario{revision("schema"),
                                       revision("profile"),
                                       revision("world"),
                                       {std::bit_cast<std::uint64_t>(value.wide("body"))},
                                       value.number("metresPerUnit"),
                                       value.number("secondsPerTimeUnit"),
                                       data.first(first),
                                       data.subspan(first)};
    }
};
jobject scenario(JNIEnv& env, const rgn::RobotTraceScenario& value) {
    return construct(env,
                     "rgn/mission/RobotTrace$Scenario",
                     "(Lrgn/support/Revision;Lrgn/support/Revision;Lrgn/support/Revision;JDD[B[B)V",
                     movement::revision(env, value.schema),
                     movement::revision(env, value.profile),
                     movement::revision(env, value.world),
                     std::bit_cast<jlong>(value.body.value),
                     value.metresPerUnit,
                     value.secondsPerTimeUnit,
                     bytes(env, value.configuration),
                     bytes(env, value.geometry));
}
bool matches(const rgn::RobotTraceScenario& a, const rgn::RobotTraceScenario& b, jlong body) {
    return a.schema == b.schema && a.profile == b.profile && a.world == b.world
           && a.body.value == b.body.value && std::bit_cast<jlong>(a.body.value) == body
           && a.metresPerUnit == b.metresPerUnit && a.secondsPerTimeUnit == b.secondsPerTimeUnit
           && std::ranges::equal(a.configuration, b.configuration)
           && std::ranges::equal(a.geometry, b.geometry);
}
JourneyRecording& recording(StandardRobot& owner) {
    if (!owner.recording)
        throw std::logic_error("Recording is disabled");
    return *owner.recording;
}
}
JourneyRecording::JourneyRecording(std::size_t capacity,
                                   std::size_t eventBytes,
                                   const rgn::RobotTraceScenario& value)
    : storage(capacity), scratch(eventBytes), writer(storage, value) {}
Bytes JourneyRecording::events(JNIEnv& env, jbyteArray data) {
    if (!data || writer.status() != TraceStatus::ready)
        return {};
    const auto count = length(env, data);
    if (count > scratch.size()) {
        writer.missing();
        return {};
    }
    auto result = std::span(scratch).first(count);
    copyBytes(env, data, result);
    return result;
}
namespace {
struct ReplayHost {
    jobject restore;
    jclass type;
    jmethodID method;
    std::size_t eventLimit;
    std::uint64_t remaining;
    jlong receipts{};
    // Each frame releases all converted observations and arrays at the end of
    // this tick. O(1) live frames regardless of the number of replay records.
    const char* tick(JNIEnv& env,
                     StandardRobot& owner,
                     rgn::RobotReplay& reader,
                     const rgn::RobotTraceTick& input) {
        if (input.availableWork > remaining)
            return "WORK_LIMIT";
        if (input.events.size() > eventLimit)
            return "BYTE_LIMIT";
        LocalFrame frame(env, 128);
        if (!frame.valid())
            throw std::bad_alloc();
        const auto restored =
            env.CallStaticObjectMethod(type,
                                       method,
                                       restore,
                                       static_cast<jlong>(input.now.count()),
                                       movement::observation(env, input.observation),
                                       input.step,
                                       bytes(env, input.events));
        if (env.ExceptionCheck()) {
            Call::current()->capture(frame);
            pending(env);
            return "MISSING_DATA";
        }
        if (!restored)
            return "MISSING_DATA";
        Record options(env, restored);
        auto& journey = owner.controller;
        if (options.flag("cancel"))
            journey.cancel();
        // The recorded grant starts AFTER JNI avoidance conversion. Reserve it
        // intact and debit only actual work from both independent grants.
        rgn::WorkBudget conversion(remaining - input.availableWork);
        bool ran = false;
        const auto outcome = withAvoidance(
            &env,
            options.object("neighbors",
                           "Lrgn/internal/jni/motion/avoidance/NativeAvoidance$Independent;"),
            options.wide("maximumBytes"),
            conversion,
            [&](const auto* neighbors) {
                rgn::WorkBudget work(input.availableWork);
                rgn::WorkContext context{work, *std::pmr::new_delete_resource()};
                auto result =
                    journey.tick(input.now, input.observation, input.step, context, neighbors);
                remaining -= work.used();
                reader.verify(result, journey.problem());
                ran = true;
                return result.status;
            });
        remaining -= conversion.used();
        owner.host().releaseFollowingInput();
        if (!ran)
            return outcome == rgn::DecisionStatus::workLimit ? "WORK_LIMIT" : "MISSING_DATA";
        return nullptr;
    }
    const char* drive(JNIEnv& env, StandardRobot& owner, rgn::RobotReplay& reader) {
        auto& journey = owner.controller;
        while (auto input = reader.next()) {
            owner.host().begin();
            if (const auto* step = std::get_if<rgn::RobotTraceTick>(&*input)) {
                if (const auto* error = tick(env, owner, reader, *step))
                    return error;
            } else if (const auto* result = std::get_if<rgn::RobotTraceReceipt>(&*input)) {
                if (result->availableWork > remaining)
                    return "WORK_LIMIT";
                rgn::WorkBudget work(result->availableWork);
                reader.verify(journey.receiveMovement(result->receipt, work));
                remaining -= work.used();
                ++receipts;
            } else {
                reader.verify(journey);
                break;
            }
            if (Call::current()->failed())
                return "MISSING_DATA";
            if (reader.status() != TraceStatus::ready)
                break;
        }
        return nullptr;
    }
};
}
jobject replayJourney(
    JNIEnv& env, StandardRobot* owner, rgn::DecisionStatus opening, jlong body, jobject input) {
    navigation::reserveLocals(env);
    auto& call = *Call::current();
    const auto report = [&](jobject status, jlong index = 0, jlong receipts = 0, jlong work = 0) {
        auto cause = call.cause();
        auto result = construct(
            env,
            "rgn/mission/RobotTrace$Report",
            "(Lrgn/mission/RobotTrace$Status;JJJLrgn/mission/MissionStatus;Ljava/util/Optional;)V",
            status,
            index,
            receipts,
            work,
            mission::status(env, opening),
            optional(env, cause));
        call.resultOwnsCause(cause);
        return result;
    };
    if (!owner || call.failed())
        return report(traceStatus(env, TraceStatus::invalid));
    Record request(env, input);
    Record limits(env, request.object("limits", "Lrgn/mission/RobotTrace$Limits;"));
    const auto cap = size(limits.integer("maximumBytes"));
    auto data = static_cast<jbyteArray>(request.object("bytes", "[B"));
    const auto count = length(env, data);
    if (count > cap)
        return report(traceStatus(env, TraceStatus::byteLimit));
    std::vector<std::byte> storage(count);
    copyBytes(env, data, storage);
    rgn::RobotReplay reader(storage, cap);
    if (reader.status() != TraceStatus::ready)
        return report(traceStatus(env, reader.status()));
    {
        Descriptor descriptor;
        auto expected = descriptor.read(
            env, request.object("expected", "Lrgn/mission/RobotTrace$Scenario;"), cap);
        if (!expected)
            return report(traceStatus(env, TraceStatus::byteLimit));
        if (!matches(reader.scenario(), *expected, body))
            return report(traceStatus(env, "SCENARIO_MISMATCH"));
    }
    const auto type = checked(env, env.FindClass("rgn/internal/jni/mission/NativeTrace"));
    const auto maximum = static_cast<std::uint64_t>(request.wide("maximumWork"));
    ReplayHost host{
        request.object("restore", "Lrgn/mission/RobotTrace$Restore;"),
        type,
        checked(
            env,
            env.GetStaticMethodID(
                type,
                "restore",
                "(Lrgn/mission/RobotTrace$Restore;JLrgn/movement/Observation;D[B)Lrgn/internal/jni/mission/NativeTrace$Frame;")),
        size(limits.integer("maximumEventBytes")),
        maximum};
    auto error = host.drive(env, *owner, reader);
    return report(error ? traceStatus(env, error) : traceStatus(env, reader.status()),
                  static_cast<jlong>(reader.record()),
                  host.receipts,
                  static_cast<jlong>(maximum - host.remaining));
}
}
using namespace rgn_java::jni;
using namespace rgn_java::jni::mission;
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeTrace_start(
    JNIEnv* env, jclass, jlong handle, jobject input, jobject options) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).standard();
        if (owner.started || owner.recording || owner.target)
            throw std::logic_error("Recording requires a fresh manual journey");
        Record limits(*env, options);
        const auto cap = size(limits.integer("maximumBytes"));
        Descriptor descriptor;
        auto value = descriptor.read(*env, input, cap);
        if (!value)
            return traceStatus(*env, TraceStatus::byteLimit);
        if (std::bit_cast<jlong>(value->body.value) != owner.body)
            return traceStatus(*env, "SCENARIO_MISMATCH");
        auto trace = std::make_unique<JourneyRecording>(
            cap, size(limits.integer("maximumEventBytes")), *value);
        auto status = trace->writer.status();
        if (status == TraceStatus::ready)
            owner.recording = std::move(trace);
        return traceStatus(*env, status);
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_mission_NativeTrace_missing(JNIEnv* env,
                                                                         jclass,
                                                                         jlong handle) {
    invoke<jboolean>(*env, [&] {
        recording(peer<RobotOwner>(handle).standard()).writer.missing();
        return JNI_TRUE;
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeTrace_capture(JNIEnv* env,
                                                                            jclass,
                                                                            jlong handle) {
    return invoke<jobject>(*env, [&] {
        auto& owner = peer<RobotOwner>(handle).standard();
        auto& writer = recording(owner).writer;
        if (owner.controller.finished() && writer.status() == TraceStatus::ready)
            writer.finish(owner.controller);
        return construct(*env,
                         "rgn/mission/RobotTrace$Capture",
                         "(Lrgn/mission/RobotTrace$Status;[B)V",
                         traceStatus(*env, writer.status()),
                         bytes(*env, writer.bytes()));
    });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_mission_NativeTrace_inspect(JNIEnv* env,
                                                                            jclass,
                                                                            jbyteArray data,
                                                                            jint maximum) {
    return invokeValue<jobject>(*env, [&] {
        navigation::reserveLocals(*env);
        const auto header = [&](TraceStatus status, jobject value = nullptr) {
            return construct(*env,
                             "rgn/mission/RobotTrace$Header",
                             "(Lrgn/mission/RobotTrace$Status;Ljava/util/Optional;)V",
                             traceStatus(*env, status),
                             optional(*env, value));
        };
        const auto cap = size(maximum), count = length(*env, data);
        if (count > cap)
            return header(TraceStatus::byteLimit);
        std::vector<std::byte> storage(count);
        copyBytes(*env, data, storage);
        const rgn::RobotReplay reader(storage, cap);
        return header(reader.status(),
                      reader.status() == TraceStatus::ready ? scenario(*env, reader.scenario())
                                                            : nullptr);
    });
}

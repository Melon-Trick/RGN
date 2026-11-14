// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "guide.h"
#include "../search/raw/detail/path.h"
#include "../../support/owner_scope.h"
#include "raw_values.h"
#include "rgn_internal_jni_navigation_regional_NativeRegionalGuide.h"
#include <bit>
using namespace rgn_java::jni;
namespace regional = rgn_java::jni::navigation::regional;
namespace raw_values = rgn_java::jni::navigation::raw::values;
JNIEXPORT jlong JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalGuide_controlBytesValue(JNIEnv*, jclass) {
    return sizeof(regional::GuidePeer);
}
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalGuide_inspectValue(JNIEnv* env,
                                                                           jclass,
                                                                           jlong handle) {
    return invoke<jobject>(*env, [&] {
        const auto& owner =
            *reinterpret_cast<regional::GuidePeer*>(static_cast<std::uintptr_t>(handle));
        return construct(*env,
                         "rgn/internal/jni/navigation/regional/NativeRegionalGuide$Info",
                         "(Lrgn/internal/jni/navigation/search/RawValues$Search;JJJ)V",
                         raw_values::copyValue(*env, owner.report),
                         std::bit_cast<jlong>(owner.path.back().state.value),
                         static_cast<jlong>(owner.memory.resident()),
                         static_cast<jlong>(owner.memory.peak()));
    });
}
JNIEXPORT void JNICALL Java_rgn_internal_jni_navigation_regional_NativeRegionalGuide_destroyValue(
    JNIEnv* env, jclass, jlong handle) {
    invoke<bool>(*env, [&] {
        delete reinterpret_cast<regional::GuidePeer*>(static_cast<std::uintptr_t>(handle));
        return true;
    });
}

JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_navigation_regional_NativeRegionalGuide_captureValue(
    JNIEnv* env, jclass, jobject query, jobject source, jobject limits) {
    using namespace rgn_java::jni;
    namespace raw = rgn_java::jni::navigation::raw;
    namespace values = raw::values;
    using Code = rgn_java::jni::navigation::factory::OperationStatus;
    return invoke<jobject>(*env, [&] {
        auto& original =
            readPeer<raw::Peer>(*env, query, "rgn/internal/jni/navigation/search/NativeRawQuery");
        OwnerScope borrowed(*env, query);
        const raw::Handle handle{&original};
        auto value = raw::detail::path(handle, source);
        const auto before = value.work->used();
        std::unique_ptr<regional::GuidePeer> owner;
        const auto finish = [&](Code code) {
            value = raw::detail::path(handle, source);
            const auto cause = Call::current()->cause();
            if (Call::current()->failed())
                code = Code::callbackFailure;
            const auto facts =
                construct(*env,
                          "rgn/internal/jni/navigation/regional/NativeRegionalGuide$Report",
                          "(Lrgn/support/Status;JJJJLjava/util/Optional;)V",
                          values::copyValue(*env, code),
                          static_cast<jlong>(value.work->used() - before),
                          static_cast<jlong>(sizeof(regional::GuidePeer)),
                          static_cast<jlong>(owner ? owner->memory.resident() : 0),
                          static_cast<jlong>(owner ? owner->memory.peak() : 0),
                          optional(*env, cause ? cause : value.failure));
            const auto output = [&](jobject guide) {
                return construct(
                    *env,
                    "rgn/internal/jni/navigation/regional/NativeRegionalGuide$Build",
                    "(Lrgn/internal/jni/navigation/regional/NativeRegionalGuide$Report;Ljava/util/Optional;)V",
                    facts,
                    optional(*env, guide));
            };
            const auto result =
                code == Code::ready
                    ? publishPeer(
                          *env,
                          std::move(owner),
                          [&](jlong address) {
                              return output(construct(
                                  *env,
                                  "rgn/internal/jni/navigation/regional/NativeRegionalGuide",
                                  "(J)V",
                                  address));
                          })
                    : output(nullptr);
            Call::current()->resultOwnsCause(cause);
            return result;
        };
        const auto report = value.report;
        if (report.status != rgn::SearchStatus::found || !value.query)
            return finish(Code::refused);
        if (!report.pathSize)
            return finish(Code::invalid);
        Record caps(*env, limits);
        const auto bytes = generated::countValue<std::size_t>(caps.wide("maximumBytes"));
        if (generated::countValue<std::size_t>(caps.wide("maximumControlBytes"))
                < sizeof(regional::GuidePeer)
            || report.pathSize > bytes / sizeof(rgn::SearchPathStep))
            return finish(Code::memoryLimit);
        if (!value.sourceMatches)
            return finish(Code::invalid);
        try {
            owner = std::make_unique<regional::GuidePeer>(
                *env,
                source,
                bytes,
                generated::countValue<std::size_t>(caps.wide("maximumCallbackBytes")));
            // N steps: O(N) native copy ONCE under the original query grant and
            // explicit snapshot PMR cap. No Java path projection, query/graph
            // copy or new grant. Refinements then borrow this same span in O(1).
            // Solver retained state, callback/VM and fixed controls are excluded.
            owner->path.resize(report.pathSize);
            const auto copied = value.query->copyPath(owner->path);
            owner->report = raw::detail::path(handle, source).report;
            if (copied != rgn::SearchCopyStatus::copied)
                return finish(copied == rgn::SearchCopyStatus::stale       ? Code::stale
                              : copied == rgn::SearchCopyStatus::workLimit ? Code::workLimit
                                                                           : Code::refused);
            if (owner->report.status != rgn::SearchStatus::found
                || owner->report.pathSize != owner->path.size()
                || owner->report.revision != report.revision || owner->report.cost != report.cost
                || owner->topology.revision() != report.revision)
                return finish(Code::stale);
            return finish(Code::ready);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish(Code::memoryLimit);
        } catch (const std::bad_alloc&) {
            return finish(Code::allocationFailure);
        }
    });
}

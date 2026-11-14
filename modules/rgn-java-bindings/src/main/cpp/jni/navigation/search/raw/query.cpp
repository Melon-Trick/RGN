// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "source.h"
#include "detail/path.h"
#include "raw_values.h"
#include "incremental_values.h"
#include "../../../support/text.h"
#include <limits>
#include <vector>
namespace rgn_java::jni::navigation::raw {
using Code = factory::OperationStatus;
using Phase = rgn::SearchStatus;
class Peer {
public:
    Peer(RegistryPeer selected, Limits input, bool incremental)
        : registry(std::move(selected)), limits(input),
          grant(std::make_unique<rgn::WorkBudget>(input.work)),
          output(input.maximumOutputBytes, *std::pmr::new_delete_resource()),
          isIncremental(incremental) {}
    void capture(bool terminal = true) {
        auto* call = Call::current();
        if (call->failed()) {
            if (terminal)
                fault = Phase::callbackFailure;
            if (!cause && call->cause())
                cause.emplace(call->environment(), call->cause());
        }
    }
    rgn::SearchReport stat() const noexcept {
        auto result = query ? query->report() : rgn::SearchReport{};
        if (!query)
            result.statistics.work = grant->used();
        if (fault) {
            result.status = *fault;
            result.pathSize = 0;
        }
        return result;
    }
    rgn::IncrementalSearchReport inc() const noexcept {
        auto result = session ? session->report() : rgn::IncrementalSearchReport{};
        if (fault) {
            result.search.status = *fault;
            result.search.pathSize = 0;
        }
        return result;
    }
    Metrics metrics() const noexcept {
        return {grant->used(),
                output.peak(),
                sizeof(Peer) + (isIncremental ? sizeof(Graph) : sizeof(Space))
                    + sizeof(rgn::WorkBudget) + (uncertainGrant ? sizeof(rgn::WorkBudget) : 0),
                wireBytes};
    }
    jobject error() const noexcept {
        return cause ? cause->get() : nullptr;
    }
    RegistryPeer registry;
    const Limits limits;
    std::size_t wireBytes{};
    std::unique_ptr<rgn::WorkBudget> grant, uncertainGrant;
    std::shared_ptr<Space> space;
    std::shared_ptr<Graph> graph, uncertainGraph;
    rgn::QuotaResource output;
    std::optional<GlobalReference> cause;
    std::optional<Phase> fault;
    const bool isIncremental;
    // Algorithms retire before EVERY source/grant/resource they can borrow.
    std::unique_ptr<rgn::SearchQuery> query;
    std::unique_ptr<rgn::IncrementalSearchSession> session;
};
bool ownerCallActive() noexcept {
    return support::OwnerCallGuard::busy();
}
Controls controls() noexcept {
    return {sizeof(Peer), sizeof(Space), sizeof(Graph), sizeof(rgn::WorkBudget)};
}
namespace {
Code operation(Phase phase) {
    return phase == Phase::noPath ? Code::ready : factory::operationStatus(phase);
}
Peer& peer(Handle handle, bool incremental) {
    if (!handle.value || handle.value->isIncremental != incremental)
        throw std::invalid_argument("Wrong raw query family");
    return *handle.value;
}
jobject staticReport(JNIEnv& env, Peer& value, Code code = Code::ready) {
    value.capture();
    auto search = value.stat();
    return values::copyValue(env,
                             StaticReport{code == Code::ready ? operation(search.status) : code,
                                          search,
                                          value.metrics(),
                                          value.error()});
}
jobject incrementalReport(JNIEnv& env, Peer& value, Code code = Code::ready, bool terminal = true) {
    value.capture(terminal);
    auto search = value.inc();
    return values::copyValue(
        env,
        IncrementalReport{code == Code::ready ? operation(search.search.status) : code,
                          search,
                          value.metrics(),
                          value.error()});
}
jobject finish(JNIEnv& env, jobject result) {
    // Only an entirely constructed Java result may take ownership of this cause.
    auto* call = Call::current();
    call->resultOwnsCause(call->cause());
    return result;
}
jobject build(JNIEnv& env, std::unique_ptr<Peer> value, Code failure, bool incremental) {
    const auto facts =
        value
            ? (incremental ? incrementalReport(env, *value, failure)
                           : staticReport(env, *value, failure))
            : (incremental ? values::copyValue(
                                 env, IncrementalReport{failure, {}, {}, Call::current()->cause()})
                           : values::copyValue(
                                 env, StaticReport{failure, {}, {}, Call::current()->cause()}));
    // A real failed query remains an inspectable owner, not a valid route.
    // Its report already contains the cause; publication still transfers only
    // after the complete Java result has been constructed successfully.
    const bool admitted =
        value && (incremental ? static_cast<bool>(value->session) : static_cast<bool>(value->query))
        && (incremental ? !value->graph->invalidMetadata() : !value->space->invalidMetadata());
    const auto life = value && value->registry.mutableState
                          ? factory::lifecycle(value->registry.mutableState)
                          : nullptr;
    auto complete = [&](jobject owner) {
        return construct(
            env,
            incremental ? "rgn/internal/jni/navigation/search/NativeRawQuery$IncrementalBuild"
                        : "rgn/internal/jni/navigation/search/NativeRawQuery$StaticBuild",
            incremental
                ? "(Lrgn/internal/jni/navigation/search/RawValues$IncrementalReport;Ljava/util/Optional;)V"
                : "(Lrgn/internal/jni/navigation/search/RawValues$StaticReport;Ljava/util/Optional;)V",
            facts,
            optional(env, owner));
    };
    auto result =
        admitted ? publishPeer(env,
                               std::move(value),
                               [&](jlong address) {
                                   return complete(construct(
                                       env,
                                       "rgn/internal/jni/navigation/search/NativeRawQuery",
                                       "(JLrgn/internal/jni/navigation/search/FactoryLifecycle;)V",
                                       address,
                                       life));
                               })
                 : complete(nullptr);
    // On rejected creation, mandatory state retirement precedes cause release.
    value.reset();
    return finish(env, result);
}
Code created(rgn::SearchCreationStatus value) {
    switch (value) {
        case rgn::SearchCreationStatus::ready:
            return Code::ready;
        case rgn::SearchCreationStatus::unknownStrategy:
            return Code::unsupported;
        case rgn::SearchCreationStatus::allocationFailure:
            return Code::allocationFailure;
        case rgn::SearchCreationStatus::callbackFailure:
            return Code::callbackFailure;
        default:
            return Code::invalid;
    }
}
Code created(rgn::IncrementalCreationStatus value) {
    switch (value) {
        case rgn::IncrementalCreationStatus::ready:
            return Code::ready;
        case rgn::IncrementalCreationStatus::unknownStrategy:
            return Code::unsupported;
        case rgn::IncrementalCreationStatus::allocationFailure:
            return Code::allocationFailure;
        case rgn::IncrementalCreationStatus::callbackFailure:
            return Code::callbackFailure;
        default:
            return Code::invalid;
    }
}
template <class Open>
jobject open(JNIEnv& env,
             factory::CallbackInput registry,
             factory::TextInput key,
             Limits limits,
             bool incremental,
             Open&& operation) {
    return invoke<jobject>(env, [&] {
        if (limits.maximumPathSteps < 0)
            return build(env, {}, Code::invalid, incremental);
        const auto controls =
            sizeof(Peer) + (incremental ? sizeof(Graph) : sizeof(Space)) + sizeof(rgn::WorkBudget);
        if (limits.maximumControlBytes < controls
            || limits.maximumWireBytes
                   < sizeof(Limits)
                         + (incremental ? sizeof(IncrementalReport) : sizeof(StaticReport)))
            return build(env, {}, Code::memoryLimit, incremental);
        auto selected =
            registry.value
                ? readPeer<RegistryPeer>(
                      env, registry.value, "rgn/internal/jni/navigation/search/NativeRegistries")
                : RegistryPeer{};
        auto value = std::make_unique<Peer>(std::move(selected), limits, incremental);
        try {
            const auto fixed =
                sizeof(Limits) + (incremental ? sizeof(IncrementalReport) : sizeof(StaticReport));
            value->wireBytes = fixed;
            rgn::QuotaResource wire(limits.maximumWireBytes - fixed,
                                    *std::pmr::new_delete_resource());
            auto name = readText(env, key.value, limits.maximumKeyBytes, value->grant.get(), wire);
            value->wireBytes += wire.peak();
            if (name.empty())
                return build(env, std::move(value), Code::invalid, incremental);
            const auto status = operation(*value, std::string_view(name.data(), name.size()));
            return build(env, std::move(value), status, incremental);
        } catch (const TextError& error) {
            return build(env,
                         std::move(value),
                         error.failure == TextFailure::invalid     ? Code::invalid
                         : error.failure == TextFailure::workLimit ? Code::workLimit
                                                                   : Code::memoryLimit,
                         incremental);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return build(env, std::move(value), Code::memoryLimit, incremental);
        }
    });
}
template <bool incrementalQuery>
jobject query(JNIEnv& env, Handle handle, Operation op, std::uint64_t maximum) {
    return invoke<jobject>(env, [&] {
        auto& value = peer(handle, incrementalQuery);
        value.wireBytes = incrementalQuery ? sizeof(IncrementalReport) : sizeof(StaticReport);
        if (!value.fault) {
            if constexpr (incrementalQuery) {
                if (op == Operation::advance)
                    value.session->advance(maximum);
                else if (op == Operation::cancel)
                    value.session->cancel();
            } else {
                if (op == Operation::advance)
                    value.query->advance(maximum);
                else if (op == Operation::cancel)
                    value.query->cancel();
            }
        }
        return finish(env,
                      incrementalQuery ? incrementalReport(env, value) : staticReport(env, value));
    });
}
template <bool incrementalQuery>
jobject copy(JNIEnv& env, Handle handle) {
    return invoke<jobject>(env, [&] {
        auto& value = peer(handle, incrementalQuery);
        value.wireBytes = (incrementalQuery ? sizeof(IncrementalReport) : sizeof(StaticReport))
                          + sizeof(std::size_t);
        value.capture();
        auto before = incrementalQuery ? value.inc().search : value.stat();
        const auto required = before.pathSize;
        auto code = Code::refused;
        std::pmr::vector<rgn::SearchPathStep> path(&value.output);
        if (before.status == Phase::found) {
            // P steps: O(P) native staging plus Java projection; O(P) temporary
            // native payload under output cap. No partial list or credit renewal.
            const auto fixed = value.wireBytes;
            if (required > static_cast<std::size_t>(value.limits.maximumPathSteps)
                || value.limits.maximumWireBytes < fixed
                || required > (value.limits.maximumWireBytes - fixed) / sizeof(rgn::SearchPathStep))
                code = Code::memoryLimit;
            else
                try {
                    path.resize(required);
                    value.wireBytes += required * sizeof(rgn::SearchPathStep);
                    const auto copied = incrementalQuery ? value.session->copyPath(path)
                                                         : value.query->copyPath(path);
                    code = copied == rgn::SearchCopyStatus::copied      ? Code::ready
                           : copied == rgn::SearchCopyStatus::workLimit ? Code::workLimit
                           : copied == rgn::SearchCopyStatus::stale     ? Code::stale
                                                                        : Code::refused;
                } catch (const rgn::QuotaResource::LimitExceeded&) {
                    code = Code::memoryLimit;
                } catch (const std::bad_alloc&) {
                    code = Code::allocationFailure;
                }
        }
        value.capture();
        if (value.fault)
            code = operation(*value.fault);
        auto list = construct(env,
                              "java/util/ArrayList",
                              "(I)V",
                              static_cast<jint>(code == Code::ready ? path.size() : 0));
        auto type = checked(env, env.FindClass("java/util/ArrayList"));
        auto add = checked(env, env.GetMethodID(type, "add", "(Ljava/lang/Object;)Z"));
        if (code == Code::ready)
            for (const auto& step : path) {
                LocalFrame item(env, 32);
                checked(env, item.valid());
                env.CallBooleanMethod(list, add, values::copyValue(env, step));
                pending(env);
            }
        auto facts =
            incrementalQuery ? incrementalReport(env, value, code) : staticReport(env, value, code);
        auto result = construct(
            env,
            incrementalQuery ? "rgn/internal/jni/navigation/search/NativeRawQuery$IncrementalCopy"
                             : "rgn/internal/jni/navigation/search/NativeRawQuery$StaticCopy",
            incrementalQuery
                ? "(Lrgn/internal/jni/navigation/search/RawValues$IncrementalReport;JLjava/util/List;)V"
                : "(Lrgn/internal/jni/navigation/search/RawValues$StaticReport;JLjava/util/List;)V",
            facts,
            generated::countValue(required),
            list);
        return finish(env, result);
    });
}
}
jobject openStatic(JNIEnv* env,
                   factory::CallbackInput registry,
                   factory::CallbackInput source,
                   factory::TextInput key,
                   rgn::SearchState initial,
                   rgn::SearchLimits limits,
                   Limits bounded) {
    return open(*env, registry, key, bounded, false, [&](Peer& value, std::string_view name) {
        value.space = std::make_shared<Space>(*env, source.value, bounded.maximumCallbackBytes);
        // B builtin entries/K key bytes: expected O(B+K) setup and temporary
        // payload under normal hashing, worst O(B^2*L+K) for collisions (L=max
        // key length). Integrated queries retain no map; factories transfer the
        // actual algorithm state. Allocator/VM and algorithm costs are separate.
        std::optional<rgn::SearchRegistry> integrated;
        if (!value.registry.search)
            integrated.emplace();
        const auto& selected = value.registry.search ? *value.registry.search : *integrated;
        auto built = selected.create(
            name, *value.space, initial, *value.grant, limits, *std::pmr::new_delete_resource());
        value.query = std::move(built.query);
        return created(built.status);
    });
}
jobject openIncremental(JNIEnv* env,
                        factory::CallbackInput registry,
                        factory::CallbackInput graph,
                        factory::TextInput key,
                        rgn::IncrementalSearchRequest request,
                        rgn::IncrementalSearchLimits limits,
                        Limits bounded) {
    return open(*env, registry, key, bounded, true, [&](Peer& value, std::string_view name) {
        value.graph = std::make_shared<Graph>(*env, graph.value, bounded.maximumCallbackBytes);
        std::optional<rgn::IncrementalSearchRegistry> integrated;
        if (!value.registry.repair)
            integrated.emplace();
        const auto& selected = value.registry.repair ? *value.registry.repair : *integrated;
        auto built = selected.create(
            name, value.graph, request, limits, *value.grant, *std::pmr::new_delete_resource());
        value.session = std::move(built.session);
        return created(built.status);
    });
}
jobject staticQuery(JNIEnv* env, Handle handle, Operation op, std::uint64_t max) {
    return query<false>(*env, handle, op, max);
}
jobject incrementalQuery(JNIEnv* env, Handle handle, Operation op, std::uint64_t max) {
    return query<true>(*env, handle, op, max);
}
jobject copyStatic(JNIEnv* env, Handle handle) {
    return copy<false>(*env, handle);
}
jobject copyIncremental(JNIEnv* env, Handle handle) {
    return copy<true>(*env, handle);
}
jobject mutate(JNIEnv* env,
               Handle handle,
               incremental::Operation op,
               factory::CallbackInput graph,
               factory::CallbackInput changes,
               rgn::IncrementalSearchRequest request,
               std::uint64_t work) {
    return invoke<jobject>(*env, [&] {
        auto& value = peer(handle, true);
        value.wireBytes =
            sizeof(IncrementalReport) + sizeof(rgn::IncrementalSearchRequest) + sizeof(work);
        const auto complete = [&](rgn::IncrementalSearchUpdate update, Code code) {
            value.capture(update.accepted());
            if (Call::current()->failed()) {
                code = Code::callbackFailure;
                update.problem = Phase::callbackFailure;
            }
            auto facts = incrementalReport(*env, value, code, false);
            auto result = construct(
                *env,
                "rgn/internal/jni/navigation/search/NativeRawQuery$Mutation",
                "(Lrgn/support/Status;Lrgn/navigation/search/IncrementalQuery$Disposition;Lrgn/navigation/search/SearchQuery$Phase;JLrgn/internal/jni/navigation/search/RawValues$IncrementalReport;)V",
                values::copyValue(*env, code),
                incremental::values::copyValue(*env, update.status),
                values::copyValue(*env, update.problem),
                generated::countValue(update.work),
                facts);
            return finish(*env, result);
        };
        if (value.fault)
            return complete({rgn::IncrementalUpdateStatus::terminal, *value.fault, 0},
                            operation(*value.fault));
        const auto current = value.metrics().controlBytes;
        const auto extra =
            sizeof(rgn::WorkBudget) + (op == incremental::Operation::update ? sizeof(Graph) : 0);
        if (value.limits.maximumControlBytes < current
            || value.limits.maximumControlBytes - current < extra)
            return complete({rgn::IncrementalUpdateStatus::refused, Phase::memoryLimit, 0},
                            Code::memoryLimit);
        auto next = std::make_unique<rgn::WorkBudget>(work);
        std::shared_ptr<Graph> candidate = value.graph;
        rgn::IncrementalSearchUpdate update;
        bool entered = false;
        try {
            if (op == incremental::Operation::update) {
                auto batch =
                    readPeer<ChangesPeer>(
                        *env, changes.value, "rgn/internal/jni/navigation/search/NativeChanges")
                        .value;
                candidate =
                    std::make_shared<Graph>(*env, graph.value, value.limits.maximumCallbackBytes);
                entered = true;
                update = value.session->update(candidate, batch, request, *next);
            } else {
                entered = true;
                if (op == incremental::Operation::reanchor)
                    update = value.session->reanchor(request, *next);
                else
                    update = value.session->refresh(request, *next);
            }
        } catch (...) {
            // O(1) uncertain grant/source pins. An opaque descendant may
            // already borrow them; keep them until the terminal session dies.
            if (entered) {
                value.uncertainGrant = std::move(next);
                value.uncertainGraph = candidate;
                value.fault = Phase::callbackFailure;
            }
            throw;
        }
        if (update.accepted()) {
            value.grant = std::move(next);
            value.graph = std::move(candidate);
        }
        auto code = update.accepted() ? Code::ready : factory::operationStatus(update.problem);
        return complete(update, code);
    });
}
jobject failure(JNIEnv* env, Handle handle) {
    return invoke<jobject>(*env, [&] {
        if (!handle.value)
            throw std::invalid_argument("Missing raw query");
        return optional(*env, handle.value->error());
    });
}
void destroy(JNIEnv* env, Handle handle) {
    invoke<bool>(*env, [&] {
        delete handle.value;
        return true;
    });
}
}

namespace rgn_java::jni::navigation::raw::detail {
StaticPath path(Handle handle, jobject source) {
    if (!Call::current())
        throw std::logic_error("Static path access needs its owner call");
    auto& value = peer(handle, false);
    value.capture(false);
    return {value.query.get(),
            value.grant.get(),
            value.stat(),
            value.error(),
            value.space && value.space->matchesSource(source)};
}
}

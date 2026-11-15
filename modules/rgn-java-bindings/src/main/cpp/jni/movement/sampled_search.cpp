// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "preparation.h"
#include "controls.h"
#include "model.h"
#include "values.h"
#include "../geometry/values.h"
#include "../support/sequence.h"
#include "sampled_search_controls.h"
#include "rgn_internal_jni_movement_NativeSampledSearch.h"
#include <rgn/planning/declared_movement_source.h>
#include <rgn/movement/sampled_movement.h>
#include <bit>
#include <limits>
#include <vector>

namespace rgn_java::jni::movement {
namespace {
void require(bool condition, rgn::MovementStatus status = rgn::MovementStatus::invalidInput) {
    if (!condition)
        throw PreparationRefusal{status};
}
struct InputBudget {
    std::size_t remaining;
    void charge(std::size_t count, std::size_t width) {
        require(count <= remaining / width, rgn::MovementStatus::memoryLimit);
        remaining -= count * width;
    }
};
SampledSearchControls controls() noexcept {
    return {sizeof(rgn::DeclaredMovementNode),
            sizeof(rgn::DeclaredMovementEdge),
            sizeof(rgn::DeclaredMovementModel) + sizeof(rgn::SampledMovementInput),
            sizeof(rgn::SampledMovementStep)};
}
std::size_t count(Sequence& list, jobject input) {
    const auto result = list.count(input);
    require(result >= 0);
    return static_cast<std::size_t>(result);
}
std::size_t rootBytes(const rgn::NavigationSettings& settings, std::size_t sourceBytes) {
    // O(1) technical upper bound from seven caller-owned caps, checked before
    // allocation. Every feature retains its distinct cap. Controls, model
    // payloads, conversion, JVM and allocator metadata remain separate.
    auto total = sourceBytes;
    for (const auto bytes : {settings.search.maximumBytes,
                             settings.maximumPathBytes,
                             settings.sequence.maximumRetainedBytes,
                             settings.sequence.maximumScratchBytes,
                             settings.checks.maximumBytes,
                             settings.execution.maximumSamplingBytes}) {
        require(bytes <= std::numeric_limits<std::size_t>::max() - total,
                rgn::MovementStatus::memoryLimit);
        total += bytes;
    }
    return total;
}
std::shared_ptr<rgn::MovementSource> source(JNIEnv& env,
                                            jobject declaration,
                                            navigation::PlanPeer& plan,
                                            rgn::SourceRevision revision,
                                            rgn::SourceRevision world,
                                            rgn::MovementBody body,
                                            std::size_t maximumBytes) {
    Record input(env, declaration);
    Record limits(env,
                  input.object("limits", "Lrgn/navigation/search/SampledSearchRequest$Limits;"));
    Record sequence(env, limits.object("sequence", "Lrgn/movement/preparation/PreparationLimits;"));
    const auto inputBytes = navigation::size(sequence.wide("inputBytes"));
    const auto nodesInput = input.object("nodes", "Ljava/util/List;"),
               modelsInput = input.object("moves", "Ljava/util/List;");
    Sequence list(env);
    const auto nodeCount = count(list, nodesInput), modelCount = count(list, modelsInput);
    require(nodeCount <= navigation::size(limits.wide("sourceStates"))
                && modelCount <= navigation::size(sequence.wide("movementChoices")),
            rgn::MovementStatus::memoryLimit);
    InputBudget budget{inputBytes};
    const auto fixed = controls();
    budget.charge(nodeCount, fixed.nodeBytes);
    budget.charge(modelCount, fixed.modelBytes);
    require(plan.work.consume(nodeCount) && plan.work.consume(modelCount),
            rgn::MovementStatus::workLimit);
    const auto nodeType =
        checked(env, env.FindClass("rgn/navigation/search/SampledSearchRequest$Node"));
    const auto edgeType =
        checked(env, env.FindClass("rgn/navigation/search/SampledSearchRequest$Edge"));
    const auto traceType = checked(env, env.FindClass("rgn/movement/SampledMovement"));
    std::size_t edgeCount{};
    for (std::size_t index = 0; index < nodeCount; ++index) {
        LocalFrame frame(env, 16);
        if (!frame.valid())
            throw JavaException{};
        const auto row = list.at(nodesInput, static_cast<jint>(index));
        requireInstance(env, row, nodeType);
        Record node(env, row);
        const auto size = count(list, node.object("edges", "Ljava/util/List;"));
        budget.charge(size, fixed.edgeBytes);
        require(plan.work.consume(size), rgn::MovementStatus::workLimit);
        require(size <= std::numeric_limits<std::size_t>::max() - edgeCount,
                rgn::MovementStatus::memoryLimit);
        edgeCount += size;
    }
    for (std::size_t index = 0; index < modelCount; ++index) {
        LocalFrame frame(env, 16);
        if (!frame.valid())
            throw JavaException{};
        const auto row = list.at(modelsInput, static_cast<jint>(index));
        requireInstance(env, row, traceType);
        Record trace(env, row);
        budget.charge(navigation::size(trace.wide("maximumBytes")), 1);
    }
    rgn::QuotaResource conversion(inputBytes, *std::pmr::new_delete_resource());
    std::pmr::vector<rgn::DeclaredMovementNode> nodes(&conversion);
    std::pmr::vector<rgn::DeclaredMovementEdge> edges(&conversion);
    std::pmr::vector<rgn::DeclaredMovementModel> models(&conversion);
    nodes.reserve(nodeCount);
    edges.reserve(edgeCount);
    models.reserve(modelCount);
    // N nodes/E edges/M models/S ticks: O(N+E+M+S) bounded conversion/work,
    // O(N+E+M+largest trace) PMR. No model peer, Java graph or second grant.
    // Source construction and physical search are separately charged. Native
    // model payloads, fixed controls, JVM/allocator metadata are excluded.
    for (std::size_t index = 0; index < modelCount; ++index) {
        LocalFrame frame(env, 48);
        if (!frame.valid())
            throw JavaException{};
        const auto row = list.at(modelsInput, static_cast<jint>(index));
        requireInstance(env, row, traceType);
        Record trace(env, row);
        std::size_t decoded{};
        auto model = createSampledModel(env,
                                        world,
                                        body,
                                        row,
                                        navigation::size(trace.wide("maximumBytes")),
                                        budget.remaining + sizeof(rgn::SampledMovementInput),
                                        inputBytes,
                                        plan.work,
                                        conversion,
                                        decoded);
        require(bool(model.model), model.status);
        require(decoded >= sizeof(rgn::SampledMovementInput));
        budget.charge(decoded - sizeof(rgn::SampledMovementInput), 1);
        const auto ticks = trace.object("steps", "Ljava/util/List;");
        const auto tickCount = count(list, ticks);
        require(tickCount > 0
                && tickCount
                       == (decoded - sizeof(rgn::SampledMovementInput))
                              / sizeof(rgn::SampledMovementStep));
        Record last(env, list.at(ticks, static_cast<jint>(tickCount - 1)));
        models.push_back({std::move(model.model),
                          readState(env, trace.object("initial", "Lrgn/movement/State;")),
                          readState(env, last.object("terminal", "Lrgn/movement/State;")),
                          static_cast<double>(tickCount)});
    }
    for (std::size_t index = 0; index < nodeCount; ++index) {
        LocalFrame frame(env, 32);
        if (!frame.valid())
            throw JavaException{};
        const auto row = list.at(nodesInput, static_cast<jint>(index));
        requireInstance(env, row, nodeType);
        Record node(env, row);
        const auto outgoing = node.object("edges", "Ljava/util/List;");
        const auto size = count(list, outgoing);
        require(size <= edgeCount - edges.size());
        nodes.push_back(
            {readState(env, node.object("state", "Lrgn/movement/State;")), edges.size(), size});
        for (std::size_t edgeIndex = 0; edgeIndex < size; ++edgeIndex) {
            LocalFrame edgeFrame(env, 8);
            if (!edgeFrame.valid())
                throw JavaException{};
            const auto edge = list.at(outgoing, static_cast<jint>(edgeIndex));
            requireInstance(env, edge, edgeType);
            Record value(env, edge);
            const auto target = value.integer("target"), model = value.integer("moveIndex");
            require(target >= 0 && model >= 0);
            edges.push_back(
                {{static_cast<std::uint64_t>(target)}, static_cast<std::size_t>(model)});
        }
        require(count(list, outgoing) == size);
    }
    require(count(list, nodesInput) == nodeCount && count(list, modelsInput) == modelCount
            && edges.size() == edgeCount);
    auto built = rgn::makeDeclaredMovementSource(revision,
                                                 body,
                                                 nodes,
                                                 edges,
                                                 models,
                                                 std::min(budget.remaining, maximumBytes),
                                                 plan.work,
                                                 plan.memory);
    require(bool(built.source), built.status);
    return std::move(built.source);
}
}
}
using namespace rgn_java::jni;
namespace movement = rgn_java::jni::movement;
namespace navigation = rgn_java::jni::navigation;
JNIEXPORT jobject JNICALL
Java_rgn_internal_jni_movement_NativeSampledSearch_controlsValue(JNIEnv* env, jclass) {
    return invoke<jobject>(*env, [&] { return generated::copyValue(*env, movement::controls()); });
}
JNIEXPORT jobject JNICALL Java_rgn_internal_jni_movement_NativeSampledSearch_openValue(
    JNIEnv* env, jclass, jobject declaration, jobject world) {
    return invoke<jobject>(*env, [&] {
        std::unique_ptr<navigation::PlanPeer> plan;
        const auto finish = [&](rgn::NavigationProblem problem) {
            return navigation::publishPlan(*env, problem, std::move(plan));
        };
        try {
            Record input(*env, declaration);
            Record limits(
                *env,
                input.object("limits", "Lrgn/navigation/search/SampledSearchRequest$Limits;"));
            Record sequence(
                *env, limits.object("sequence", "Lrgn/movement/preparation/PreparationLimits;"));
            const auto revision =
                movement::readRevision(*env, input.object("request", "Lrgn/support/Revision;"));
            const auto sourceRevision =
                movement::readRevision(*env, input.object("world", "Lrgn/support/Revision;"));
            const auto body = rgn::MovementBody{std::bit_cast<std::uint64_t>(input.wide("body"))};
            movement::require(
                revision.identity && revision.revision && sourceRevision.identity
                && sourceRevision.revision && body.value
                && geometry::vector(*env, input.object("gravity", "Lrgn/geometry/Vec3;")).finite());
            Sequence list(*env);
            const auto nodeInput = input.object("nodes", "Ljava/util/List;");
            const auto count = movement::count(list, nodeInput);
            const auto start = input.integer("start"), goal = input.integer("goal");
            movement::require(start >= 0 && goal >= 0 && static_cast<std::size_t>(start) < count
                              && static_cast<std::size_t>(goal) < count);
            const auto strategy =
                input.object("strategy", "Lrgn/navigation/search/SearchStrategy;");
            std::string key;
            if (enumMatches(*env,
                            strategy,
                            "rgn/navigation/search/SearchStrategy",
                            "A_STAR",
                            "Lrgn/navigation/search/SearchStrategy;"))
                key = rgn::searchAlgorithms::aStar;
            else if (enumMatches(*env,
                                 strategy,
                                 "rgn/navigation/search/SearchStrategy",
                                 "DIJKSTRA",
                                 "Lrgn/navigation/search/SearchStrategy;"))
                key = rgn::searchAlgorithms::dijkstra;
            else
                movement::require(false);
            const auto execution = movement::executionSettings(
                *env,
                input.object("settings", "Lrgn/movement/preparation/PreparationSettings;"),
                navigation::size(sequence.wide("samplingBytes")));
            const rgn::NavigationSettings settings{
                key,
                {navigation::size(limits.wide("searchStates")),
                 navigation::size(limits.wide("queueEntries")),
                 navigation::size(limits.wide("searchBytes"))},
                {navigation::size(sequence.wide("checkBytes")),
                 execution.positionTolerance,
                 execution.velocityTolerance},
                {navigation::size(sequence.wide("sequencePhases")),
                 navigation::size(sequence.wide("sequenceScratchBytes")),
                 navigation::size(sequence.wide("sequenceBytes"))},
                execution,
                navigation::size(limits.wide("pathBytes"))};
            const auto sourceBytes = navigation::size(limits.wide("sourceBytes"));
            plan = std::make_unique<navigation::PlanPeer>(
                std::make_shared<movement::World>(*env, world),
                navigation::size(sequence.wide("work")),
                movement::rootBytes(settings, sourceBytes));
            auto source = movement::source(
                *env, declaration, *plan, revision, sourceRevision, body, sourceBytes);
            const auto config = rgn::NavigationConfigurationBuilder()
                                    .common(settings, revision)
                                    .requestPolicy({})
                                    .resolve(revision, key.size());
            movement::require(bool(config.configuration));
            rgn::WorkContext context{plan->work, plan->memory};
            auto initial = source->state({static_cast<std::uint64_t>(start)}, context);
            auto terminal = source->state({static_cast<std::uint64_t>(goal)}, context);
            movement::require(initial.status == rgn::SearchSourceStatus::ready
                                  && terminal.status == rgn::SearchSourceStatus::ready,
                              plan->work.exhausted() ? rgn::MovementStatus::workLimit
                                                     : rgn::MovementStatus::invalidInput);
            const rgn::SearchRegistry registry;
            auto built =
                rgn::NavigationBuilder()
                    .body(body, plan->world->value())
                    .configuration(*config.configuration)
                    .search(registry)
                    .source(std::move(source),
                            {static_cast<std::uint64_t>(start)},
                            {static_cast<std::uint64_t>(goal)})
                    .build(*initial.state, *terminal.state, revision, plan->work, plan->memory);
            plan->value = std::move(built.plan);
            return finish(built.problem);
        } catch (const movement::PreparationRefusal& error) {
            rgn::NavigationProblem problem{rgn::NavigationIssue::movement};
            problem.movement = error.status;
            return finish(problem);
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            return finish({rgn::NavigationIssue::memoryLimit});
        } catch (const std::bad_alloc&) {
            return finish({rgn::NavigationIssue::allocationFailure});
        }
    });
}

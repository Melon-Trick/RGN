// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "steering_program.h"
#include "plan.h"
#include <rgn/support/quota_resource.h>
#include <limits>
#include <thread>

struct RgnSteeringProgram {
    const std::thread::id owner{std::this_thread::get_id()};
    const rgn::SteeringProgram value;
    explicit RgnSteeringProgram(rgn::SteeringProgram program) : value(std::move(program)) {}
};

namespace rgn_java::steering_wire {
using namespace rgn;
RgnSteeringProgram* shareProgram(const SteeringProgram& value) {
    return new RgnSteeringProgram(value);
}
RgnStatus copyChoice(const RgnSteeringChoice& input,
                     std::optional<SteeringChoice>& output) noexcept {
    if (bool(input.recipe) == bool(input.program))
        return rgnInvalid;
    if (input.recipe)
        return copyRecipe(input.recipe, output);
    if (input.program->owner != std::this_thread::get_id())
        return rgnWrongThread;
    // O(1) shared immutable choice, no traversal of nodes/recipe keys. Refcount,
    // allocator metadata and last-owner retirement remain external costs.
    output = input.program->value;
    return rgnReady;
}
RgnStatus borrowProgram(const RgnSteeringProgram* handle, const SteeringProgram*& output) noexcept {
    output = nullptr;
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle)
        return rgnInvalid;
    if (handle->owner != std::this_thread::get_id())
        return rgnWrongThread;
    output = &handle->value;
    return rgnReady;
}
ProgramSource::ProgramSource(const RgnSteeringProgramObservations* value) noexcept {
    if (value)
        value_ = *value;
}
ProgramSource::ProgramSource(const RgnSteeringDataSource* value) noexcept {
    if (value)
        value_ = *value;
}
ProgramSource::operator bool() const noexcept {
    return value_.index() != 0;
}
bool ProgramSource::validCount() const noexcept {
    const auto* legacy = std::get_if<RgnSteeringProgramObservations>(&value_);
    return !legacy || legacy->choiceCount <= SIZE_MAX;
}
bool ProgramSource::callable() const noexcept {
    if (const auto* legacy = std::get_if<RgnSteeringProgramObservations>(&value_))
        return legacy->acquire != nullptr;
    const auto* source = std::get_if<RgnSteeringDataSource>(&value_);
    return source && source->acquire;
}
std::size_t ProgramSource::choices(const SteeringProgram& program) const noexcept {
    const auto* legacy = std::get_if<RgnSteeringProgramObservations>(&value_);
    return legacy ? static_cast<std::size_t>(legacy->choiceCount) : program.statistics().choices;
}
RgnStatus ProgramSource::acquire(std::size_t branch,
                                 const SteeringRecipe& recipe,
                                 std::uint64_t remaining,
                                 std::uint64_t* spent,
                                 RgnSteeringIssue* issue,
                                 RgnSteeringExtendedComposition* output) const {
    if (const auto* legacy = std::get_if<RgnSteeringProgramObservations>(&value_))
        return legacy->acquire(legacy->user, branch, remaining, spent, issue, output);
    const auto& source = std::get<RgnSteeringDataSource>(value_);
    // Six fixed axes: O(1) borrowed metadata/stack, no second branch lookup,
    // owner acquisition, key scan or allocation. Keys remain native-owned;
    // user work, selected decoding and kernel/physics costs are separate.
    const auto selected = recipeInfo(recipe);
    return source.acquire(source.user, branch, &selected, remaining, spent, issue, output);
}
ProgramObservations::ProgramObservations(const RgnSteeringInput& input,
                                         ProgramSource source,
                                         const SteeringSettings* expected) noexcept
    : input_(input), source_(source), expectedSettings_(expected) {}
const RgnSteeringExtendedComposition& ProgramObservations::current() const noexcept {
    return current_;
}
namespace {
SteeringStatus callbackStatus(RgnStatus status, RgnSteeringIssue issue) noexcept {
    // S closed native statuses: O(S) on a refusal, O(1) for ready/zero issue.
    // Reuse the canonical status/issue catalogue; no duplicate error taxonomy.
    if (status == rgnReady)
        return issue ? SteeringStatus::invalidInput : SteeringStatus::ready;
    for (unsigned value = 1; value <= static_cast<unsigned>(SteeringStatus::insufficientTrail);
         ++value) {
        RgnSteeringIssue mapped{};
        const auto native = static_cast<SteeringStatus>(value);
        if (reportStatus(native, mapped) == status && mapped == issue)
            return native;
    }
    return SteeringStatus::invalidInput;
}
}
SteeringRecipeBinding
ProgramObservations::acquire(std::size_t branch, const SteeringRecipe& recipe, WorkBudget& work) {
    const auto before = work.used();
    if (!source_.callable())
        return {SteeringStatus::invalidInput, {}, 0};
    if (!work.consume(1))
        return {SteeringStatus::workLimit, {}, 0};
    uint64_t spent{};
    RgnSteeringIssue issue{};
    current_ = {};
    RgnStatus status;
    try {
        status =
            source_.acquire(branch, recipe, work.limit() - work.used(), &spent, &issue, &current_);
    } catch (...) {
        if (!work.consume(spent))
            return {SteeringStatus::workLimit, {}, work.used() - before};
        throw;
    }
    if (!work.consume(spent))
        return {SteeringStatus::workLimit, {}, work.used() - before};
    const auto decoded = callbackStatus(status, issue);
    if (decoded != SteeringStatus::ready)
        return {decoded, {}, work.used() - before};
    if (expectedSettings_ && !matchingResponseSettings(current_, *expectedSettings_))
        return {SteeringStatus::invalidSettings, {}, work.used() - before};
    // One selected fixed descriptor, O(K) charged key decoding/binding and O(1)
    // inline snapshot. Never traverse/allocate a table of inactive observations.
    // Callback work is declared/debited separately; registry/physics are later.
    auto result = bindRecipe(recipe, input_, &current_, work);
    result.work = work.used() - before;
    return result;
}
} // namespace rgn_java::steering_wire

namespace {
using namespace rgn;
using namespace rgn_java;
using namespace rgn_java::steering_wire;
}
extern "C" RgnStatus rgnSteeringProgramCreate(const RgnSteeringProgramInput* input,
                                              RgnSteeringProgram** handle,
                                              RgnSteeringProgramReport* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    output->handleBytes = sizeof(RgnSteeringProgram);
    if (!input || !input->choices || !input->choiceCount || (input->nodeCount && !input->nodes)
        || input->nodeCount > PTRDIFF_MAX / sizeof(RgnSteeringGuardNode)
        || input->choiceCount > PTRDIFF_MAX / sizeof(RgnSteeringRecipe*)
        || input->maximumGuardBytes > SIZE_MAX || input->maximumBytes > SIZE_MAX
        || input->maximumConversionBytes > SIZE_MAX || input->maximumNodes > SIZE_MAX
        || input->maximumConditions > SIZE_MAX || input->maximumDepth > SIZE_MAX
        || input->maximumChoices > SIZE_MAX)
        return rgnInvalid;
    WorkBudget work(input->work);
    QuotaResource conversion(input->maximumConversionBytes, *std::pmr::new_delete_resource());
    struct Report {
        WorkBudget& work;
        QuotaResource& memory;
        RgnSteeringProgramReport& output;
        ~Report() {
            output.work = work.used();
            output.conversionPeakBytes = memory.peak();
        }
    } report{work, conversion, *output};
    const CallGuard call;
    const auto failed = [&](SteeringStatus status) { return reportStatus(status, output->issue); };
    if (!work.consume(1))
        return rgnWorkLimit;
    if (input->choiceCount > input->maximumChoices
        || input->choiceCount - 1 > input->maximumConditions
        || input->nodeCount > input->maximumNodes)
        return failed(SteeringStatus::termLimit);
    if (input->nodeCount > input->maximumConversionBytes / sizeof(SteeringGuardNode))
        return rgnMemoryLimit;
    try {
        // Preflight every borrowed owner before native construction can fail.
        // CallGuard/thread confinement keeps these handles stable through setup.
        for (std::size_t index = 0; index < input->choiceCount; ++index) {
            if (!work.consume(1))
                return rgnWorkLimit;
            std::optional<SteeringRecipe> recipe;
            if (const auto copied = copyRecipe(input->choices[index], recipe); copied != rgnReady)
                return copied;
        }
        std::pmr::vector<SteeringGuardNode> nodes(&conversion);
        const auto status =
            readGuardNodes({input->nodes, static_cast<std::size_t>(input->nodeCount)}, nodes, work);
        if (status != SteeringStatus::ready)
            return failed(status);
        auto guards = SteeringGuardBuilder({static_cast<std::size_t>(input->maximumConditions),
                                            static_cast<std::size_t>(input->maximumNodes),
                                            static_cast<std::size_t>(input->maximumDepth),
                                            static_cast<std::size_t>(input->maximumGuardBytes)},
                                           work,
                                           *std::pmr::new_delete_resource())
                          .forest(nodes, input->choiceCount - 1)
                          .build();
        output->guardPeakBytes = guards.statistics.peakBytes;
        output->quotaControlBytes = guards.statistics.quotaControlBytes;
        if (!guards.guards)
            return failed(guards.status);
        SteeringProgramBuilder builder(*guards.guards,
                                       {static_cast<std::size_t>(input->maximumChoices),
                                        static_cast<std::size_t>(input->maximumBytes)},
                                       work,
                                       *std::pmr::new_delete_resource());
        // C fixed handle acquisitions: O(C) charged setup, O(C) native retained
        // handles. Key/guard payloads share native owners; conversion is O(N)
        // temporary quota-backed nodes and is never stored in the handle.
        for (std::size_t index = 0; index < input->choiceCount; ++index) {
            if (work.exhausted())
                break;
            std::optional<SteeringRecipe> recipe;
            const auto copied = copyRecipe(input->choices[index], recipe);
            if (copied != rgnReady)
                return copied;
            if (index + 1 == input->choiceCount)
                builder.otherwise(*recipe);
            else
                builder.when(*recipe);
        }
        auto built = builder.build();
        output->programPeakBytes = built.statistics.peakBytes;
        output->quotaControlBytes += built.statistics.quotaControlBytes;
        if (!built.program)
            return failed(built.status);
        auto result = std::make_unique<RgnSteeringProgram>(std::move(*built.program));
        output->guardResidentBytes = guards.statistics.residentBytes;
        output->programResidentBytes = built.statistics.residentBytes;
        *handle = result.release();
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return conversion.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnSteeringProgramInspect(const RgnSteeringProgram* handle,
                                               RgnSteeringProgramInfo* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    const CallGuard call;
    const auto guards = program->guards();
    *output = {program->statistics().choices,
               guards->conditions(),
               guards->statistics().nodes,
               program->statistics().maximumKeyBytes};
    return rgnReady;
}
extern "C" RgnStatus rgnSteeringProgramChoice(const RgnSteeringProgram* handle,
                                              uint64_t index,
                                              RgnSteeringRecipeInfo* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    const CallGuard call;
    if (index >= program->statistics().choices)
        return rgnAbsent;
    *output = recipeInfo(*program->choice(index));
    return rgnReady;
}
extern "C" RgnStatus rgnSteeringProgramGuard(const RgnSteeringProgram* handle,
                                             uint64_t index,
                                             RgnSteeringGuardNode* output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = {};
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    const CallGuard call;
    const auto guards = program->guards();
    if (index >= guards->statistics().nodes)
        return rgnAbsent;
    const auto& node = guards->view().nodes[index];
    *output = {node.parent,
               node.end,
               {static_cast<uint32_t>(node.predicate.support),
                bool(node.predicate.maximumSpeed),
                node.predicate.maximumSpeed.value_or(0)},
               static_cast<uint32_t>(node.kind),
               0};
    return rgnReady;
}
extern "C" RgnStatus rgnSteeringProgramShare(const RgnSteeringProgram* handle,
                                             RgnSteeringProgram** output) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!output)
        return rgnInvalid;
    *output = nullptr;
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    const CallGuard call;
    try {
        *output = shareProgram(*program);
        return rgnReady;
    } catch (const std::bad_alloc&) {
        return rgnAllocationFailure;
    } catch (...) {
        return rgnNativeFailure;
    }
}
extern "C" RgnStatus rgnSteeringProgramDestroy(RgnSteeringProgram* handle) {
    const SteeringProgram* program{};
    if (const auto status = borrowProgram(handle, program); status != rgnReady)
        return status;
    const CallGuard call;
    delete handle;
    return rgnReady;
}

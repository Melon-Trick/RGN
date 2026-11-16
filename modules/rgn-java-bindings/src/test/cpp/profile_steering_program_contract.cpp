// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <thread>

namespace {
void require(bool value, const char* message) {
    if (!value) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}
struct Sources {
    std::array<RgnSteeringRecipe*, 2> recipes{};
    RgnSteeringProgram* program{};
    explicit Sources(bool reverse = false) {
        const char* names[]{"rgn.seek", "rgn.arrive"};
        for (unsigned i = 0; i < 2; ++i) {
            RgnSteeringKey key{names[i], std::strlen(names[i])};
            RgnSteeringRecipeInput input{};
            input.linear = &key;
            input.maximumKeyBytes = 128;
            input.maximumBytes = 8192;
            input.work = 10000;
            RgnSteeringRecipeReport report{};
            require(rgnSteeringRecipeCreate(&input, &recipes[i], &report) == rgnReady, "recipe");
        }
        const RgnSteeringGuardNode node{
            0, 1, {rgnSteeringSupportPresent, 0, 0}, rgnSteeringGuardPredicate, 0};
        const RgnSteeringRecipe* choices[]{recipes[reverse ? 1 : 0], recipes[reverse ? 0 : 1]};
        const RgnSteeringProgramInput input{
            &node, choices, 1, 2, 1, 1, 1, 8192, 2, 8192, 8192, 10000};
        RgnSteeringProgramReport report{};
        require(rgnSteeringProgramCreate(&input, &program, &report) == rgnReady, "program");
    }
    void close() {
        if (program) {
            require(rgnSteeringProgramDestroy(program) == rgnReady, "close program source");
            program = nullptr;
        }
        for (auto& recipe : recipes)
            if (recipe) {
                require(rgnSteeringRecipeDestroy(recipe) == rgnReady, "close recipe source");
                recipe = nullptr;
            }
    }
    ~Sources() {
        close();
    }
};
struct Profile {
    RgnNavigationProfile* handle{};
    ~Profile() {
        close();
    }
    void close() {
        if (handle) {
            require(rgnNavigationProfileDestroy(handle) == rgnReady, "close profile");
            handle = nullptr;
        }
    }
};
struct ChoiceLayers {
    const RgnNavigationSteering* commonSettings{};
    const RgnSteeringChoice *common{}, *profile{}, *composition{};
    const RgnNavigationFollowing* commonFollowing{};
};
struct Root {
    RgnNavigationProfileInput input{};
    RgnNamedProfileMove movement{};
    RgnNavigationProfileComposition composition{
        {190, 1}, {200, 2}, {8192, 16, 32, 32, 64, 65536}, {4096, 8, 65536}, 128};
    RgnNavigationRepairSettings repair{{202, 1}, rgnDStarLite, 0, 1 << 20, 1024};
    RgnNavigationProfileOptions options{};
    bool configured{};
    Root() {
        input.profile = {200, 1};
        input.catalogue = {201, 1};
        input.strategy = rgnAStar;
        input.positionError = input.velocityError = input.timeError = 1e-6;
        input.maximumStep = .125;
        input.searchStates = 1024;
        input.queueEntries = 2048;
        input.searchBytes = 1 << 22;
        input.pathBytes = input.sequenceScratchBytes = input.sequenceBytes = 1 << 20;
        input.checkBytes = input.samplingBytes = 1 << 18;
        input.sequencePhases = 64;
        input.work = 100000;
        input.inputBytes = 262144;
        input.movementEntries = 2;
        input.movementKeyBytes = 32;
        input.catalogueBytes = input.selectionBytes = 8192;
        movement.entry.key = {"floor", 5};
        auto& model = movement.entry.movement;
        model.model = {3, 1};
        model.speed = 12;
        model.acceleration = 32;
        model.range = model.generationDistance = 8;
        model.maximumDuration = model.duration = 2;
        model.costPerSecond = 1;
        model.metric = rgnSpatial;
        model.contact = rgnContinuousSupport;
        model.endpoints = rgnSupportRequired;
        options.allowedRequestSections = rgnProfileRequestSteeringRecipe;
    }
    RgnStatus compose(const ChoiceLayers& layers,
                      Profile& output,
                      RgnNavigationCompositionReport& report,
                      const RgnNavigationSections* additions = nullptr,
                      const RgnNavigationProfilePolicies* policies = nullptr) {
        const RgnNavigationSections common{.steering = layers.commonSettings,
                                           .following = layers.commonFollowing};
        const RgnNavigationProfileSections commonInput{
            &common, 128, policies ? 8U : 0U, policies ? 65536U : 0U};
        const RgnNavigationProfileAssembly assembly{
            .input = &input,
            .catalogue = &movement,
            .catalogueCount = 1,
            .selection = &movement.entry.key,
            .selectionCount = 1,
            .options = &options,
            .composition = configured ? nullptr : &composition,
            .common = layers.commonSettings || layers.commonFollowing ? &commonInput : nullptr,
            .additions = additions,
            .commonChoice = layers.common,
            .profileChoice = layers.profile,
            .compositionChoice = layers.composition,
            .maximumFollowingCandidates = policies ? 8U : 0U,
            .maximumFollowingBytes = policies ? 65536U : 0U};
        return policies ? rgnNavigationProfileAssembleWithPolicies(
                              &assembly, nullptr, policies, &output.handle, &report)
                        : rgnNavigationProfileAssemble(&assembly, &output.handle, &report);
    }
};
const RgnNavigationSteering settings{3, 8, .1, 1, 4, 65536};
struct Inspection {
    RgnNavigationSectionInfo values{};
    RgnSteeringRecipe* recipe{};
    RgnSteeringProgram* program{};
    explicit Inspection(const Profile& profile, unsigned repair = 0) {
        require(rgnNavigationProfileInspectSectionsWithChoice(
                    profile.handle, repair, &values, &recipe, &program)
                    == rgnReady,
                "inspect all sections and native choice");
    }
    ~Inspection() {
        if (recipe)
            require(rgnSteeringRecipeDestroy(recipe) == rgnReady, "close inspected recipe");
        if (program)
            require(rgnSteeringProgramDestroy(program) == rgnReady, "close inspected program");
    }
    bool fixed(std::string_view key) const {
        RgnSteeringRecipeInfo info{};
        return recipe && !program && rgnSteeringRecipeInspect(recipe, &info) == rgnReady
               && std::string_view(info.linear.data, info.linear.bytes) == key;
    }
    bool conditional(std::string_view first = "rgn.seek") const {
        RgnSteeringRecipeInfo info{};
        return program && !recipe && rgnSteeringProgramChoice(program, 0, &info) == rgnReady
               && std::string_view(info.linear.data, info.linear.bytes) == first;
    }
};
RgnStatus request(const Profile& parent,
                  const RgnSteeringChoice* choice,
                  Profile& child,
                  RgnNavigationSectionReport& report,
                  const RgnNavigationSections& sections = {},
                  uint64_t work = 8192,
                  bool repair = false,
                  uint32_t followingProgram = 0) {
    RgnNavigationRequest navigation{};
    navigation.revision = {203, 1};
    if (repair)
        navigation.repairRevision = {204, 1};
    RgnNavigationSectionLimits limits{{{work, 128, 4, 64, 4, 8}, 4096, 32768}, 8192};
    return followingProgram ? rgnNavigationProfileResolveSectionsWithPolicies(parent.handle,
                                                                              &navigation,
                                                                              &sections,
                                                                              nullptr,
                                                                              &limits,
                                                                              choice,
                                                                              followingProgram,
                                                                              &child.handle,
                                                                              &report)
                            : rgnNavigationProfileResolveSectionsWithChoice(parent.handle,
                                                                            &navigation,
                                                                            &sections,
                                                                            nullptr,
                                                                            &limits,
                                                                            choice,
                                                                            &child.handle,
                                                                            &report);
}
void followingProgram() {
    Sources source;
    const RgnSteeringChoice program{nullptr, source.program};
    const std::array weights{1., .5, 0.};
    RgnNavigationFollowing following{};
    following.weights = weights.data();
    following.weightCount = weights.size();
    following.lookAheadDistance = 1;
    following.maximumPhaseCost = 64;
    following.maximumLookAheadPhases = 2;
    following.maximumModels = 4;
    following.maximumFixedJunctions = 8;
    following.maximumCandidates = 3;
    following.maximumKeyBytes = 32;
    following.scratchBytes = 65536;
    following.policyBytes = 65536;
    const RgnNavigationSections selected{.steering = &settings, .following = &following};
    const RgnNavigationProfileSections profileValues{&selected, 128, 8, 65536};
    Root root;
    root.composition.setup.maximumFollowingWeights = weights.size();
    root.options.repair = &root.repair;
    root.options.allowedRequestSections = rgnProfileRequestFollowing;
    RgnNavigationCompositionReport report{};
    Profile common, profile, fluent;
    const RgnNavigationProfilePolicies commonSelection{0, 0, rgnFollowingProgramCommon, 0};
    const RgnNavigationProfilePolicies profileSelection{0, 0, rgnFollowingProgramProfile, 0};
    const RgnNavigationProfilePolicies fluentSelection{0, 0, rgnFollowingProgramComposition, 0};
    require(root.compose({&settings, &program, nullptr, nullptr, &following},
                         common,
                         report,
                         nullptr,
                         &commonSelection)
                == rgnReady,
            "common section selects conditional following");
    root.options.configuration = &profileValues;
    require(root.compose(
                {nullptr, nullptr, &program, nullptr}, profile, report, nullptr, &profileSelection)
                == rgnReady,
            "profile section selects conditional following");
    root.options.configuration = nullptr;
    require(root.compose(
                {nullptr, nullptr, nullptr, &program}, fluent, report, &selected, &fluentSelection)
                == rgnReady,
            "fluent subchain selects conditional following");
    source.close();
    for (const auto* owner : {&common, &profile, &fluent})
        for (uint32_t repair = 0; repair < 2; ++repair) {
            uint32_t enabled{};
            require(rgnNavigationProfileFollowingProgram(owner->handle, repair, &enabled)
                            == rgnReady
                        && enabled == 1 && Inspection(*owner, repair).conditional(),
                    "both native snapshots own the selected program and policy");
        }
    const RgnNavigationSections patch{.following = &following};
    RgnNavigationSectionReport requestReport{};
    Profile child;
    require(request(fluent, nullptr, child, requestReport, patch, 8192, true, 1) == rgnReady
                && (requestReport.configuration.request & rgnProfileRequestFollowing),
            "request replaces following and inherits the program");
    Profile refused;
    following.strategy = {"rgn.seek", 8};
    require(request(fluent, nullptr, refused, requestReport, patch, 8192, true, 1) == rgnInvalid
                && !refused.handle,
            "request cannot mix the fixed key and program");
}
void layers() {
    Sources source;
    const RgnSteeringChoice program{nullptr, source.program}, recipe{source.recipes[1], nullptr};
    Root root;
    root.options.repair = &root.repair;
    RgnNavigationCompositionReport report{};
    Profile common;
    require(root.compose({&settings, &program, nullptr, nullptr}, common, report) == rgnReady,
            "common program");
    Inspection first(common), repaired(common, 1);
    const auto bit = rgnProfileRequestSteeringRecipe;
    require(first.conditional() && repaired.conditional() && (first.values.origins.present & bit)
                && !(first.values.origins.profile & bit) && !(first.values.origins.request & bit)
                && first.values.steering.maximumSpeed == 3,
            "common origin and repair retain choice");
    Profile captured;
    const RgnNavigationSections empty{};
    const RgnNavigationProfileSections caps{&empty, 128, 0, 0};
    root.options.configuration = &caps;
    require(root.compose({&settings, &program, &recipe, nullptr}, captured, report) == rgnReady,
            "captured profile replacement");
    Inspection second(captured);
    require(second.fixed("rgn.arrive") && (second.values.origins.profile & bit),
            "whole fixed choice replaces program");
    // The configured terminal must preserve the same profile choice, without
    // synthesizing common/effective revisions or allocating capture/staging state.
    Root configured;
    configured.configured = true;
    RgnNavigationSections configuredValues{};
    configuredValues.steering = &settings;
    const RgnNavigationProfileSections configuredCaps{&configuredValues, 128, 0, 0};
    configured.options.configuration = &configuredCaps;
    configured.options.repair = &configured.repair;
    Profile direct;
    require(configured.compose({nullptr, nullptr, &program, nullptr}, direct, report) == rgnReady,
            "configured whole profile choice");
    Inspection configuredInfo(direct), configuredRepair(direct, 1);
    require(configuredInfo.conditional() && configuredRepair.conditional()
                && (configuredInfo.values.origins.profile & bit) && !report.captureWork,
            "configured program retains origins/repair without composition work");
    const auto configuredWork = report.work, configuredBytes = report.conversionPeakBytes;
    direct.close();
    configured.input.work = configuredWork;
    configured.input.inputBytes = configuredBytes;
    require(configured.compose({nullptr, nullptr, &program, nullptr}, direct, report) == rgnReady,
            "configured exact original grants");
    direct.close();
    --configured.input.work;
    require(configured.compose({nullptr, nullptr, &program, nullptr}, direct, report)
                    == rgnWorkLimit
                && !direct.handle,
            "configured one credit less publishes nothing");
    configured.input.work = configuredWork;
    --configured.input.inputBytes;
    require(configured.compose({nullptr, nullptr, &program, nullptr}, direct, report)
                    == rgnMemoryLimit
                && !direct.handle,
            "configured one byte less publishes nothing");
    configured.input.inputBytes = configuredBytes;
    require(configured.compose({&settings, nullptr, &program, nullptr}, direct, report)
                    == rgnInvalid
                && !direct.handle,
            "configured terminal cannot fabricate a common layer");
    root.options.configuration = nullptr;
    Profile composed;
    RgnNavigationSections additions{};
    additions.steering = &settings;
    require(root.compose({&settings, &recipe, nullptr, &program}, composed, report, &additions)
                == rgnReady,
            "native fluent profile program");
    Inspection third(composed);
    require(third.conditional() && (third.values.origins.profile & bit)
                && report.compositionWork >= 3,
            "composition origin and real subchain work");
    Profile inherited;
    require(root.compose({&settings, &recipe, &program, nullptr}, inherited, report) == rgnReady,
            "profile-only choice with common settings");
    Inspection fourth(inherited);
    require(fourth.conditional() && (fourth.values.origins.profile & bit),
            "profile program owns alternative");
    Profile absent;
    require(root.compose({}, absent, report) == rgnReady, "no choice remains absent");
    Inspection fifth(absent);
    require(!fifth.recipe && !fifth.program && !(fifth.values.origins.present & bit),
            "absence is not an implicit program");
}
void permissions() {
    Sources source, reversed(true);
    const RgnSteeringChoice program{nullptr, source.program}, recipe{source.recipes[1], nullptr},
        other{nullptr, reversed.program};
    Root root;
    root.options.allowedRequestSections = 0;
    RgnNavigationCompositionReport built{};
    Profile denied;
    require(root.compose({&settings, &program, nullptr, nullptr}, denied, built) == rgnReady,
            "denied root");
    Profile child;
    RgnNavigationSectionReport report{};
    require(request(denied, &recipe, child, report) == rgnRefused && !child.handle,
            "same existing external choice permission");
    root.options.allowedRequestSections = rgnProfileRequestSteeringRecipe;
    root.options.repair = &root.repair;
    Profile parent;
    require(root.compose({&settings, &program, nullptr, nullptr}, parent, built) == rgnReady,
            "permitted root");
    RgnNavigationSections changed{};
    changed.steering = &settings;
    require(request(parent, &recipe, child, report, changed, 8192, true) == rgnRefused
                && !child.handle,
            "choice permission cannot change physics");
    require(request(parent, &recipe, child, report, {}, 8192, true) == rgnReady,
            "permitted whole recipe replacement");
    Inspection selected(child), selectedRepair(child, 1), unchanged(parent);
    require(selected.fixed("rgn.arrive") && selectedRepair.fixed("rgn.arrive")
                && unchanged.conditional()
                && (report.configuration.request & rgnProfileRequestSteeringRecipe)
                && (report.repair.request & rgnProfileRequestSteeringRecipe),
            "atomic snapshots and origins");
    child.close();
    require(request(parent, &other, child, report, {}, 8192, true) == rgnReady,
            "whole program replacement");
    Inspection replaced(child);
    require(replaced.conditional("rgn.arrive"), "all program choices replaced");
    child.close();
    require(request(parent, nullptr, child, report, {}, 8192, true) == rgnReady,
            "request absence inherits");
    Inspection inherited(child);
    require(inherited.conditional()
                && !(report.configuration.request & rgnProfileRequestSteeringRecipe),
            "inherited origin retained");
    child.close();
    for (const auto invalid :
         {RgnSteeringChoice{}, RgnSteeringChoice{source.recipes[0], source.program}})
        require(request(parent, &invalid, child, report, {}, 8192, true) == rgnInvalid
                    && !child.handle,
                "empty/double record refused");
    changed = {};
    changed.steeringRecipe = source.recipes[0];
    require(request(parent, &recipe, child, report, changed, 8192, true) == rgnInvalid
                && !child.handle,
            "same-layer legacy/new collision");
    require(request(parent, &recipe, child, report) == rgnInvalid && !child.handle,
            "repair revision is never invented");
    RgnNavigationSections captured{};
    captured.steeringRecipe = source.recipes[0];
    const RgnNavigationProfileSections caps{&captured, 128, 0, 0};
    root.options.configuration = &caps;
    require(root.compose({&settings, nullptr, &program, nullptr}, child, built) == rgnInvalid
                && !child.handle,
            "captured collision");
    root.options.configuration = nullptr;
    require(root.compose({&settings, nullptr, nullptr, &program}, child, built) == rgnInvalid
                && !child.handle,
            "composition needs its steering section");
}
void ownership() {
    Sources source;
    const RgnSteeringChoice program{nullptr, source.program};
    Root root;
    Profile parent, child;
    RgnNavigationCompositionReport built{};
    require(root.compose({&settings, &program, nullptr, nullptr}, parent, built) == rgnReady,
            "owned root");
    source.close();
    RgnNavigationSectionReport report{};
    require(request(parent, nullptr, child, report) == rgnReady, "inherit after source closure");
    parent.close();
    Inspection shared(child);
    child.close();
    require(shared.conditional(), "inspected handle survives all profiles and sources");
    Profile foreign;
    Sources fresh;
    const RgnSteeringChoice selected{nullptr, fresh.program};
    require(root.compose({&settings, &selected, nullptr, nullptr}, foreign, built) == rgnReady,
            "thread fixture");
    std::thread other([&] {
        RgnNavigationSectionInfo info{};
        info.origins.present = 123;
        auto* recipe = reinterpret_cast<RgnSteeringRecipe*>(1);
        auto* conditional = reinterpret_cast<RgnSteeringProgram*>(1);
        require(rgnNavigationProfileInspectSectionsWithChoice(
                    foreign.handle, 0, &info, &recipe, &conditional)
                        == rgnWrongThread
                    && !recipe && !conditional && !info.origins.present,
                "foreign thread outputs cleared");
        require(rgnNavigationProfileDestroy(foreign.handle) == rgnWrongThread,
                "foreign close refused");
    });
    other.join();
}
void resources() {
    Sources source;
    const RgnSteeringChoice program{nullptr, source.program};
    const ChoiceLayers layers{&settings, &program, nullptr, nullptr};
    Root root;
    Profile witness;
    RgnNavigationCompositionReport report{};
    require(root.compose(layers, witness, report) == rgnReady, "resource witness");
    const auto work = report.work, peak = report.conversionPeakBytes;
    witness.close();
    root.input.work = work;
    root.input.inputBytes = peak;
    require(root.compose(layers, witness, report) == rgnReady, "exact setup work and bytes");
    witness.close();
    --root.input.work;
    require(root.compose(layers, witness, report) == rgnWorkLimit && !witness.handle,
            "one setup credit less");
    root.input.work = work;
    --root.input.inputBytes;
    require(root.compose(layers, witness, report) == rgnMemoryLimit && !witness.handle,
            "one temporary byte less");
    root.input.inputBytes = peak;
    require(root.compose(layers, witness, report) == rgnReady, "restore explicit caps");
    Profile child;
    RgnNavigationSectionReport requestReport{};
    require(request(witness, &program, child, requestReport) == rgnReady,
            "request resource witness");
    const auto requestWork = requestReport.movement.navigation.work;
    child.close();
    require(request(witness, &program, child, requestReport, {}, requestWork) == rgnReady,
            "exact request work");
    child.close();
    require(request(witness, &program, child, requestReport, {}, requestWork - 1) == rgnWorkLimit
                && !child.handle,
            "one request credit less");
    std::printf("profile program setup=%llu temporary=%llu request=%llu\n",
                static_cast<unsigned long long>(work),
                static_cast<unsigned long long>(peak),
                static_cast<unsigned long long>(requestWork));
}
struct ObservationSource {
    const Profile& profile;
    unsigned calls{};
    static RgnStatus acquire(void* user,
                             uint64_t branch,
                             const RgnSteeringRecipeInfo*,
                             uint64_t,
                             uint64_t* spent,
                             RgnSteeringIssue* issue,
                             RgnSteeringExtendedComposition* output) {
        auto& self = *static_cast<ObservationSource*>(user);
        ++self.calls;
        *spent = 1;
        *issue = 0;
        RgnNavigationSectionInfo info{};
        info.origins.present = 123;
        auto* recipe = reinterpret_cast<RgnSteeringRecipe*>(1);
        auto* program = reinterpret_cast<RgnSteeringProgram*>(1);
        require(rgnNavigationProfileInspectSectionsWithChoice(
                    self.profile.handle, 0, &info, &recipe, &program)
                        == rgnReentrant
                    && info.origins.present == 123
                    && recipe == reinterpret_cast<RgnSteeringRecipe*>(1)
                    && program == reinterpret_cast<RgnSteeringProgram*>(1),
                "nested inspection outputs untouched");
        require(rgnNavigationProfileDestroy(self.profile.handle) == rgnReentrant,
                "nested profile close refused");
        *output = {};
        output->axes.target.position = branch ? RgnVec3{0, 0, 9} : RgnVec3{9, 0, 0};
        return rgnReady;
    }
};
struct Host {
    unsigned resolves{}, validates{};
    static RgnStatus resolve(void* user,
                             const RgnSteeringLocomotion* input,
                             RgnState* endpoint,
                             uint64_t,
                             uint64_t* spent) {
        ++static_cast<Host*>(user)->resolves;
        *spent = 1;
        *endpoint = input->observed.state;
        endpoint->velocity = *input->velocity;
        endpoint->position.x +=
            (input->observed.state.velocity.x + input->velocity->x) * input->duration / 2;
        return rgnReady;
    }
    static RgnStatus validate(void* user,
                              const RgnSteeringLocomotion* input,
                              const RgnPhase*,
                              uint64_t,
                              RgnSteeringPhaseProof* proof,
                              uint64_t,
                              uint64_t* spent) {
        ++static_cast<Host*>(user)->validates;
        *spent = 1;
        *proof = {input->observed.source, rgnSteeringWholeMovement, 0};
        return rgnReady;
    }
};
void consumers() {
    Sources source;
    const RgnSteeringChoice program{nullptr, source.program}, fixed{source.recipes[0], nullptr};
    Root root;
    Profile conditional, recipe;
    RgnNavigationCompositionReport built{};
    require(root.compose({&settings, &program, nullptr, nullptr}, conditional, built) == rgnReady,
            "consumer program profile");
    require(root.compose({&settings, &fixed, nullptr, nullptr}, recipe, built) == rgnReady,
            "consumer fixed profile");
    source.close();
    RgnNavigationSectionInfo legacy{};
    std::memset(&legacy, 0x55, sizeof legacy);
    require(rgnNavigationProfileInspectSections(conditional.handle, 0, &legacy) == rgnUnsupported,
            "legacy cannot inspect program");
    const RgnNavigationSectionInfo zero{};
    require(!std::memcmp(&legacy, &zero, sizeof legacy), "legacy refusal exposes no partial views");
    Inspection native(conditional);
    ObservationSource sourceView{conditional};
    const RgnSteeringDataSource observations{&sourceView, ObservationSource::acquire};
    const RgnSteeringEpoch epoch{{1, 1}, 2};
    RgnSteeringInput input{};
    input.configuration = {200, 2};
    input.epoch = &epoch;
    input.interval = .25;
    input.maximumSpeed = 3;
    input.maximumAcceleration = 8;
    input.slowingRadius = 1;
    input.maximumTerms = 4;
    input.maximumKeyBytes = 128;
    input.maximumConversionBytes = input.maximumScratchBytes = 8192;
    input.work = 10000;
    for (unsigned branch = 0; branch < 2; ++branch) {
        input.observed.hasSupport = branch == 0;
        input.observed.support = 8;
        RgnSteeringSelectionReport result{};
        require(
            rgnSteeringProgramComposeSource(native.program, &input, &observations, nullptr, &result)
                    == rgnReady
                && result.hasBranch && result.branch == branch && sourceView.calls == branch + 1
                && result.selected.preference.hasVelocity,
            "profile-owned program still performs native condition and steering");
    }
    RgnProfileSteeringPhaseInput phase{};
    phase.world = {190, 1};
    phase.frame = {191, 1};
    phase.execution = {192, 1};
    phase.observed.source = phase.world;
    phase.observed.body = 1;
    phase.observed.version = 1;
    phase.observed.state.hasSupport = 1;
    phase.observed.state.support = 8;
    phase.movement = {"floor", 5};
    phase.duration = .5;
    phase.work = 32768;
    phase.maximumKeyBytes = 64;
    phase.maximumMovementKeyBytes = 32;
    phase.maximumConversionBytes = 65536;
    RgnSteeringExtendedComposition intent{};
    intent.axes.target.position = {8, 0, 0};
    intent.linear = {"rgn.seek", 8};
    Host state;
    const RgnSteeringPhaseHost host{Host::resolve, Host::validate, &state};
    RgnPlan* plan{};
    RgnSteeringSelectedPhaseReport report{};
    require(rgnNavigationProfilePrepareSteeringPhase(recipe.handle,
                                                     &phase,
                                                     &intent,
                                                     nullptr,
                                                     nullptr,
                                                     &host,
                                                     nullptr,
                                                     nullptr,
                                                     nullptr,
                                                     &plan,
                                                     &report)
                    == rgnReady
                && plan && state.resolves == 1 && state.validates == 1,
            "baseline fixed profile real phase");
    require(rgnPlanDestroy(plan) == rgnReady, "close baseline phase");
    state = {};
    plan = nullptr;
    require(rgnNavigationProfilePrepareSteeringPhase(conditional.handle,
                                                     &phase,
                                                     &intent,
                                                     nullptr,
                                                     nullptr,
                                                     &host,
                                                     nullptr,
                                                     nullptr,
                                                     nullptr,
                                                     &plan,
                                                     &report)
                    != rgnReady
                && !plan && !state.resolves && !state.validates,
            "legacy intent cannot bypass configured program or create physical effects");
}
} // namespace
int main(int argc, char** argv) {
    require(argc == 2, "choose profile program category");
    const std::string_view name(argv[1]);
    if (name == "layers")
        layers();
    else if (name == "permissions")
        permissions();
    else if (name == "ownership")
        ownership();
    else if (name == "resources")
        resources();
    else if (name == "consumers")
        consumers();
    else if (name == "following")
        followingProgram();
    else
        require(false, "unknown profile program category");
    return 0;
}

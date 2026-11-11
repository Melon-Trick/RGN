// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
bool sourceApi{};
bool registryApi{};
void require(bool value, const char* message) {
    if (!value) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}
struct Registry {
    RgnSteeringRegistry* handle{};
    unsigned calls{}, fault{};
    uint64_t token{};
    Registry() {
        if (registryApi)
            open();
    }
    Registry(const Registry&) = delete;
    Registry& operator=(const Registry&) = delete;
    static RgnStatus calculate(void* user,
                               const RgnSteeringAlgorithmInput* input,
                               const RgnSteeringAlgorithmSettings* settings,
                               uint64_t token,
                               RgnSteeringAlgorithmResult* output) {
        auto& self = *static_cast<Registry*>(user);
        ++self.calls;
        self.token = token;
        require(input->epoch && input->interval > 0 && settings->maximumSpeed == 2,
                "custom phase receives normalized observation and configured limits");
        require(rgnSteeringRegistryDestroy(self.handle) == rgnReentrant,
                "phase callbacks cannot retire their borrowed registry");
        auto* untouched = reinterpret_cast<RgnPlan*>(1);
        RgnSteeringSelectedPhaseReport nested{};
        nested.branch = 123;
        require(
            rgnSteeringPrepareRegisteredPhase(nullptr,
                                              reinterpret_cast<const RgnSteeringPhaseIntent*>(1),
                                              nullptr,
                                              nullptr,
                                              &untouched,
                                              &nested)
                    == rgnReentrant
                && untouched == reinterpret_cast<RgnPlan*>(1) && nested.branch == 123,
            "registered opening refuses reentry before reading intent or outputs");
        require(rgnSteeringAlgorithmConsume(token, 1) == rgnReady,
                "phase calculation spends native work");
        if (self.fault == 1)
            (void)rgnSteeringAlgorithmConsume(token, UINT64_MAX);
        void* scratch{};
        (void)rgnSteeringAlgorithmAllocate(token, self.fault == 2 ? 1 << 20 : 16, 8, &scratch);
        if (self.fault == 3)
            throw std::runtime_error("phase algorithm failed");
        output->velocity = {2, 0, 0};
        output->hasVelocity = 1;
        return rgnReady;
    }
    void open() {
        require(!handle, "registry recreation is explicit after closure");
        const RgnSteeringRegistryInput input{2, 128, 4096};
        RgnSteeringRegistryReport report{};
        require(rgnSteeringRegistryCreate(&input, &handle, &report) == rgnReady,
                "phase registry setup");
        const RgnSteeringAlgorithmDefinition algorithm{
            this, calculate, nullptr, rgnSteeringAxisLinear, 0};
        for (const char* name : {"host.first", "host.second"}) {
            const RgnSteeringKey key{name, std::strlen(name)};
            require(rgnSteeringRegistryAdd(handle, key, &algorithm, &report) == rgnReady,
                    "phase registration");
        }
    }
    void close() {
        if (!handle)
            return;
        require(rgnSteeringRegistryDestroy(handle) == rgnReady,
                "local phase does not retain registry functions");
        handle = nullptr;
    }
    ~Registry() {
        close();
    }
};
struct Program {
    RgnSteeringProgram* handle{};
    explicit Program(const RgnSteeringRegistry* registry = nullptr) {
        std::array<RgnSteeringRecipe*, 2> owned{};
        const char* names[]{registry ? "host.first" : "rgn.seek",
                            registry ? "host.second" : "rgn.arrive"};
        for (unsigned i = 0; i < 2; ++i) {
            const RgnSteeringKey key{names[i], std::strlen(names[i])};
            RgnSteeringRecipeInput input{};
            input.linear = &key;
            input.maximumKeyBytes = 128;
            input.maximumBytes = 8192;
            input.work = 10000;
            RgnSteeringRecipeReport report{};
            require(rgnSteeringRecipeCreateWithRegistry(&input, registry, &owned[i], &report)
                        == rgnReady,
                    "phase recipe");
        }
        const RgnSteeringGuardNode node{
            0, 1, {rgnSteeringSupportAny, 1, .5}, rgnSteeringGuardPredicate, 0};
        const RgnSteeringRecipe* choices[]{owned[0], owned[1]};
        const RgnSteeringProgramInput input{
            &node, choices, 1, 2, 1, 1, 1, 8192, 2, 8192, 8192, 10000};
        RgnSteeringProgramReport report{};
        require(rgnSteeringProgramCreate(&input, &handle, &report) == rgnReady, "phase program");
        for (auto* recipe : owned)
            require(rgnSteeringRecipeDestroy(recipe) == rgnReady, "retire recipe inputs");
    }
    void close() {
        if (handle) {
            require(rgnSteeringProgramDestroy(handle) == rgnReady, "retire program input");
            handle = nullptr;
        }
    }
    ~Program() {
        close();
    }
};
struct Host {
    RgnState terminal{};
    unsigned resolves{}, validates{}, boundaries{};
    bool blocked{}, endpointsOnly{}, wrongProof{};
    static RgnStatus resolve(void* user,
                             const RgnSteeringLocomotion* input,
                             RgnState* output,
                             uint64_t available,
                             uint64_t* spent) {
        auto& self = *static_cast<Host*>(user);
        require(available && input->velocity && input->maximumSpeed == 2,
                "configured physical limits reach host");
        ++self.resolves;
        *spent = 1;
        *output = input->observed.state;
        const auto& a = input->observed.state.velocity;
        const auto& b = *input->velocity;
        output->velocity = b;
        output->position.x += (a.x + b.x) * input->duration / 2;
        output->position.y += (a.y + b.y) * input->duration / 2;
        output->position.z += (a.z + b.z) * input->duration / 2;
        self.terminal = *output;
        return rgnReady;
    }
    static RgnStatus validate(void* user,
                              const RgnSteeringLocomotion* input,
                              const RgnPhase* phase,
                              uint64_t token,
                              RgnSteeringPhaseProof* output,
                              uint64_t available,
                              uint64_t* spent) {
        auto& self = *static_cast<Host*>(user);
        ++self.validates;
        *spent = 1;
        RgnReferenceSample sample{};
        RgnBounds bounds{};
        require(available
                    && rgnSteeringTrajectorySample(token, phase->duration / 2, &sample) == rgnReady
                    && rgnSteeringTrajectoryBounds(token, 0, phase->duration, &bounds) == rgnReady,
                "whole native trajectory available only in callback");
        *output = {input->observed.source,
                   self.endpointsOnly ? rgnSteeringEndpointsOnly : rgnSteeringWholeMovement,
                   0};
        if (self.wrongProof)
            ++output->source.revision;
        return self.blocked ? rgnCollision : rgnReady;
    }
    static RgnStatus boundary(void* user,
                              const RgnSteeringLocomotion*,
                              const RgnPhase* phase,
                              uint64_t token,
                              const RgnRevision* permit,
                              uint64_t available,
                              uint64_t* spent) {
        auto& self = *static_cast<Host*>(user);
        ++self.boundaries;
        *spent = 1;
        RgnReferenceSample sample{};
        require(available && permit->identity == 26
                    && rgnSteeringTrajectorySample(token, phase->duration, &sample) == rgnReady,
                "same physical endpoint is certified for retained boundary");
        return rgnReady;
    }
};
struct Source {
    unsigned calls{}, last{}, fault{};
    uint64_t spent{2};
    double response{.125};
    RgnStatus status{rgnReady};
    RgnSteeringIssue issue{};
    bool changeResponse{}, conflict{}, reenter{}, missingCallback{};
    RgnSteeringProgram* program{};
    RgnPlan* plan{};
    static RgnStatus acquire(void* user,
                             uint64_t branch,
                             uint64_t,
                             uint64_t* spent,
                             RgnSteeringIssue* issue,
                             RgnSteeringExtendedComposition* output) {
        auto& self = *static_cast<Source*>(user);
        ++self.calls;
        self.last = branch;
        *spent = self.spent;
        *issue = self.issue;
        require(branch < 2, "kernel selected valid branch");
        if (self.reenter) {
            auto* sourceUntouched = reinterpret_cast<RgnPlan*>(1);
            RgnSteeringSelectedPhaseReport sourceReport{};
            sourceReport.branch = 123;
            require(rgnSteeringProgramPrepareSourcePhase(
                        self.program,
                        nullptr,
                        reinterpret_cast<const RgnSteeringDataSource*>(1),
                        nullptr,
                        nullptr,
                        nullptr,
                        &sourceUntouched,
                        &sourceReport)
                            == rgnReentrant
                        && sourceUntouched == reinterpret_cast<RgnPlan*>(1)
                        && sourceReport.branch == 123,
                    "source export refuses before reading inputs or touching outputs");
            auto* untouched = reinterpret_cast<RgnPlan*>(1);
            RgnSteeringSelectedPhaseReport report{};
            report.branch = 123;
            require(
                rgnSteeringProgramPreparePhase(
                    self.program, nullptr, nullptr, nullptr, nullptr, nullptr, &untouched, &report)
                        == rgnReentrant
                    && untouched == reinterpret_cast<RgnPlan*>(1) && report.branch == 123,
                "nested new export leaves outputs untouched");
            if (self.plan)
                require(rgnPlanDestroy(self.plan) == rgnReentrant,
                        "source cannot destroy active authority");
            if (self.program)
                require(rgnSteeringProgramDestroy(self.program) == rgnReentrant,
                        "source cannot retire active handle");
        }
        if (self.fault == 1)
            throw std::bad_alloc();
        if (self.fault == 2)
            throw std::runtime_error("source failure");
        *output = {};
        output->axes.target.position = branch ? RgnVec3{8, 0, 6} : RgnVec3{8, 0, 0};
        if (self.conflict)
            output->linear = {"rgn.arrive", 10};
        if (self.changeResponse)
            output->planeResponseTime = &self.response;
        return self.status;
    }
    static RgnStatus acquireData(void* user,
                                 uint64_t branch,
                                 const RgnSteeringRecipeInfo* recipe,
                                 uint64_t remaining,
                                 uint64_t* spent,
                                 RgnSteeringIssue* issue,
                                 RgnSteeringExtendedComposition* output) {
        require(recipe && !recipe->reserved && !recipe->normalVelocity && !recipe->radial.data
                    && !recipe->tangential.data && !recipe->normal.data && !recipe->facing.data
                    && !recipe->drive.data && recipe->linear.data,
                "only selected native axes are borrowed, never a host-supplied recipe");
        require(std::string_view(recipe->linear.data, recipe->linear.bytes)
                    == (registryApi ? branch ? "host.second" : "host.first"
                        : branch    ? "rgn.arrive"
                                    : "rgn.seek"),
                "metadata matches kernel-selected recipe");
        return acquire(user, branch, remaining, spent, issue, output);
    }
    RgnSteeringProgramObservations view() {
        return {this, missingCallback ? nullptr : acquire, 2};
    }
    RgnSteeringDataSource data() {
        return {this, missingCallback ? nullptr : acquireData};
    }
};
struct Fixture {
    Registry registry;
    Program program;
    RgnMove model{};
    RgnSteeringEpoch epoch{{22, 1}, 0};
    RgnSteeringPhaseInput input{};
    RgnPlan* plan{};
    RgnNavigationProfile* profile{};
    Host host;
    Source source;
    RgnObservation current{};
    RgnSteeringBoundary boundary{{26, 1}, Host::boundary};
    explicit Fixture(bool ground) : program(registry.handle) {
        model.model = {24, 1};
        model.speed = 12;
        model.acceleration = 32;
        model.range = model.generationDistance = 8;
        model.maximumDuration = model.duration = 2;
        model.costPerSecond = 1;
        model.metric = rgnSpatial;
        model.contact = ground ? rgnContinuousSupport : rgnEndpointSupport;
        model.endpoints = ground ? rgnSupportRequired : rgnSupportForbidden;
        auto& s = input.steering;
        s.configuration = {25, 1};
        s.epoch = &epoch;
        s.interval = 1;
        s.maximumSpeed = 2;
        s.maximumAcceleration = 8;
        s.slowingRadius = 1;
        s.maximumTerms = 4;
        s.maximumKeyBytes = 128;
        s.maximumScratchBytes = 65536;
        s.maximumConversionBytes = 65536;
        s.work = 10000;
        s.observed.hasSupport = ground;
        s.observed.support = ground ? 1 : 0;
        input.world = input.observedSource = {21, 1};
        input.frame = epoch.frame;
        input.execution = {23, 1};
        input.body = input.observedBody = input.observationVersion = 1;
        input.positionError = input.velocityError = input.timeError = 1e-6;
        input.maximumStep = .25;
        input.checkBytes = input.samplingBytes = 65536;
        input.model = &model;
        current.source = input.world;
        current.body = 1;
        current.version = 1;
        current.state = s.observed;
        source.program = program.handle;
    }
    ~Fixture() {
        if (plan)
            require(rgnPlanDestroy(plan) == rgnReady, "close phase owner");
        closeProfile();
    }
    void closeProfile() {
        if (profile) {
            require(rgnNavigationProfileDestroy(profile) == rgnReady, "close profile source");
            profile = nullptr;
        }
    }
    void makeProfile(bool withProgram = true) {
        RgnNavigationProfileInput root{};
        root.profile = {200, 1};
        root.catalogue = {201, 1};
        root.strategy = rgnAStar;
        root.positionError = root.velocityError = root.timeError = 1e-6;
        root.maximumStep = .25;
        root.searchStates = 128;
        root.queueEntries = 256;
        root.searchBytes = 65536;
        root.pathBytes = 65536;
        root.checkBytes = root.samplingBytes = 65536;
        root.sequencePhases = 8;
        root.sequenceScratchBytes = root.sequenceBytes = 65536;
        root.work = 10000;
        root.inputBytes = 65536;
        root.movementEntries = 1;
        root.movementKeyBytes = 128;
        root.catalogueBytes = root.selectionBytes = 8192;
        RgnNamedProfileMove move{};
        move.entry.key = {"host", 4};
        move.entry.movement = model;
        const RgnNavigationSteering settings{2, 8, 0, 1, 4, 65536};
        const RgnSteeringChoice choice{nullptr, program.handle};
        const RgnNavigationSections common{.steering = &settings};
        const RgnNavigationProfileSections commonInput{&common, 128, 0, 0};
        const RgnNavigationProfileComposition composition{
            {190, 1}, {200, 2}, {8192, 8, 8, 8, 8, 65536}, {128, 8, 65536}, 128};
        const RgnNavigationProfileOptions options{};
        RgnNavigationCompositionReport report{};
        const RgnNavigationProfileAssembly assembly{.input = &root,
                                                    .catalogue = &move,
                                                    .catalogueCount = 1,
                                                    .selection = &move.entry.key,
                                                    .selectionCount = 1,
                                                    .options = &options,
                                                    .composition = &composition,
                                                    .common = &commonInput,
                                                    .commonChoice =
                                                        withProgram ? &choice : nullptr};
        require(rgnNavigationProfileAssemble(&assembly, &profile, &report) == rgnReady,
                "profile owns program");
    }
    RgnProfileSteeringPhaseInput profileInput() const {
        RgnProfileSteeringPhaseInput fields{};
        fields.world = input.world;
        fields.frame = input.frame;
        fields.execution = input.execution;
        fields.observed = current;
        fields.movement = {"host", 4};
        fields.duration = input.steering.interval;
        fields.work = input.steering.work;
        fields.maximumKeyBytes = 128;
        fields.maximumMovementKeyBytes = 128;
        fields.maximumConversionBytes = 65536;
        return fields;
    }
    RgnStatus prepare(bool retained,
                      RgnSteeringSelectedPhaseReport& report,
                      const RgnSteeringProgramObservations* overrideSource = nullptr,
                      const RgnSteeringResponseSettings* responses = nullptr) {
        auto observations = source.view();
        auto selectedData = source.data();
        const auto* data = overrideSource ? overrideSource : &observations;
        const RgnSteeringPhaseHost callbacks{Host::resolve, Host::validate, &host};
        if (profile) {
            auto fields = profileInput();
            if (registryApi) {
                require(!overrideSource, "registered phases use the modern source");
                const RgnSteeringPhaseIntent intent{.registry = registry.handle,
                                                    .source = &selectedData};
                return rgnNavigationProfilePrepareRegisteredSteeringPhase(profile,
                                                                          &fields,
                                                                          &intent,
                                                                          &callbacks,
                                                                          nullptr,
                                                                          nullptr,
                                                                          retained ? &boundary
                                                                                   : nullptr,
                                                                          &plan,
                                                                          &report);
            }
            if (sourceApi && !overrideSource)
                return rgnNavigationProfilePrepareSteeringProgramSourcePhase(profile,
                                                                             &fields,
                                                                             &selectedData,
                                                                             &callbacks,
                                                                             nullptr,
                                                                             nullptr,
                                                                             retained ? &boundary
                                                                                      : nullptr,
                                                                             &plan,
                                                                             &report);
            return rgnNavigationProfilePrepareSteeringProgramPhase(profile,
                                                                   &fields,
                                                                   data,
                                                                   &callbacks,
                                                                   nullptr,
                                                                   nullptr,
                                                                   retained ? &boundary : nullptr,
                                                                   &plan,
                                                                   &report);
        }
        if (registryApi) {
            require(!overrideSource, "registered phases use the modern source");
            const RgnSteeringPhaseIntent intent{.registry = registry.handle,
                                                .program = program.handle,
                                                .source = &selectedData,
                                                .responses = responses};
            return rgnSteeringPrepareRegisteredPhase(
                &input, &intent, &callbacks, retained ? &boundary : nullptr, &plan, &report);
        }
        if (sourceApi && !overrideSource)
            return rgnSteeringProgramPrepareSourcePhase(program.handle,
                                                        &input,
                                                        &selectedData,
                                                        responses,
                                                        &callbacks,
                                                        retained ? &boundary : nullptr,
                                                        &plan,
                                                        &report);
        return rgnSteeringProgramPreparePhase(program.handle,
                                              &input,
                                              data,
                                              responses,
                                              &callbacks,
                                              retained ? &boundary : nullptr,
                                              &plan,
                                              &report);
    }
    RgnStatus next(bool fromProfile,
                   bool retained,
                   RgnExecutionCommand& command,
                   RgnRevision& permit,
                   RgnSteeringSelectedPhaseReport& report) {
        auto proposed = boundary;
        ++proposed.permit.revision;
        const auto published = [&](RgnStatus status) {
            if (status == rgnReady && retained)
                boundary = proposed;
            return status;
        };
        auto observations = source.view();
        auto selectedData = source.data();
        const RgnSteeringPhaseHost callbacks{Host::resolve, Host::validate, &host};
        if (fromProfile) {
            const RgnProfileSteeringNextPhase fields{
                input.frame, input.execution, current.version, {"host", 4}, 1};
            if (registryApi) {
                const RgnSteeringPhaseIntent intent{.registry = registry.handle,
                                                    .source = &selectedData};
                return published(
                    rgnSteeringContinueRegisteredProfilePhase(plan,
                                                              &fields,
                                                              &intent,
                                                              &callbacks,
                                                              nullptr,
                                                              retained ? &proposed : nullptr,
                                                              &command,
                                                              &permit,
                                                              &report));
            }
            if (sourceApi)
                return published(
                    rgnSteeringProgramContinueSourceProfilePhase(plan,
                                                                 &fields,
                                                                 &selectedData,
                                                                 &callbacks,
                                                                 nullptr,
                                                                 retained ? &proposed : nullptr,
                                                                 &command,
                                                                 &permit,
                                                                 &report));
            return published(rgnSteeringProgramContinueProfilePhase(plan,
                                                                    &fields,
                                                                    &observations,
                                                                    &callbacks,
                                                                    nullptr,
                                                                    retained ? &proposed : nullptr,
                                                                    &command,
                                                                    &permit,
                                                                    &report));
        }
        RgnSteeringNextPhase fields{};
        fields.frame = input.frame;
        fields.execution = input.execution;
        fields.observationVersion = current.version;
        fields.duration = 1;
        fields.model = &model;
        if (registryApi) {
            const RgnSteeringPhaseIntent intent{.registry = registry.handle,
                                                .source = &selectedData};
            return published(rgnSteeringContinueRegisteredPhase(plan,
                                                                &fields,
                                                                &intent,
                                                                &callbacks,
                                                                retained ? &proposed : nullptr,
                                                                &command,
                                                                &permit,
                                                                &report));
        }
        if (sourceApi)
            return published(rgnSteeringProgramContinueSourcePhase(plan,
                                                                   &fields,
                                                                   &selectedData,
                                                                   &callbacks,
                                                                   retained ? &proposed : nullptr,
                                                                   &command,
                                                                   &permit,
                                                                   &report));
        return published(rgnSteeringProgramContinuePhase(plan,
                                                         &fields,
                                                         &observations,
                                                         &callbacks,
                                                         retained ? &proposed : nullptr,
                                                         &command,
                                                         &permit,
                                                         &report));
    }
    void
    acknowledge(const RgnExecutionCommand& command, const RgnRevision* permit, bool stop = false) {
        ++current.version;
        current.hasOwner = !stop;
        current.owner = stop ? RgnRevision{} : command.execution;
        if (stop)
            current.state.velocity = {};
        RgnExecutionReceipt receipt{};
        receipt.observation = current;
        receipt.execution = command.execution;
        receipt.sequence = command.sequence;
        receipt.disposition = rgnReceiptApplied;
        receipt.hasObservation = 1;
        RgnExecutionReport report{};
        require(rgnExecutionAcknowledgeWithBoundary(plan, &receipt, nullptr, permit, &report)
                    == rgnReady,
                "observed effect settles receipt");
        if (stop)
            require(report.authority == rgnAuthorityFree, "observed stop releases same authority");
    }
    void frontier() {
        RgnExecutionProposalDetails proposal{};
        RgnExecutionReport report{};
        RgnRevision permit{};
        require(rgnExecutionProposeWithBoundary(
                    plan, &current, .25, nullptr, &proposal, &permit, &report)
                        == rgnReady
                    && proposal.command.kind == rgnCommandBegin,
                "acquire existing authority");
        acknowledge(proposal.command, &boundary.permit);
        while (current.time < 1) {
            require(rgnExecutionProposeWithBoundary(
                        plan, &current, .25, nullptr, &proposal, &permit, &report)
                        == rgnReady,
                    "advance observed phase");
            RgnExecutionSamples samples{};
            require(
                rgnExecutionSample(plan, proposal.command.sequence, &input.world, 65536, &samples)
                    == rgnReady,
                "sample native admitted movement");
            current.state.position = samples.end.position;
            current.state.velocity = samples.end.velocity;
            current.state.hostState = samples.end.hostState;
            current.time = proposal.command.end;
            acknowledge(proposal.command, &boundary.permit);
        }
        RgnSteeringFrontier ready{};
        require(rgnSteeringReadFrontier(plan, &ready) == rgnReady && ready.observed.time == 1
                    && ready.remainingWork < input.steering.work,
                "frontier retains observed velocity and original consumed grant");
    }
    void observeStop() {
        RgnExecutionReport report{};
        RgnExecutionProposalDetails proposal{};
        RgnRevision permit{};
        require(rgnExecutionProposeWithBoundary(
                    plan, &current, .25, nullptr, &proposal, &permit, &report)
                        == rgnReady
                    && proposal.command.kind == rgnCommandInterrupt
                    && proposal.command.execution.identity == input.execution.identity
                    && proposal.command.execution.revision == input.execution.revision,
                "same authority's stop command requires observation");
        acknowledge(proposal.command, &boundary.permit, true);
    }
    void stop() {
        RgnExecutionReport report{};
        require(rgnExecutionInterrupt(plan, &report) == rgnReady, "request stop on existing owner");
        observeStop();
    }
};
void realization() {
    if (sourceApi) {
        Fixture fixture(true);
        auto data = fixture.source.data();
        RgnSteeringSelectionReport preference{};
        require(rgnSteeringProgramComposeSource(
                    fixture.program.handle, &fixture.input.steering, &data, nullptr, &preference)
                        == rgnReady
                    && preference.hasBranch && preference.branch == 0 && fixture.source.calls == 1
                    && !fixture.host.resolves && !fixture.host.validates,
                "source preference does not create a physical authority");
    }
    for (const bool ground : {false, true})
        for (const bool profile : {false, true}) {
            Fixture fixture(ground);
            if (profile)
                fixture.makeProfile();
            RgnSteeringSelectedPhaseReport report{};
            require(fixture.prepare(false, report) == rgnReady && fixture.plan
                        && report.phase.hasExecution && report.hasBranch && report.branch == 0
                        && fixture.source.calls == 1 && fixture.host.resolves == 1
                        && fixture.host.validates == 1 && !fixture.host.boundaries,
                    "standalone/profile native programme is physically admitted in Ground/Volume");
            require(fixture.host.terminal.position.x > 0 && fixture.host.terminal.velocity.x == 2,
                    "real seek/cubic movement reaches host");
        }
}
void validity() {
    if (sourceApi) {
        Fixture fixture(true);
        fixture.source.missingCallback = true;
        RgnSteeringSelectedPhaseReport report{};
        require(fixture.prepare(false, report) == rgnInvalid && !fixture.plan && report.hasBranch
                    && !fixture.source.calls && !fixture.host.resolves,
                "missing modern callback refuses selected branch without effects");
    }
    for (unsigned fault = 0; fault < 8; ++fault) {
        Fixture fixture(true);
        if (fault == 0) {
            fixture.source.status = rgnMissingData;
            fixture.source.issue = rgnSteeringMissingTargetMotion;
        }
        if (fault == 1)
            fixture.source.changeResponse = true;
        if (fault == 2)
            fixture.source.conflict = true;
        if (fault == 3)
            fixture.host.blocked = true;
        if (fault == 4)
            fixture.host.endpointsOnly = true;
        if (fault == 5)
            fixture.host.wrongProof = true;
        auto observations = fixture.source.view();
        if (fault == 6)
            observations.choiceCount = 1;
        if (fault == 7)
            observations.acquire = nullptr;
        RgnSteeringSelectedPhaseReport report{};
        const auto status = fixture.prepare(false, report, &observations);
        require(status != rgnReady && !fixture.plan && !report.phase.hasExecution,
                "refusal never publishes physical owner");
        if (fault == 6)
            require(!report.hasBranch && !fixture.source.calls, "shape checked before acquisition");
        else
            require(report.hasBranch && report.branch == 0,
                    "selected failure retains branch even without epoch");
        if (fault < 3 || fault == 7)
            require(!fixture.host.resolves && !fixture.host.validates,
                    "invalid acquired data has no physical effects");
        if (fault == 0)
            require(report.phase.preferenceStatus == rgnMissingData
                        && report.phase.preference.preference.issue
                               == rgnSteeringMissingTargetMotion
                        && !report.phase.preference.preference.hasEpoch,
                    "source diagnostics survive before epoch");
        if (fault == 1)
            require(report.phase.preference.preference.issue == rgnSteeringInvalidSettings,
                    "source cannot alter physical settings");
    }
    Fixture stale(false);
    ++stale.input.observedSource.revision;
    RgnSteeringSelectedPhaseReport report{};
    require(stale.prepare(false, report) == rgnStale && !stale.source.calls,
            "stale world refused before acquire");
    Fixture configured(true);
    const double response = .125;
    const RgnSteeringResponseSettings responses{nullptr, &response, nullptr};
    configured.source.changeResponse = true;
    require(configured.prepare(false, report, nullptr, &responses) == rgnReady && configured.plan,
            "matching explicit response is inherited without hidden settings");
}
void ownership() {
    for (const bool profile : {false, true}) {
        Fixture fixture(false);
        if (profile)
            fixture.makeProfile();
        fixture.source.reenter = true;
        RgnSteeringSelectedPhaseReport report{};
        {
            Source temporary = fixture.source;
            auto observations = temporary.view();
            require(fixture.prepare(true, report, &observations) == rgnReady
                        && temporary.calls == 1,
                    "reentrant attempts leave outer phase valid with temporary source");
        }
        fixture.source.reenter = false;
        fixture.program.close();
        fixture.source.program = nullptr;
        fixture.closeProfile();
        fixture.frontier();
        std::thread other([&] {
            RgnExecutionCommand command{};
            command.sequence = 77;
            RgnRevision permit{1, 1};
            RgnSteeringSelectedPhaseReport refused{};
            require(fixture.next(profile, true, command, permit, refused) == rgnWrongThread,
                    "foreign thread cannot continue retained authority");
        });
        other.join();
        fixture.source.plan = fixture.plan;
        fixture.source.reenter = true;
        RgnExecutionCommand command{};
        RgnRevision permit{};
        require(fixture.next(profile, true, command, permit, report) == rgnReady
                    && report.branch == 1,
                "retained programme survives all input/profile handles and callback reentrance");
        fixture.source.reenter = false;
        fixture.acknowledge(command, &fixture.boundary.permit);
        fixture.stop();
    }
}
void resources() {
    uint64_t credits{};
    {
        Fixture f(true);
        RgnSteeringSelectedPhaseReport report{};
        require(f.prepare(false, report) == rgnReady, "work witness");
        credits = report.phase.work;
    }
    for (unsigned shortage = 0; shortage < 2; ++shortage) {
        Fixture f(true);
        f.input.steering.work = credits - shortage;
        RgnSteeringSelectedPhaseReport report{};
        const auto status = f.prepare(false, report);
        require(shortage ? status == rgnWorkLimit && !f.plan : status == rgnReady && f.plan,
                "exact physical work then one less");
        require(report.phase.work <= f.input.steering.work, "original grant never grows");
    }
    for (unsigned fault = 0; fault < 3; ++fault) {
        Fixture f(false);
        if (!fault)
            f.source.spent = f.input.steering.work;
        else
            f.source.fault = fault;
        RgnSteeringSelectedPhaseReport report{};
        require(f.prepare(false, report) != rgnReady && !f.plan && report.hasBranch
                    && !f.host.resolves && report.phase.work >= 2,
                "overspend/exception refuses with branch and debit");
        require(report.phase.preferenceStatus
                    == (fault == 0   ? rgnWorkLimit
                        : fault == 1 ? rgnAllocationFailure
                                     : rgnCallbackFailure),
                "source failure classified by native programme");
    }
    Fixture retained(true);
    RgnSteeringSelectedPhaseReport report{};
    require(retained.prepare(true, report) == rgnReady, "retained resource fixture");
    retained.frontier();
    RgnSteeringFrontier frontier{};
    require(rgnSteeringReadFrontier(retained.plan, &frontier) == rgnReady, "resource frontier");
    retained.source.spent = frontier.remainingWork;
    RgnExecutionCommand command{};
    RgnRevision permit{};
    require(retained.next(false, true, command, permit, report) == rgnWorkLimit && !command.sequence
                && report.phase.execution.interruptionRequested && report.hasBranch
                && report.phase.work <= retained.input.steering.work,
            "retained overspend stops same authority under same grant");
    retained.observeStop();
    std::printf("program physical work=%llu\n", static_cast<unsigned long long>(credits));
}
void continuation() {
    for (const bool ground : {false, true})
        for (const bool profile : {false, true})
            for (const bool fail : {false, true}) {
                Fixture f(ground);
                if (profile)
                    f.makeProfile();
                RgnSteeringSelectedPhaseReport report{};
                require(f.prepare(true, report) == rgnReady && report.branch == 0,
                        "initial selected phase");
                const auto firstWork = report.phase.work;
                f.program.close();
                f.source.program = nullptr;
                f.closeProfile();
                f.frontier();
                if (fail) {
                    f.source.status = rgnMissingData;
                    f.source.issue = rgnSteeringMissingTargetMotion;
                }
                RgnExecutionCommand command{};
                RgnRevision permit{};
                const auto status = f.next(profile, true, command, permit, report);
                require(f.source.calls == 2 && f.source.last == 1 && report.hasBranch
                            && report.branch == 1 && report.phase.work > firstWork
                            && report.phase.work <= f.input.steering.work,
                        "fresh branch with retained programme/owner and cumulative grant");
                if (fail) {
                    require(status != rgnReady && !command.sequence
                                && report.phase.execution.interruptionRequested
                                && f.host.resolves == 1
                                && report.phase.preferenceStatus == rgnMissingData,
                            "failed chosen continuation emits observed stop, no fallback");
                    f.observeStop();
                } else {
                    require(status == rgnReady && command.kind == rgnCommandTransition
                                && command.execution.identity == f.input.execution.identity
                                && command.execution.revision == f.input.execution.revision
                                && f.host.resolves == 2,
                            "new phase is proposed through same owner");
                    f.acknowledge(command, &f.boundary.permit);
                    f.stop();
                }
            }
    Fixture stale(true);
    RgnSteeringSelectedPhaseReport report{};
    require(stale.prepare(true, report) == rgnReady, "stale retained fixture");
    stale.frontier();
    require(rgnSteeringPublishWorld(stale.plan, {21, 2}, stale.input.frame) == rgnReady,
            "explicit changed world");
    RgnExecutionCommand command{};
    RgnRevision permit{};
    require(stale.next(false, true, command, permit, report) == rgnStale && stale.source.calls == 1,
            "published world change refuses before new acquisition");
    stale.current.source = {21, 2};
    stale.stop();
}
void registeredRealization() {
    for (bool ground : {false, true})
        for (bool profile : {false, true}) {
            Fixture program(ground);
            if (profile)
                program.makeProfile();
            RgnSteeringSelectedPhaseReport report{};
            require(
                program.prepare(true, report) == rgnReady && report.hasBranch && !report.branch
                    && program.registry.calls == 1 && program.source.calls == 1,
                "registered program uses one selected calculation under standalone/profile limits");
            program.registry.close();
            program.frontier();
            program.stop();
            for (unsigned kind = 0; kind < 4; ++kind) {
                Fixture direct(ground);
                if (profile)
                    direct.makeProfile(false);
                RgnSteeringExtendedComposition choices[2]{};
                choices[0].axes.target.position = {8, 0, 0};
                choices[0].linear = {"host.first", 10};
                choices[1] = choices[0];
                choices[1].linear = {"host.second", 11};
                const RgnSteeringCondition condition{rgnSteeringSupportAny, 1, .5};
                const RgnSteeringSelection selection{&condition, choices, 1, 2, 1};
                const RgnSteeringGuardNode node{0, 1, condition, rgnSteeringGuardPredicate, 0};
                const RgnSteeringGuardSelection guards{&node, choices, 1, 2, 1, 1, 1};
                RgnSteeringRecipe* recipe{};
                RgnSteeringPhaseIntent intent{.registry = direct.registry.handle};
                if (kind < 2)
                    intent.composition = &choices[0];
                if (kind == 1) {
                    const RgnSteeringRecipeInput setup{.linear = &choices[0].linear,
                                                       .maximumKeyBytes = 128,
                                                       .maximumBytes = 8192,
                                                       .work = 4096};
                    RgnSteeringRecipeReport built{};
                    require(rgnSteeringRecipeCreateWithRegistry(
                                &setup, direct.registry.handle, &recipe, &built)
                                == rgnReady,
                            "registered phase recipe");
                    intent.recipe = recipe;
                    choices[0].linear = {};
                }
                if (kind == 2)
                    intent.selection = &selection;
                if (kind == 3)
                    intent.guards = &guards;
                const RgnSteeringPhaseHost host{Host::resolve, Host::validate, &direct.host};
                auto fields = direct.profileInput();
                const auto status =
                    profile ? rgnNavigationProfilePrepareRegisteredSteeringPhase(direct.profile,
                                                                                 &fields,
                                                                                 &intent,
                                                                                 &host,
                                                                                 nullptr,
                                                                                 nullptr,
                                                                                 &direct.boundary,
                                                                                 &direct.plan,
                                                                                 &report)
                            : rgnSteeringPrepareRegisteredPhase(&direct.input,
                                                                &intent,
                                                                &host,
                                                                &direct.boundary,
                                                                &direct.plan,
                                                                &report);
                require(status == rgnReady && direct.registry.calls == 1
                            && direct.host.resolves == 1 && direct.host.validates == 1
                            && direct.host.terminal.velocity.x == 2,
                        "composition/recipe/selection/guard use the same registered physical path");
                if (kind >= 2)
                    require(report.hasBranch && !report.branch, "selected branch retained");
                if (recipe)
                    require(rgnSteeringRecipeDestroy(recipe) == rgnReady,
                            "retire recipe data handle");
                direct.registry.close();
                direct.frontier();
                direct.stop();
            }
        }
}
void registeredValidity() {
    Fixture fixture(true);
    RgnSteeringExtendedComposition composition{};
    composition.linear = {"host.first", 10};
    const RgnSteeringPhaseHost host{Host::resolve, Host::validate, &fixture.host};
    RgnSteeringSelectedPhaseReport report{};
    const double response = .5;
    const RgnSteeringResponseSettings responses{nullptr, &response, nullptr};
    auto source = fixture.source.data();
    for (unsigned fault = 0; fault < 5; ++fault) {
        RgnSteeringPhaseIntent intent{.registry = fixture.registry.handle,
                                      .composition = &composition};
        if (fault == 0)
            intent.registry = nullptr;
        if (fault == 1)
            intent.source = &source;
        if (fault == 2) {
            intent.composition = nullptr;
            intent.source = &source;
        }
        if (fault == 3)
            intent.program = fixture.program.handle;
        if (fault == 4)
            intent.responses = &responses;
        require(rgnSteeringPrepareRegisteredPhase(
                    &fixture.input, &intent, &host, nullptr, &fixture.plan, &report)
                        == rgnInvalid
                    && !fixture.plan && !fixture.registry.calls,
                "incoherent registered intent is refused before calculation or publication");
    }
    require(
        rgnSteeringPreparePhase(&fixture.input, &composition, &host, &fixture.plan, &report.phase)
                != rgnReady
            && !fixture.plan && !fixture.registry.calls,
        "legacy phase never selects a registered strategy implicitly");
    Fixture blocked(true);
    blocked.host.blocked = true;
    require(blocked.prepare(false, report) == rgnCollision && !blocked.plan
                && blocked.registry.calls == 1 && blocked.host.validates == 1,
            "registered preference cannot bypass physical body refusal");
    Fixture stale(false);
    ++stale.input.observedSource.revision;
    require(stale.prepare(false, report) == rgnStale && !stale.registry.calls
                && !stale.source.calls,
            "stale world refused before source and registered function");
}
void registeredOwnership() {
    for (bool profile : {false, true}) {
        Fixture fixture(false);
        if (profile)
            fixture.makeProfile();
        RgnSteeringSelectedPhaseReport report{};
        require(fixture.prepare(true, report) == rgnReady, "borrowed registry opening");
        uint64_t remaining{1};
        require(rgnSteeringAlgorithmRemaining(fixture.registry.token, &remaining) == rgnStale
                    && !remaining,
                "local algorithm token expires at return");
        fixture.registry.close();
        fixture.program.close();
        fixture.source.program = nullptr;
        fixture.closeProfile();
        fixture.frontier();
        fixture.registry.open();
        std::thread other([&] {
            RgnExecutionCommand command{};
            RgnRevision permit{};
            RgnSteeringSelectedPhaseReport refused{};
            require(fixture.next(profile, true, command, permit, refused) == rgnWrongThread,
                    "registry and local owner remain thread-confined");
        });
        other.join();
        RgnExecutionCommand command{};
        RgnRevision permit{};
        require(fixture.next(profile, true, command, permit, report) == rgnReady
                    && fixture.registry.calls == 2 && report.branch == 1,
                "new registry computes continuation after original registry/profile handles close");
        fixture.registry.close();
        fixture.acknowledge(command, &fixture.boundary.permit);
        fixture.stop();
    }
}
void registeredResources() {
    for (unsigned fault = 1; fault <= 3; ++fault) {
        Fixture fixture(true);
        fixture.registry.fault = fault;
        RgnSteeringSelectedPhaseReport report{};
        const auto expected = fault == 1   ? rgnWorkLimit
                              : fault == 2 ? rgnMemoryLimit
                                           : rgnCallbackFailure;
        require(
            fixture.prepare(false, report) == expected && !fixture.plan
                && fixture.registry.calls == 1 && !fixture.host.resolves && !fixture.host.validates,
            "ignored registry work/scratch refusal or exception cannot create physical authority");
    }
    Fixture fixture(false);
    RgnSteeringSelectedPhaseReport report{};
    require(fixture.prepare(true, report) == rgnReady, "registered continuation resource witness");
    const auto first = report.phase.work;
    fixture.frontier();
    fixture.registry.fault = 1;
    RgnExecutionCommand command{};
    RgnRevision permit{};
    require(fixture.next(false, true, command, permit, report) == rgnWorkLimit && !command.sequence
                && report.phase.execution.interruptionRequested && report.phase.work >= first
                && report.phase.work <= fixture.input.steering.work,
            "continuation keeps original grant and requests observed stop on calculation refusal");
    fixture.observeStop();
}
void registeredContinuation() {
    for (bool ground : {false, true})
        for (bool profile : {false, true})
            for (bool refused : {false, true}) {
                Fixture fixture(ground);
                if (profile)
                    fixture.makeProfile();
                RgnSteeringSelectedPhaseReport report{};
                require(fixture.prepare(true, report) == rgnReady, "registered opening");
                const auto first = report.phase.work;
                fixture.frontier();
                if (refused)
                    fixture.host.blocked = true;
                RgnExecutionCommand command{};
                RgnRevision permit{};
                const auto status = fixture.next(profile, true, command, permit, report);
                require(fixture.registry.calls == 2 && fixture.source.calls == 2 && report.hasBranch
                            && report.branch == 1 && report.phase.work > first
                            && report.phase.work <= fixture.input.steering.work,
                        "registered continuation selects once and charges the existing grant");
                if (refused) {
                    require(status == rgnCollision && !command.sequence
                                && report.phase.execution.interruptionRequested,
                            "body refusal retains authority for observed braking");
                    fixture.observeStop();
                } else {
                    require(status == rgnReady && command.kind == rgnCommandTransition
                                && command.execution.identity == fixture.input.execution.identity
                                && command.execution.revision == fixture.input.execution.revision,
                            "registered transition keeps the sole physical authority");
                    fixture.acknowledge(command, &fixture.boundary.permit);
                    fixture.stop();
                }
            }
}
} // namespace
int main(int argc, char** argv) {
    require(argc == 2 || argc == 3, "choose programme phase category and optional source API");
    if (argc == 3) {
        const std::string_view api(argv[2]);
        require(api == "source" || api == "registry", "known source/registry API");
        sourceApi = api == "source";
        registryApi = api == "registry";
    }
    const std::string_view name(argv[1]);
    if (registryApi) {
        if (name == "realization")
            registeredRealization();
        else if (name == "validity")
            registeredValidity();
        else if (name == "ownership")
            registeredOwnership();
        else if (name == "resources")
            registeredResources();
        else if (name == "continuation")
            registeredContinuation();
        else
            require(false, "unknown registered phase category");
        return 0;
    }
    if (name == "realization")
        realization();
    else if (name == "validity")
        validity();
    else if (name == "ownership")
        ownership();
    else if (name == "resources")
        resources();
    else if (name == "continuation")
        continuation();
    else
        require(false, "unknown programme phase category");
    return 0;
}

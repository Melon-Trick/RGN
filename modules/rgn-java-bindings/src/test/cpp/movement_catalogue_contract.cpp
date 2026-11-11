// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

namespace {
constexpr uint64_t credits = 10000000;
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
RgnSteeringKey key(std::string_view value) {
    return {value.data(), value.size()};
}
RgnMovementDescription description() {
    return {100,
            100,
            100,
            10,
            1,
            0,
            100,
            0,
            rgnSpatial,
            rgnContinuousSupport,
            rgnSupportRequired,
            1,
            0,
            nullptr};
}
struct Catalogue {
    RgnMovementCatalogue* value{};
    RgnMovementCatalogueReport report{};
    Catalogue() = default;
    Catalogue(const Catalogue&) = delete;
    ~Catalogue() {
        if (value)
            (void)rgnMovementCatalogueDestroy(value);
    }
    void close() {
        require(rgnMovementCatalogueDestroy(value) == rgnReady, "close catalogue");
        value = nullptr;
    }
};
RgnMovementCatalogueInput input() {
    RgnMovementCatalogueInput value{};
    value.revision = {201, 1};
    value.maximumEntries = 8;
    value.maximumKeyBytes = 256;
    value.maximumDurations = 16;
    value.maximumBytes = value.conversionBytes = 65536;
    value.work = credits;
    return value;
}
RgnStatus create(Catalogue& result, const RgnMovementCatalogueInput& input) {
    return rgnMovementCatalogueCreate(&input, &result.value, &result.report);
}
struct Row {
    RgnMovementDescription physical = description();
    std::array<double, 2> durations{1, 2};
    RgnMovementCatalogueRow value{
        key("main"), {{3, 1}, &physical, nullptr}, {100, durations.data(), durations.size()}};
};
RgnMovementCatalogueEntry find(const Catalogue& catalogue, std::string_view name) {
    RgnMovementCatalogueEntry result{};
    require(rgnMovementCatalogueFind(catalogue.value, key(name), 256, &result) == rgnReady,
            "find owned row");
    return result;
}
struct Profile {
    RgnNavigationProfile* value{};
    RgnNavigationCompositionReport report{};
    Profile() = default;
    Profile(const Profile&) = delete;
    ~Profile() {
        if (value)
            (void)rgnNavigationProfileDestroy(value);
    }
};
struct ProfileSetup {
    RgnNavigationProfileInput input{};
    RgnNavigationProfileOptions options{};
    RgnNavigationProfileAssembly assembly{};
    RgnSteeringKey selected{key("main")};
    RgnMovementCatalogueUse use{};
    explicit ProfileSetup(const Catalogue& catalogue) {
        input.profile = {200, 1};
        input.catalogue = catalogue.report.revision;
        input.strategy = rgnAStar;
        input.positionError = input.velocityError = input.timeError = 1e-6;
        input.maximumStep = .125;
        input.searchStates = 1024;
        input.queueEntries = 2048;
        input.searchBytes = 1 << 20;
        input.pathBytes = input.checkBytes = input.sequenceScratchBytes = input.sequenceBytes =
            65536;
        input.sequencePhases = 128;
        input.samplingBytes = 65536;
        input.work = credits;
        input.inputBytes = 65536;
        input.movementEntries = 1;
        input.movementKeyBytes = 128;
        input.catalogueBytes = input.selectionBytes = 65536;
        assembly.input = &input;
        assembly.options = &options;
        assembly.selection = &selected;
        assembly.selectionCount = 1;
        use.catalogue = catalogue.value;
        use.maximumSelectedDurations = 2;
    }
    RgnStatus build(Profile& result) {
        return rgnNavigationProfileAssembleWithCatalogue(
            &assembly, nullptr, nullptr, nullptr, nullptr, &use, &result.value, &result.report);
    }
};
RgnMovementConfigurationReport inspect(Profile& root) {
    RgnMovementConfigurationReport report{};
    require(rgnNavigationProfileInspectMovements(root.value, &report) == rgnReady,
            "inspect the actual profile table, not a derived request");
    return report;
}
void composition() {
    Row row;
    Catalogue first;
    auto args = input();
    args.entries = &row.value;
    args.entryCount = 1;
    require(create(first, args) == rgnReady && first.report.entries == 1
                && first.report.durations == 2,
            "multi-duration native catalogue");
    const auto before = find(first, "main");
    row.durations[0] = 9;
    require(before.generation.durations[0] == 1, "durations are owned");
    Row added;
    added.value.key = key("extra");
    added.value.definition.model = {4, 1};
    Catalogue next;
    args = input();
    args.base = first.value;
    args.revision = {201, 2};
    args.entries = &added.value;
    args.entryCount = 1;
    require(create(next, args) == rgnReady && next.report.entries == 2
                && next.report.sharedEntries == 1,
            "unchanged entry is shared");
    auto inherited = find(next, "main");
    require(inherited.key.data == before.key.data
                && inherited.generation.durations == before.generation.durations,
            "same immutable payload, no recopy");
    first.close();
    require(find(next, "main").generation.durations[0] == 1,
            "derived version independent of base handle");
    Catalogue replacement;
    Row changed;
    changed.physical.maximumSpeed = 50;
    changed.value.definition.model = {3, 2};
    args = input();
    args.base = next.value;
    args.revision = {201, 3};
    args.replacements = &changed.value;
    args.replacementCount = 1;
    require(create(replacement, args) == rgnReady && replacement.report.sharedEntries == 1
                && find(replacement, "main").description.maximumSpeed == 50,
            "replace changes only requested key at new model revision");
    Row rich;
    RgnMovementTransfer transfer{{0, 10}, {-10, 0}, {0, 10}, {-10, 0}};
    rich.physical.transfer = &transfer;
    rich.physical.poseFromWorld = 1;
    rich.physical.metric = rgnGravityPlane;
    rich.physical.contact = rgnTakeoffAndLanding;
    rich.physical.endpoints = rgnSupportRequired;
    Catalogue complete;
    args = input();
    args.entries = &rich.value;
    args.entryCount = 1;
    require(create(complete, args) == rgnReady, "complete native declaration");
    RgnMovementCatalogueEntry view{};
    require(rgnMovementCatalogueEntry(complete.value, 0, &view) == rgnReady
                && view.description.transfer && view.description.poseFromWorld
                && view.description.metric == rgnGravityPlane
                && view.description.contact == rgnTakeoffAndLanding
                && view.description.transfer->terminalChange.minimum == -10,
            "inspect all physical declaration fields");
}
void contracts() {
    Row row;
    Catalogue base;
    auto args = input();
    args.entries = &row.value;
    args.entryCount = 1;
    require(create(base, args) == rgnReady, "base");
    std::array<RgnMovementCatalogueRow, 2> duplicate{row.value, row.value};
    Catalogue failed;
    args.entries = duplicate.data();
    args.entryCount = 2;
    require(create(failed, args) == rgnInvalid && !failed.value
                && failed.report.movementIssue == rgnMovementIssueDuplicateKey,
            "duplicate is atomic");
    args = input();
    args.base = base.value;
    args.revision = {201, 2};
    args.entries = &row.value;
    args.entryCount = 1;
    require(create(failed, args) == rgnInvalid && !failed.value, "addition cannot replace");
    row.value.key = key("unknown");
    args.entries = nullptr;
    args.entryCount = 0;
    args.replacements = &row.value;
    args.replacementCount = 1;
    require(create(failed, args) == rgnInvalid
                && failed.report.movementIssue == rgnMovementIssueUnknownKey,
            "unknown replacement");
    row.value.key = key("main");
    args.revision = {201, 1};
    require(create(failed, args) == rgnInvalid
                && failed.report.movementIssue == rgnMovementIssueRevisionConflict,
            "catalogue version collision");
    args.revision = {201, 2};
    require(create(failed, args) == rgnInvalid
                && failed.report.movementIssue == rgnMovementIssueRevisionConflict,
            "different model object cannot reuse live model revision");
    Row invalid;
    invalid.value.generation.durations = nullptr;
    args = input();
    args.entries = &invalid.value;
    args.entryCount = 1;
    require(create(failed, args) == rgnInvalid && !failed.value, "missing duration data");
    double nan = std::numeric_limits<double>::quiet_NaN();
    invalid.value.generation = {100, &nan, 1};
    require(create(failed, args) == rgnInvalid && !failed.value, "NaN duration invalid");
    RgnMovementCatalogueEntry absent{};
    require(rgnMovementCatalogueFind(base.value, key("walk"), 256, &absent) == rgnAbsent
                && !absent.key.data,
            "no inferred movement behavior");
    ProfileSetup setup(base);
    setup.input.catalogue.revision = 8;
    Profile profile;
    require(setup.build(profile) == rgnStale && !profile.value,
            "profile catalogue provenance checked");
}
void resources() {
    Row row;
    Catalogue measured;
    auto args = input();
    args.entries = &row.value;
    args.entryCount = 1;
    require(create(measured, args) == rgnReady, "measure payload");
    const auto report = measured.report;
    args.maximumEntries = 1;
    args.maximumKeyBytes = 4;
    args.maximumDurations = 2;
    args.maximumBytes = report.peakBytes;
    args.conversionBytes = report.conversionPeakBytes;
    args.work = report.work;
    Catalogue exact;
    require(create(exact, args) == rgnReady && exact.report.work == report.work,
            "exact native and conversion quotas");
    for (unsigned field = 0; field < 6; ++field) {
        auto shortArgs = args;
        if (field == 0)
            --shortArgs.maximumEntries;
        if (field == 1)
            --shortArgs.maximumKeyBytes;
        if (field == 2)
            --shortArgs.maximumDurations;
        if (field == 3)
            --shortArgs.maximumBytes;
        if (field == 4)
            --shortArgs.conversionBytes;
        if (field == 5)
            --shortArgs.work;
        Catalogue shortResult;
        require(create(shortResult, shortArgs) == (field == 5 ? rgnWorkLimit : rgnMemoryLimit)
                    && !shortResult.value,
                "one less quota cannot publish");
    }
    ProfileSetup setup(exact);
    Profile profile;
    setup.use.maximumSelectedDurations = 1;
    require(setup.build(profile) == rgnMemoryLimit && !profile.value,
            "selected duration cap is explicit, never inferred from catalogue");
    setup.use.maximumSelectedDurations = 2;
    require(setup.build(profile) == rgnReady,
            "profile selection can hold two durations for one entry");
}
RgnStatus predict(void*,
                  const RgnHostMovementRequest*,
                  const RgnVec3*,
                  uint64_t,
                  RgnHostMovementPrediction*,
                  uint64_t*) {
    return rgnUnsupported;
}
RgnStatus evaluate(
    void*, const RgnHostMovementCandidate*, double, uint64_t, RgnHostMovementSample*, uint64_t*) {
    return rgnUnsupported;
}
RgnStatus
enclose(void*, const RgnHostMovementCandidate*, double, double, uint64_t, RgnBounds*, uint64_t*) {
    return rgnUnsupported;
}
void ownership() {
    Row row;
    Catalogue base;
    auto args = input();
    args.entries = &row.value;
    args.entryCount = 1;
    require(create(base, args) == rgnReady, "base");
    Catalogue share;
    require(rgnMovementCatalogueShare(base.value, &share.value) == rgnReady,
            "constant-time shared handle");
    RgnMovementCatalogueReport report{};
    require(rgnMovementCatalogueInspect(share.value, &report) == rgnReady && report.entries == 1,
            "inspect share");
    RgnStatus wrong{};
    std::thread other([&] {
        RgnMovementCatalogueReport output{};
        wrong = rgnMovementCatalogueInspect(share.value, &output);
    });
    other.join();
    require(wrong == rgnWrongThread, "owner-thread PMR reclamation");
    base.close();
    require(find(share, "main").generation.durationCount == 2, "share owns directory");
    RgnHostMovementDefinition model{};
    model.model = {9, 1};
    model.predict = predict;
    model.evaluate = evaluate;
    model.enclose = enclose;
    RgnHostMovementModel* hosted{};
    uint64_t retained{};
    require(rgnHostMovementModelCreate(&model, 65536, &hosted, &retained) == rgnReady,
            "explicit unsupported host model for lifetime test");
    Row external;
    external.value.key = key("hosted");
    external.value.definition = {{9, 1}, nullptr, hosted};
    std::array rows{row.value, external.value};
    Catalogue mixed;
    args = input();
    args.entries = rows.data();
    args.entryCount = rows.size();
    require(create(mixed, args) == rgnReady && mixed.report.externalModels == 1
                && rgnHostMovementModelDestroy(hosted) == rgnAuthorityUnresolved,
            "model stays pinned by catalogue");
    ProfileSetup setup(mixed);
    Profile profile;
    require(setup.build(profile) == rgnReady, "select only declaration");
    mixed.close();
    require(rgnHostMovementModelDestroy(hosted) == rgnReady,
            "unselected entry and base directory not retained by profile");
}
void publication() {
    Row row;
    Catalogue catalogue;
    auto args = input();
    args.entries = &row.value;
    args.entryCount = 1;
    require(create(catalogue, args) == rgnReady, "catalogue");
    ProfileSetup setup(catalogue);
    Profile root;
    require(setup.build(root) == rgnReady && inspect(root).selected == 1
                && inspect(root).sharedEntries == 1,
            "shared selected table");
    setup.input.profile = {200, 2};
    RgnMovementObjective objective{{3, 2}, 2, 5, 4, 0};
    RgnMovementProfileOverride patch{{key("main"), &objective, nullptr}, nullptr};
    setup.use.overrides = &patch;
    setup.use.overrideCount = 1;
    Profile overridden;
    require(setup.build(overridden) == rgnReady && inspect(overridden).changedEntries == 1,
            "trusted atomic objective override uses native resolver");
    patch.values.objective = nullptr;
    Row replacement;
    replacement.value.definition.model = {3, 3};
    replacement.physical.maximumSpeed = 50;
    setup.input.profile = {200, 3};
    patch.definition = &replacement.value.definition;
    Profile redefined;
    require(setup.build(redefined) == rgnReady && inspect(redefined).changedEntries == 1,
            "trusted physical definition override");
    setup.use.overrides = nullptr;
    setup.use.overrideCount = 0;
    setup.assembly.selection = nullptr;
    setup.assembly.selectionCount = 0;
    setup.input.profile = {200, 4};
    Profile disabled;
    require(setup.build(disabled) == rgnReady && inspect(disabled).selected == 0,
            "explicit empty never selects all");
    catalogue.close();
    require(inspect(root).selected == 1 && inspect(redefined).selected == 1,
            "published profiles own selected entries after source handle retirement");
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "category");
        std::string_view category(argv[1]);
        if (category == "composition")
            composition();
        else if (category == "contracts")
            contracts();
        else if (category == "resources")
            resources();
        else if (category == "ownership")
            ownership();
        else if (category == "publication")
            publication();
        else
            require(false, "unknown category");
        std::printf("PASS movement catalogue %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/sequence.h"
#include "../../support/objects.h"
#include <rgn/movement/movement_catalogue.h>
#include <rgn/navigation/configuration.h>
#include <vector>
#include <string_view>

namespace rgn_java::jni::movement::catalogue {
using Kind = rgn::MovementCatalogueStatus;
const char* statusName(Kind);
rgn::MovementReach readReach(JNIEnv&, Record&);
jobject generationValue(JNIEnv&, const char* type, rgn::MovementGeneration);
jobject issueValue(JNIEnv&, Kind);
struct Refusal {
    Kind kind;
};
struct Projection {
    std::size_t limit;
    std::size_t bytes{};
    bool reserve(std::size_t count) noexcept {
        if (count > limit - bytes)
            return false;
        bytes += count;
        return true;
    }
    std::size_t remaining() const noexcept {
        return limit - bytes;
    }
};
bool beginEntryRead(Projection&) noexcept;
jobject copyEntry(JNIEnv&,
                  const rgn::CatalogueMovement&,
                  std::size_t maximumKey,
                  std::size_t maximumDurations,
                  Projection&,
                  rgn::WorkBudget* work = nullptr);
std::size_t size(jlong);
using jni::Sequence;
struct Definition {
    rgn::SourceRevision revision;
    std::variant<rgn::MovementDescription, std::shared_ptr<const rgn::MovementModel>> value;
};
class DefinitionReader {
public:
    explicit DefinitionReader(JNIEnv&);
    ~DefinitionReader();
    DefinitionReader(const DefinitionReader&) = delete;
    DefinitionReader& operator=(const DefinitionReader&) = delete;
    Definition read(jobject);

private:
    JNIEnv& env_;
    jclass declared_, hosted_, models_;
    jmethodID requireModel_;
};
rgn::MovementCatalogueBuild captureCatalogue(JNIEnv&,
                                             const std::optional<rgn::MovementCatalogue>& base,
                                             rgn::SourceRevision,
                                             jobject added,
                                             jobject replaced,
                                             rgn::MovementCatalogueLimits,
                                             rgn::WorkBudget&,
                                             std::pmr::memory_resource&);
struct OverrideInput {
    explicit OverrideInput(std::pmr::memory_resource& memory) : key(&memory), times(&memory) {}
    std::pmr::vector<char> key;
    std::pmr::vector<double> times;
    std::optional<rgn::MovementDefinitionOverride> definition;
    std::optional<rgn::MovementObjectiveOverride> objective;
    std::optional<double> distance;
    rgn::MovementReach reach{};
    rgn::MovementOverride view() const {
        return {{key.data(), key.size()},
                definition,
                objective,
                distance ? std::optional<rgn::MovementGeneration>({*distance, times, reach})
                         : std::nullopt};
    }
};
std::pmr::vector<char> readKey(JNIEnv&,
                               jstring,
                               std::size_t&,
                               rgn::WorkBudget&,
                               std::pmr::memory_resource&,
                               std::optional<std::size_t> maximum = {});
OverrideInput readOverride(JNIEnv&,
                           jobject,
                           Sequence&,
                           std::size_t&,
                           std::size_t&,
                           rgn::WorkBudget&,
                           std::pmr::memory_resource&,
                           DefinitionReader* definitions = nullptr,
                           jobject definition = nullptr,
                           std::optional<std::size_t> maximumKey = {});
// Owns only synchronous decoder backing, never models, a catalogue or a new selection.
class RequestValues {
public:
    explicit RequestValues(std::pmr::memory_resource& memory)
        : names_(&memory), inputs_(&memory), keys_(&memory), overrides_(&memory) {}
    RequestValues(const RequestValues&) = delete;
    RequestValues& operator=(const RequestValues&) = delete;
    void read(JNIEnv&,
              jobject,
              std::size_t maximumItems,
              std::size_t maximumKey,
              std::size_t aggregateKeys,
              std::size_t maximumDurations,
              rgn::WorkBudget&,
              std::pmr::memory_resource&);
    rgn::MovementRequestOverrides view() const {
        return {selected_ ? std::optional{std::span<const std::string_view>(keys_)} : std::nullopt,
                overrides_};
    }

private:
    bool selected_{};
    std::pmr::vector<std::pmr::vector<char>> names_;
    std::pmr::vector<OverrideInput> inputs_;
    std::pmr::vector<std::string_view> keys_;
    std::pmr::vector<rgn::MovementOverride> overrides_;
};
std::pmr::vector<double>
durations(JNIEnv&, Sequence&, jobject, std::size_t&, rgn::WorkBudget&, std::pmr::memory_resource&);
jobject durations(JNIEnv&, std::span<const double>);
}

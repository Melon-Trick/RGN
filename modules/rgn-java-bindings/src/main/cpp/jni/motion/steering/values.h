// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/objects.h"
#include <rgn/motion/steering.h>
#include <rgn/motion/steering_recipe.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/work_budget.h>
#include <array>
#include <list>
#include <vector>

namespace rgn_java::jni::steering {
struct Refusal {
    rgn::SteeringStatus status;
};
std::size_t amount(jlong);
const char* statusName(rgn::SteeringStatus);
jobject detailValue(JNIEnv&, rgn::SteeringStatus);
jobject issueValue(JNIEnv&, rgn::SteeringStatus);
jobject fixedIssueValue(JNIEnv&, rgn::SteeringStatus);
rgn::SteeringStatus readDetail(JNIEnv&, jobject);
rgn::SteeringStatus callbackStatus(JNIEnv&, jobject, jobject);
rgn::SteeringEpoch readEpoch(JNIEnv&, jobject);
rgn::SteeringFrameObservation readFrame(JNIEnv&, jobject);
jobject epochValue(JNIEnv&, const rgn::SteeringEpoch&);
jobject numberValue(JNIEnv&, std::optional<double>);
jobject inputValue(JNIEnv&, const rgn::SteeringInput&);
rgn::SteeringFacingObservation readFacing(JNIEnv&, jobject);
jobject facingValue(JNIEnv&, const rgn::SteeringFacingObservation&);
std::size_t inputBytes(const rgn::SteeringInput&, const rgn::SteeringSettings&) noexcept;
struct CompositionData {
    rgn::SteeringComposition value{};
    std::optional<rgn::SteeringTargetMotion> targetMotion, facingMotion;
    std::optional<rgn::SteeringFacingObservation> facing, attitude;
    std::optional<rgn::SteeringDisplacementPrediction> displacement;
    std::optional<rgn::SteeringAngularVelocityTarget> angular;
    std::optional<rgn::SteeringFrameObservation> frame;
    std::optional<double> planeResponse, rendezvousResponse;
};
enum class ResponseCheck {
    assertions,
    matchingCopies
};
void requireCompatible(const CompositionData&,
                       const rgn::SteeringSettings&,
                       ResponseCheck = ResponseCheck::assertions);
void applyObservationSettings(const CompositionData&, rgn::SteeringSettings&);
jobject preferenceValue(JNIEnv&, const rgn::SteeringEvaluation&, bool measured);
rgn::SteeringRecipeBinding readBinding(JNIEnv&,
                                       Record&,
                                       const rgn::SteeringRecipe&,
                                       const rgn::SteeringSettings&,
                                       rgn::WorkBudget&,
                                       std::pmr::memory_resource&,
                                       std::size_t keys);
class Reader {
public:
    // Stable UTF-8 payload for one synchronously borrowed six-axis composition.
    struct CompositionKeys {
        enum class Work {
            decoding,
            admittedBytes
        };
        static constexpr std::size_t axisCount = 6;
        explicit CompositionKeys(std::size_t bytes, Work charging = Work::decoding)
            : memory(bytes, *std::pmr::new_delete_resource()), work(charging) {}
        rgn::QuotaResource memory;
        Work work;
        std::array<std::optional<std::pmr::vector<char>>, axisCount> axes;
        std::size_t used{};
    };
    Reader(JNIEnv&, rgn::WorkBudget&, std::pmr::memory_resource&, std::size_t keys);
    void composition(jobject,
                     CompositionData&,
                     bool recipeKeys = false,
                     CompositionKeys* wireKeys = nullptr);
    void reserveKeyBytes(std::size_t);
    void limitPayloadBytes(std::size_t);
    void reservePayloadBytes(std::size_t);
    std::size_t payloadBytes() const noexcept {
        return payloadUsed_;
    }
    rgn::SteeringTargetObservation targetObservation(jobject);
    std::span<const rgn::SteeringTerm> terms(jobject, std::size_t maximum);

private:
    std::string_view key(jobject, CompositionKeys* wireKeys = nullptr);
    rgn::SteeringTarget target(jobject, std::optional<rgn::SteeringTargetMotion>&);
    JNIEnv& env_;
    rgn::WorkBudget& work_;
    std::pmr::memory_resource& memory_;
    std::size_t keys_;
    std::optional<std::size_t> payloadBytes_;
    std::size_t payloadUsed_{};
    std::pmr::list<std::pmr::string> strings_;
    std::pmr::vector<rgn::SteeringTerm> terms_;
    std::pmr::vector<std::optional<rgn::SteeringTargetMotion>> motions_;
};
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include "../../../support/sequence.h"
#include "../../../support/text.h"
#include <rgn/motion/steering_program.h>
#include <rgn/support/quota_resource.h>
namespace rgn_java::jni::steering {
// A complete table is not permission to read inactive entries. O(1) owner,
// O(K) selected keys under the supplied conversion cap; VM producer costs excluded.
class ObservationTable final : public rgn::SteeringObservationSource {
    using Kind = rgn::SteeringStatus;

public:
    ObservationTable(JNIEnv& env,
                     jobject inputs,
                     Reader& reader,
                     const rgn::SteeringSettings& settings)
        : env_(env), inputs_(inputs), reader_(reader), settings_(settings) {}
    rgn::SteeringRecipeBinding
    acquire(std::size_t branch, const rgn::SteeringRecipe& recipe, rgn::WorkBudget& work) override {
        LocalFrame frame(env_, 192);
        auto* call = Call::current();
        if (!frame.valid()) {
            call->capture(frame);
            return {Kind::callbackFailure, {}, {}};
        }
        auto result = invokeValue<rgn::SteeringRecipeBinding>(env_, [&] {
            try {
                Sequence list(env_);
                CompositionData data;
                reader_.composition(list.at(inputs_, static_cast<jint>(branch)), data);
                requireCompatible(data, settings_);
                return recipe.bind(data.value, work);
            } catch (const Refusal& error) {
                return rgn::SteeringRecipeBinding{error.status, {}, {}};
            } catch (const TextError& error) {
                return rgn::SteeringRecipeBinding{
                    error.failure == TextFailure::workLimit     ? Kind::workLimit
                    : error.failure == TextFailure::memoryLimit ? Kind::memoryLimit
                                                                : Kind::invalidInput,
                    {},
                    {}};
            } catch (const rgn::QuotaResource::LimitExceeded&) {
                return rgn::SteeringRecipeBinding{Kind::memoryLimit, {}, {}};
            }
        });
        call->capture(frame);
        return call->failed() ? rgn::SteeringRecipeBinding{Kind::callbackFailure, {}, {}} : result;
    }

private:
    JNIEnv& env_;
    jobject inputs_;
    Reader& reader_;
    const rgn::SteeringSettings& settings_;
};

}

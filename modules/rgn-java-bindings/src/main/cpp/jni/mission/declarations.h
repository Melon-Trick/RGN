// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "values.h"
#include <rgn/support/quota_resource.h>
#include <vector>

namespace rgn_java::jni::mission {
// Scratch and transport work for synchronous declarations with typed arrays.
// An owning builder uses the same credit for its native copy and validation.
class DeclarationInput {
public:
    DeclarationInput(std::uint64_t work, std::size_t maximumBytes)
        : work_(work), memory_(maximumBytes, *std::pmr::new_delete_resource()),
          context_{work_, *std::pmr::new_delete_resource()} {}

    rgn::WorkContext& context() noexcept {
        return context_;
    }
    rgn::DecisionStatus status() const noexcept {
        return status_;
    }

    template <class Value, class Convert>
    std::optional<std::pmr::vector<Value>>
    read(JNIEnv& env, jobjectArray values, std::size_t maximumCount, Convert&& convert) {
        using Status = rgn::DecisionStatus;
        if (status_ != Status::ready)
            return {};
        required(env, values);
        const auto count = env.GetArrayLength(values);
        pending(env);
        if (static_cast<std::size_t>(count) > maximumCount) {
            status_ = Status::nodeLimit;
            return {};
        }
        if (!work_.consume(static_cast<std::uint64_t>(count))) {
            status_ = Status::workLimit;
            return {};
        }
        try {
            // W entries: O(W) JNI reads and O(W) quota-backed scratch, with
            // O(1) local references. VM/record access costs are not charged
            // as native bytes. No entry is read before both quotas admit it.
            std::pmr::vector<Value> staged(&memory_);
            staged.reserve(static_cast<std::size_t>(count));
            for (jsize i{}; i < count; ++i) {
                LocalFrame frame(env, 16);
                if (!frame.valid())
                    throw JavaException{};
                const auto value = env.GetObjectArrayElement(values, i);
                pending(env);
                staged.push_back(convert(env, value));
            }
            return staged;
        } catch (const rgn::QuotaResource::LimitExceeded&) {
            status_ = Status::memoryLimit;
        } catch (const std::bad_alloc&) {
            pending(env);
            status_ = Status::allocationFailure;
        }
        return {};
    }

private:
    rgn::WorkBudget work_;
    rgn::QuotaResource memory_;
    rgn::WorkContext context_;
    rgn::DecisionStatus status_{rgn::DecisionStatus::ready};
};
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/condition.h>
#include <optional>
#include <utility>

namespace rgn::dsl {
// Preserve the native refusal. A failed operation has no usable handle.
template <class T>
class [[nodiscard]] Result {
public:
    Result(T value) noexcept : value_(std::move(value)) {}
    Result(DecisionStatus failure) noexcept : status_(failure) {}
    explicit operator bool() const noexcept {
        return value_.has_value();
    }
    [[nodiscard]] DecisionStatus error() const noexcept {
        return status_;
    }
    T& value() & {
        return value_.value();
    }
    T value() && {
        return std::move(value_).value();
    }

private:
    DecisionStatus status_{DecisionStatus::ready};
    std::optional<T> value_;
};
}

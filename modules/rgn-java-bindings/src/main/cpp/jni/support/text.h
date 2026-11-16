// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/support/work_budget.h>
#include <memory_resource>
#include <span>
#include <string_view>
#include <vector>
#include <exception>

namespace rgn_java::jni {
enum class TextFailure {
    invalid,
    memoryLimit,
    workLimit
};
struct TextError final : std::exception {
    explicit TextError(TextFailure value) : failure(value) {}
    const char* what() const noexcept override {
        return "Native UTF-8 conversion refused";
    }
    TextFailure failure;
};
// Exact payload storage, excluding JVM codec/control allocations. Source String
// and direct buffers are borrowed through this synchronous conversion only.
std::pmr::vector<char>
readText(JNIEnv&, jstring, std::size_t, rgn::WorkBudget*, std::pmr::memory_resource&);
// Writes a previously sized, standard UTF-8 String into a synchronous borrow.
void writeText(JNIEnv&, jstring, std::span<char>);
jstring textValue(JNIEnv&, std::string_view);
}

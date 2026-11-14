// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/sequence.h"
#include <rgn/movement/movement_catalogue.h>

namespace rgn_java::jni::movement::catalogue {
using Kind = rgn::MovementCatalogueStatus;
const char* statusName(Kind);
jobject issueValue(JNIEnv&, Kind);
struct Refusal {
    Kind kind;
};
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
std::pmr::vector<double>
durations(JNIEnv&, Sequence&, jobject, std::size_t&, rgn::WorkBudget&, std::pmr::memory_resource&);
jobject durations(JNIEnv&, std::span<const double>);
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../../support/objects.h"
#include <rgn/movement/movement_catalogue.h>

namespace rgn_java::jni::movement::catalogue {
using Kind = rgn::MovementCatalogueStatus;
struct Refusal {
    Kind kind;
};
std::size_t size(jlong);
// Family conversion only, not a resolver or a retained Java collection.
class Sequence {
public:
    explicit Sequence(JNIEnv&);
    ~Sequence();
    Sequence(const Sequence&) = delete;
    Sequence& operator=(const Sequence&) = delete;
    jint count(jobject);
    jobject at(jobject, jint);

private:
    JNIEnv& env_;
    jclass type_;
    jmethodID size_{}, get_{};
};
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
    jclass declared_, hosted_;
};
std::pmr::vector<double>
durations(JNIEnv&, Sequence&, jobject, std::size_t&, rgn::WorkBudget&, std::pmr::memory_resource&);
jobject durations(JNIEnv&, std::span<const double>);
}

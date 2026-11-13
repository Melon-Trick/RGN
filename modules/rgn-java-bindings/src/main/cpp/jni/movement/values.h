// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/movement/movement.h>
#include <rgn/movement/movement_builder.h>

namespace rgn_java::jni::movement {
struct CallbackStatus {
    rgn::MovementStatus status;
    rgn::MovementRefusal refusal;
};
jobject revision(JNIEnv&, rgn::SourceRevision);
jobject state(JNIEnv&, const rgn::MovementState&);
jobject request(JNIEnv&, const rgn::MovementRequest&);
jobject candidate(JNIEnv&, const rgn::MovementCandidate&);
CallbackStatus callbackStatus(JNIEnv&, jobject);
rgn::MovementStatus movementStatus(JNIEnv&, jobject);
jobject movementStatus(JNIEnv&, rgn::MovementStatus);
jobject publicStatus(JNIEnv&, rgn::MovementStatus);
rgn::MovementProgram program(JNIEnv&, jobject);
std::optional<rgn::MovementSample> sample(JNIEnv&, jobject);
std::optional<rgn::MovementCubicReference>
reference(JNIEnv&, jobject, const rgn::MovementCandidate&);
jobject optionalLong(JNIEnv&, std::optional<std::uint64_t>);
rgn::SourceRevision readRevision(JNIEnv&, jobject);
rgn::MovementState readState(JNIEnv&, jobject);
rgn::MovementRequest readRequest(JNIEnv&, jobject);
rgn::MovementContact readContact(JNIEnv&, jobject);
jobject contactValue(JNIEnv&, rgn::MovementContact);
rgn::MovementDescription description(JNIEnv&, jobject);
jobject description(JNIEnv&, const rgn::MovementDescription&);
rgn::MovementBodyCheck bodyCheck(JNIEnv&, jobject);
rgn::MovementRefusal readRefusal(JNIEnv&, jobject);
rgn::MovementObservation readObservation(JNIEnv&, jobject);
jobject observation(JNIEnv&, const rgn::MovementObservation&);
jobject bodyCheck(JNIEnv&, const rgn::MovementBodyCheck&);
jobject refusal(JNIEnv&, rgn::MovementRefusal);
jobject sample(JNIEnv&, const rgn::MovementSample&);
}

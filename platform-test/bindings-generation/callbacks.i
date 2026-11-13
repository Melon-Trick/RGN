// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
%module(jniclassname="CallbacksJni") CallbackBindings
%pragma(java) jniclassclassmodifiers="final class"
%include <stdint.i>
%{
#include "callback_probe.h"
#include "native_values.h"
%}
%include "policies/java_owner.i"
%include "value_maps.i"
%typemap(jni) rgn_probe::CallbackSource "jobject"
%typemap(jtype) rgn_probe::CallbackSource "ContingencySource"
%typemap(jstype) rgn_probe::CallbackSource "ContingencySource"
%typemap(javain) rgn_probe::CallbackSource "$javainput"
%typemap(in) rgn_probe::CallbackSource { $1.object = $input; }
RGN_UNIQUE_OWNER(rgn_probe::CallbackOwner)
%typemap(javaout) std::uint64_t liveReferences { return Unsigned64.value($jnicall); }
%exception rgn_probe::liveReferences {
    const bool completed = rgn_java::jni::invokeValue<bool>(*jenv,[&] { $action return true; });
    if(!completed || jenv->ExceptionCheck()) return $null;
}
%pragma(java) moduleimports=%{
import java.math.BigInteger;
%}
%rename($ignore, %$isclass) "";
%rename("%s") rgn_probe::CallbackOwner;
%include "callback_probe.h"

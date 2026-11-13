// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
%module(jniclassname="ExecutionJni") ExecutionBindings
%pragma(java) jniclassclassmodifiers="final class"
%include <stdint.i>
%{
#include "execution_probe.h"
#include "native_values.h"
%}
%include "policies/java_owner.i"
%include "execution_maps.i"
%typemap(javaout) void { enter(); try { $jnicall; } finally { leave(); } }
// The C++ destructor stays noexcept. Refusal occurs BEFORE delete; NativeOwner
// consumes its handle only after a normal return from this generated operation.
%exception rgn_probe::ExecutionAssembly::~ExecutionAssembly {
    const bool completed = rgn_java::jni::invoke<bool>(*jenv,[&] {
        rgn_probe::ExecutionAccess::requireReleased(*arg1);
        $action
        return true;
    });
    if(!completed || jenv->ExceptionCheck()) return $null;
}
RGN_UNIQUE_OWNER(rgn_probe::ExecutionAssembly)
%rename($ignore, %$isclass) "";
%ignore rgn_probe::ReceiptDelivery;
%rename("%s") rgn_probe::ExecutionAssembly;
%include "execution_probe.h"

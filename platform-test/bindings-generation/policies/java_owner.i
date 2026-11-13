// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
// Experimental owner-only module policy. Free functions, callbacks, borrowed
// returns and shared owners require their own policies before adoption.
%exception {
    const bool completed = rgn_java::jni::invoke<bool>(*jenv, [&] {
        $action
        return true;
    });
    if (!completed || jenv->ExceptionCheck())
        return $null;
}

// A checked uint64 value at the Java boundary; only fixed-width bits cross JNI.
// This avoids native BigInteger upcalls and preserves the complete unsigned range.
%typemap(jni) std::uint64_t "jlong"
%typemap(jtype) std::uint64_t "long"
%typemap(jstype) std::uint64_t "BigInteger"
%typemap(javain) std::uint64_t "Unsigned64.bits($javainput)"
%typemap(in) std::uint64_t { $1 = std::bit_cast<std::uint64_t>($input); }
%typemap(out) std::uint64_t { $result = std::bit_cast<jlong>($1); }
%typemap(javaout) std::uint64_t {
    enter();
    try {
        return Unsigned64.value($jnicall);
    } finally {
        leave();
    }
}
%typemap(javaout) bool {
    enter();
    try {
        return $jnicall;
    } finally {
        leave();
    }
}

%define RGN_UNIQUE_OWNER(TYPE)
%typemap(javabase) TYPE "NativeOwner"
%typemap(javaclassmodifiers) TYPE "public final class"
%typemap(javaimports) TYPE %{
import java.math.BigInteger;
import rgn.internal.jni.support.NativeOwner;
%}
%typemap(javafinalize) TYPE ""
%typemap(javadestruct) TYPE ""
%typemap(javabody) TYPE %{
    private long swigCPtr;
    private $javaclassname(long pointer, boolean owned) {
        super(pointer);
        if (!owned)
            throw new IllegalArgumentException("Borrow requires its own binding policy");
        swigCPtr = pointer;
    }
    @Override
    protected void destroy(long pointer) {
        $imclassname.delete_$javaclassname(pointer);
        swigCPtr = 0;
    }
%}
%enddef

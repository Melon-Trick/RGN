%module(jniclassname="ChangesJni") ChangesBindings
%pragma(java) jniclassclassmodifiers="final class"
%pragma(java) jniclassimports=%{
import rgn.support.Revision;
%}
%include <stdint.i>
%{
#include "jni/navigation/search/changes.h"
#include "changes_values.h"
#include "rgn_internal_jni_navigation_search_ChangesJni.h"
%}
%exception {
    const bool completed = rgn_java::jni::invoke<bool>(*jenv,[&] {$action return true;});
    if(!completed || jenv->ExceptionCheck()) return $null;
}
%exception rgn_java::jni::navigation::ChangesPeer::controls {
    const bool completed = rgn_java::jni::invokeValue<bool>(*jenv,[&] {$action return true;});
    if(!completed || jenv->ExceptionCheck()) return $null;
}
%typemap(jni) std::uint64_t "jlong"
%typemap(jtype) std::uint64_t "long"
%typemap(jstype) std::uint64_t "long"
%typemap(javain) std::uint64_t "nonnegative($javainput)"
%typemap(in) std::uint64_t {
    $1=rgn_java::jni::invokeValue<std::uint64_t>(*jenv,[&]{return rgn_java::jni::generated::countValue<std::uint64_t>($input);});
    if(jenv->ExceptionCheck())return $null;
}
%apply std::uint64_t { std::size_t };
%include "changes_maps.i"
%typemap(in) rgn_java::jni::navigation::ChangesPeer* {
    $1=reinterpret_cast<rgn_java::jni::navigation::ChangesPeer*>(static_cast<std::uintptr_t>($input));
}
%typemap(jni) rgn_java::jni::navigation::ChangesInput "jlongArray"
%typemap(jtype) rgn_java::jni::navigation::ChangesInput "long[]"
%typemap(jstype) rgn_java::jni::navigation::ChangesInput "long[]"
%typemap(javain) rgn_java::jni::navigation::ChangesInput "Objects.requireNonNull($javainput)"
%typemap(in) rgn_java::jni::navigation::ChangesInput { $1.value=$input; }
%typemap(javabase) rgn_java::jni::navigation::ChangesPeer "NativeOwner"
%typemap(javaclassmodifiers) rgn_java::jni::navigation::ChangesPeer "public final class"
%typemap(javaimports) rgn_java::jni::navigation::ChangesPeer %{
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.navigation.search.SearchChanges.Phase;
%}
%typemap(javafinalize) rgn_java::jni::navigation::ChangesPeer ""
%typemap(javadestruct) rgn_java::jni::navigation::ChangesPeer ""
%typemap(javabody) rgn_java::jni::navigation::ChangesPeer %{
    private long swigCPtr;
    private NativeChanges(long pointer) {super(pointer);swigCPtr=pointer;}
    private static long nonnegative(long value) {
        if(value<0)throw new IllegalArgumentException("Negative change count or limit");
        return value;
    }
    @Override protected void destroy(long pointer) {
        ChangesJni.delete_NativeChanges(pointer);swigCPtr=0;
    }
%}
%rename($ignore, %$isclass) "";
%ignore rgn_java::jni::navigation::ChangesPageStatus;
%rename(NativeChanges) rgn_java::jni::navigation::ChangesPeer;
%nodefaultctor rgn_java::jni::navigation::ChangesPeer;
%ignore rgn_java::jni::navigation::ChangesPeer::ChangesPeer;
%ignore rgn_java::jni::navigation::ChangesPeer::value;
%include "jni/navigation/search/changes.h"

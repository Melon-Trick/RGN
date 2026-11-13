// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
%module(jniclassname="ProfilesJni") ProfileBindings
%pragma(java) jniclassclassmodifiers="final class"
%include <stdint.i>
%{
#include "profile_probe.h"
#include "profile_binding.h"
#include "native_values.h"
#include "jni/support/text.h"
#include <optional>
%}
%include "policies/java_owner.i"
%apply std::uint64_t { std::size_t };
%include "profile_maps.i"
%feature("valuewrapper") rgn::SearchLimits;
%feature("valuewrapper") rgn_probe::ProfileResult;
%feature("valuewrapper") rgn::NavigationProfileBuilder::Routing;

%typemap(in) rgn::NavigationProfileBuilder* { $1 = rgn_probe::ProfileAccess::builder($input); }
%typemap(in) rgn::NavigationProfileBuilder::Routing* {
    $1 = rgn_java::jni::invokeValue<rgn::NavigationProfileBuilder::Routing*>(*jenv,[&] { return rgn_probe::ProfileAccess::routing($input); });
    if(jenv->ExceptionCheck()) return $null;
}
%typemap(in,numinputs=0) rgn::WorkBudget& { $1 = rgn_probe::ProfileAccess::work(jarg1); }
%typemap(in,numinputs=0) std::pmr::memory_resource& { $1 = rgn_probe::ProfileAccess::memory(jarg1); }
%typemap(jni) std::string_view "jstring"
%typemap(jtype) std::string_view "String"
%typemap(jstype) std::string_view "String"
%typemap(javain) std::string_view "$javainput"
%typemap(in) std::string_view (std::optional<std::pmr::vector<char>> bytes) {
    bytes.emplace(rgn_java::jni::invokeValue<std::pmr::vector<char>>(*jenv,[&] {
        return rgn_probe::ProfileAccess::text(*jenv,jarg1,$input);
    }));
    if(jenv->ExceptionCheck()) return $null;
    $1 = std::string_view(bytes->data(),bytes->size());
}
%typemap(out) std::string_view {
    $result = rgn_java::jni::invokeValue<jstring>(*jenv,[&] { return rgn_java::jni::textValue(*jenv,$1); });
}
%typemap(javaout) std::string_view { enter(); try { return $jnicall; } finally { leave(); } }
%typemap(out) rgn::NavigationProfileBuild {
    $result = rgn_java::jni::invokeValue<jobject>(*jenv,[&] { return rgn_probe::ProfileAccess::publish(*jenv,jarg1,std::move($1)); });
}
%typemap(jni) rgn::NavigationProfileBuild "jobject"
%typemap(jtype) rgn::NavigationProfileBuild "ProfileResult"
%typemap(jstype) rgn::NavigationProfileBuild "ProfileResult"
%typemap(javaout) rgn::NavigationProfileBuild { enter(); try { return $jnicall; } finally { leave(); } }
%typemap(jni) rgn_probe::ProfileResult "jobject"
%typemap(jtype) rgn_probe::ProfileResult "ProfileResult"
%typemap(jstype) rgn_probe::ProfileResult "ProfileResult"
%typemap(out) rgn_probe::ProfileResult {
    $result = rgn_java::jni::invokeValue<jobject>(*jenv,[&] { return rgn_probe::ProfileAccess::publish(*jenv,std::move(*(&$1))); });
}
%typemap(javaout) rgn_probe::ProfileResult { enter(); try { return $jnicall; } finally { leave(); } }

%typemap(out) rgn::NavigationProfileBuilder& {
    $result = rgn_java::jni::invokeValue<jlong>(*jenv,[&] {
        rgn_probe::ProfileAccess::checkBuilder(jarg1,$1); return jarg1;
    });
}
%typemap(out) rgn::NavigationProfileBuilder::Routing {
    $result = rgn_java::jni::invokeValue<jlong>(*jenv,[&] {
        rgn_probe::ProfileAccess::routing(jarg1,$1); return jarg1;
    });
}
%typemap(javaout) rgn::NavigationProfileBuilder& { enter(); try { return new ProfileBuilder($jnicall,this); } finally { leave(); } }
%typemap(javaout) rgn::NavigationProfileBuilder& end { enter(); try { $jnicall; return builder; } finally { leave(); } }
%typemap(javaout) rgn::NavigationProfileBuilder::Routing { enter(); try { return new ProfileRouting($jnicall,this); } finally { leave(); } }
%typemap(javaout) rgn::NavigationProfileBuilder::Routing domains,
             rgn::NavigationProfileBuilder::Routing search,
             rgn::NavigationProfileBuilder::Routing commonRepair,
             rgn::NavigationProfileBuilder::Routing repair {
    enter(); try { $jnicall; return this; } finally { leave(); }
}

%define RGN_PROFILE_VIEW(TYPE)
%typemap(javabase) TYPE "NativeOwner.View"
%typemap(javaclassmodifiers) TYPE "public final class"
%typemap(javaimports) TYPE %{
import java.math.BigInteger;
import rgn.internal.jni.support.NativeOwner;
%}
%typemap(javafinalize) TYPE ""
%typemap(javadestruct) TYPE ""
%enddef
RGN_PROFILE_VIEW(rgn::NavigationProfileBuilder)
RGN_PROFILE_VIEW(rgn::NavigationProfileBuilder::Routing)
%typemap(javabody) rgn::NavigationProfileBuilder %{
    private final long swigCPtr;
    private final ProfileAssembly assembly;
    ProfileBuilder(long pointer,ProfileAssembly assembly) {
        super(assembly); this.assembly=assembly; swigCPtr=pointer;
    }
    ProfileAssembly bindingOwner() { return assembly; }
%}
%typemap(javabody) rgn::NavigationProfileBuilder::Routing %{
    private final long swigCPtr;
    private final ProfileBuilder builder;
    ProfileRouting(long pointer,ProfileBuilder builder) {
        super(builder.bindingOwner()); this.builder=builder; swigCPtr=pointer;
    }
%}
RGN_UNIQUE_OWNER(rgn_probe::ProfileAssembly)
RGN_UNIQUE_OWNER(rgn_probe::ProfileResult)
%rename($ignore, %$isclass) "";
%rename(ProfileBuilder) rgn::NavigationProfileBuilder;
%rename(ProfileRouting) rgn::NavigationProfileBuilder::Routing;
%feature("flatnested") rgn::NavigationProfileBuilder::Routing;
%nodefaultctor rgn::NavigationProfileBuilder;
%nodefaultdtor rgn::NavigationProfileBuilder;
%nodefaultctor rgn::NavigationProfileBuilder::Routing;
%nodefaultdtor rgn::NavigationProfileBuilder::Routing;
%ignore rgn::NavigationProfileBuilder::NavigationProfileBuilder;
%include "profile_selection.i"
%include "profile_declarations.i"
%rename("%s") rgn_probe::ProfileAssembly;
%rename("%s") rgn_probe::ProfileResult;
%ignore rgn_probe::ProfileResult::ProfileResult;
%include "profile_probe.h"

%module(jniclassname="FactoryJni") FactoryNative
%pragma(java) moduleclassmodifiers="final class"
%pragma(java) jniclassclassmodifiers="final class"
%pragma(java) moduleimports=%{
import java.util.Objects;
import rgn.support.Status;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
%}
%pragma(java) jniclassimports=%{
import rgn.support.Status;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchSpace;
%}
%pragma(java) modulecode=%{
    private static long nonnegative(long value) {
        if(value<0)throw new IllegalArgumentException("Negative factory count");
        return value;
    }
%}
%include <stdint.i>
%{
#include "jni/navigation/search/factory.h"
#include "factory_values.h"
#include "rgn_internal_jni_navigation_search_FactoryJni.h"
%}
%exception {
    const bool completed=rgn_java::jni::invokeValue<bool>(*jenv,[&]{$action return true;});
    if(!completed || jenv->ExceptionCheck())return $null;
}
%exception rgn_java::jni::navigation::factory::create {
    const bool completed=rgn_java::jni::invoke<bool>(*jenv,[&]{$action return true;});
    if(!completed || jenv->ExceptionCheck())return $null;
}
%exception rgn_java::jni::navigation::factory::add {
    const bool completed=rgn_java::jni::invoke<bool>(*jenv,[&]{$action return true;});
    if(!completed || jenv->ExceptionCheck())return $null;
}
%exception rgn_java::jni::navigation::factory::inspect {
    const bool completed=rgn_java::jni::invoke<bool>(*jenv,[&]{$action return true;});
    if(!completed || jenv->ExceptionCheck())return $null;
}
%include "jni_arguments.i"
%include "factory_maps.i"
%feature("valuewrapper") rgn::SearchLimits;
namespace rgn {struct SearchLimits;struct SearchState;}
%rename($ignore,%$isclass) "";
%ignore rgn_java::jni::navigation::factory::OperationStatus;
%ignore rgn_java::jni::navigation::factory::makeRegistryPeer;
%ignore rgn_java::jni::navigation::factory::lifecycle;
%ignore rgn_java::jni::navigation::factory::failedConversion;
%include "jni/navigation/search/factory.h"

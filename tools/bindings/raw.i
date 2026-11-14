%module(jniclassname="RawJni") RawNative
%pragma(java) moduleclassmodifiers="final class"
%pragma(java) jniclassclassmodifiers="final class"
%pragma(java) moduleimports=%{
import java.util.Objects;
import java.util.Optional;
import rgn.support.Status;
import rgn.navigation.search.SearchSpace;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.RevisableSearchGraph;
%}
%pragma(java) jniclassimports=%{
import java.util.Optional;
import rgn.support.Status;
import rgn.navigation.search.SearchSpace;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.RevisableSearchGraph;
%}
%pragma(java) modulecode=%{
private static long nonnegative(long value){if(value<0)throw new IllegalArgumentException("Negative raw query count");return value;}
%}
%include <stdint.i>
%{
#include "jni/navigation/search/raw/query.h"
#include "raw_values.h"
#include "rgn_internal_jni_navigation_search_RawJni.h"
%}
%exception {
const bool completed=rgn_java::jni::invokeValue<bool>(*jenv,[&]{$action return true;});
if(!completed || jenv->ExceptionCheck())return $null;
}
%include "jni_arguments.i"
%typemap(in,numinputs=0) JNIEnv* {$1=jenv;}
%typemap(javain) rgn_java::jni::navigation::factory::CallbackInput "$javainput"
%typemap(jni) rgn_java::jni::navigation::raw::Handle "jlong"
%typemap(jtype) rgn_java::jni::navigation::raw::Handle "long"
%typemap(jstype) rgn_java::jni::navigation::raw::Handle "long"
%typemap(javain) rgn_java::jni::navigation::raw::Handle "$javainput"
%typemap(in) rgn_java::jni::navigation::raw::Handle {$1.value=reinterpret_cast<rgn_java::jni::navigation::raw::Peer*>(static_cast<std::uintptr_t>($input));}
%typemap(jni) jobject "jobject"
%typemap(out) jobject {$result=$1;}
%typemap(javaout) jobject {return $jnicall;}
%define RAW_RESULT(function, type)
%typemap(jtype) jobject function type
%typemap(jstype) jobject function type
%enddef
RAW_RESULT(openStatic,"NativeRawQuery.StaticBuild")
RAW_RESULT(openIncremental,"NativeRawQuery.IncrementalBuild")
RAW_RESULT(staticQuery,"RawValues.StaticReport")
RAW_RESULT(incrementalQuery,"RawValues.IncrementalReport")
RAW_RESULT(copyStatic,"NativeRawQuery.StaticCopy")
RAW_RESULT(copyIncremental,"NativeRawQuery.IncrementalCopy")
RAW_RESULT(mutate,"NativeRawQuery.Mutation")
RAW_RESULT(failure,"Optional<Throwable>")
%include "raw_maps.i"
// Mutation role is the same closed operation as the incremental factory.
%typemap(jni) rgn_java::jni::navigation::incremental::Operation "jobject"
%typemap(jtype) rgn_java::jni::navigation::incremental::Operation "IncrementalAlgorithm.Operation"
%typemap(jstype) rgn_java::jni::navigation::incremental::Operation "IncrementalAlgorithm.Operation"
%typemap(javain) rgn_java::jni::navigation::incremental::Operation "Objects.requireNonNull($javainput)"
%typemap(in) rgn_java::jni::navigation::incremental::Operation {
 $1=rgn_java::jni::invokeValue<rgn_java::jni::navigation::incremental::Operation>(*jenv,[&]{return rgn_java::jni::navigation::incremental::values::readValue<rgn_java::jni::navigation::incremental::Operation>(*jenv,$input);});if(jenv->ExceptionCheck())return $null;
}
%{
#include "incremental_values.h"
%}
%feature("valuewrapper") rgn::SearchLimits;
namespace rgn {struct SearchState;struct SearchLimits;}
%rename($ignore,%$isclass) "";
%ignore rgn_java::jni::navigation::raw::Operation;
%ignore rgn_java::jni::navigation::raw::failedConversion;
%include "jni/navigation/search/raw/query.h"

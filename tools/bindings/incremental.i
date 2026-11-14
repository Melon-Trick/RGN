%module(jniclassname="IncrementalJni") IncrementalNative
%pragma(java) moduleclassmodifiers="final class"
%pragma(java) jniclassclassmodifiers="final class"
%pragma(java) moduleimports=%{
import java.util.Objects;
import rgn.support.Status;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
%}
%pragma(java) jniclassimports=%{
import rgn.support.Status;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
%}
%pragma(java) modulecode=%{
private static long nonnegative(long value){if(value<0)throw new IllegalArgumentException("Negative incremental count");return value;}
%}
%include <stdint.i>
%{
#include "jni/navigation/search/incremental/factory.h"
#include "incremental_values.h"
#include "rgn_internal_jni_navigation_search_IncrementalJni.h"
%}
%exception {
const bool completed=rgn_java::jni::invokeValue<bool>(*jenv,[&]{$action return true;});
if(!completed || jenv->ExceptionCheck())return $null;
}
%exception rgn_java::jni::navigation::incremental::add {
const bool completed=rgn_java::jni::invoke<bool>(*jenv,[&]{$action return true;});
if(!completed || jenv->ExceptionCheck())return $null;
}
%include "jni_arguments.i"
%typemap(out) rgn::SearchState {$result=std::bit_cast<jlong>($1.value);}
%typemap(javaout) rgn::SearchState {return $jnicall;}
%include "incremental_maps.i"
namespace rgn {struct SearchState;}
%rename($ignore,%$isclass) "";
%ignore rgn_java::jni::navigation::incremental::Operation;
%ignore rgn_java::jni::navigation::incremental::failedConversion;
%include "jni/navigation/search/incremental/factory.h"

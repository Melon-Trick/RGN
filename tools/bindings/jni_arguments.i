// Owned common scalar and borrowed JVM argument policies.
%typemap(jni) std::uint64_t "jlong"
%typemap(jtype) std::uint64_t "long"
%typemap(jstype) std::uint64_t "long"
%typemap(javain) std::uint64_t "nonnegative($javainput)"
%typemap(in) std::uint64_t {
    $1=rgn_java::jni::invokeValue<std::uint64_t>(*jenv,[&]{return rgn_java::jni::generated::countValue<std::uint64_t>($input);});
    if(jenv->ExceptionCheck())return $null;
}
%typemap(out) std::uint64_t {
    $result=rgn_java::jni::invokeValue<jlong>(*jenv,[&]{return rgn_java::jni::generated::countValue($1);});
}
%typemap(javaout) std::uint64_t {return $jnicall;}
%apply std::uint64_t {std::size_t};
%typemap(jni) rgn::SearchState "jlong"
%typemap(jtype) rgn::SearchState "long"
%typemap(jstype) rgn::SearchState "long"
%typemap(javain) rgn::SearchState "$javainput"
%typemap(in) rgn::SearchState {$1=rgn::SearchState{std::bit_cast<std::uint64_t>($input)};}
%typemap(jni) rgn_java::jni::navigation::factory::WorkspaceAddress "jlong"
%typemap(jtype) rgn_java::jni::navigation::factory::WorkspaceAddress "long"
%typemap(jstype) rgn_java::jni::navigation::factory::WorkspaceAddress "long"
%typemap(out) rgn_java::jni::navigation::factory::WorkspaceAddress {$result=std::bit_cast<jlong>(static_cast<std::uint64_t>($1.value));}
%typemap(javaout) rgn_java::jni::navigation::factory::WorkspaceAddress {return $jnicall;}
%typemap(jni) rgn_java::jni::navigation::factory::RegistryHandle "jlong"
%typemap(jtype) rgn_java::jni::navigation::factory::RegistryHandle "long"
%typemap(jstype) rgn_java::jni::navigation::factory::RegistryHandle "long"
%typemap(javain) rgn_java::jni::navigation::factory::RegistryHandle "$javainput"
%typemap(in) rgn_java::jni::navigation::factory::RegistryHandle {$1.value=reinterpret_cast<rgn_java::jni::navigation::RegistryPeer*>(static_cast<std::uintptr_t>($input));}
%typemap(jni) rgn_java::jni::navigation::factory::CallbackInput "jobject"
%typemap(jtype) rgn_java::jni::navigation::factory::CallbackInput "Object"
%typemap(jstype) rgn_java::jni::navigation::factory::CallbackInput "Object"
%typemap(javain) rgn_java::jni::navigation::factory::CallbackInput "Objects.requireNonNull($javainput)"
%typemap(in) rgn_java::jni::navigation::factory::CallbackInput {$1.value=$input;}
%typemap(jni) rgn_java::jni::navigation::factory::TextInput "jstring"
%typemap(jtype) rgn_java::jni::navigation::factory::TextInput "String"
%typemap(jstype) rgn_java::jni::navigation::factory::TextInput "String"
%typemap(javain) rgn_java::jni::navigation::factory::TextInput "Objects.requireNonNull($javainput)"
%typemap(in) rgn_java::jni::navigation::factory::TextInput {$1.value=$input;}

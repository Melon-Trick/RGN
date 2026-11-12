// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "query_context.h"
#include "call.h"
#include "rgn_internal_jni_support_NativeQueryContext.h"
#include <rgn/support/quota_resource.h>
#include <atomic>
#include <bit>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace rgn_java::jni {
namespace {
thread_local QueryScope* activeScope{};
std::atomic<jlong> nextToken{1};
jlong reserveToken() {
    // K CAS attempts: O(K) time (O(1) uncontended), O(1) storage. The terminal
    // value is a permanent exhaustion sentinel; identities never wrap/reuse.
    auto token = nextToken.load();
    while (token != std::numeric_limits<jlong>::max()) {
        if (nextToken.compare_exchange_weak(token, token + 1))
            return token;
    }
    throw std::overflow_error("Native scope identity exhausted");
}
}
QueryScope::QueryScope(rgn::WorkContext& context)
    : context_(context), allocations_(&context.memory),
      token_(activeScope ? throw std::logic_error("Unmasked parent query scope") : reserveToken()) {
    activeScope = this;
}
QueryScope::~QueryScope() {
    // B allocations/N payload bytes: O(B) cleanup, O(B) metadata plus O(N)
    // payload charged to the supplied scratch. PMR/VM costs excluded. An outer
    // monotonic resource may retain chunks until its owning attempt returns.
    for (const auto& block : allocations_)
        context_.memory.deallocate(block.pointer, block.bytes, block.alignment);
    if (activeScope != this)
        std::terminate();
    activeScope = nullptr;
}
QueryScope* QueryScope::current() noexcept {
    return activeScope;
}
QueryScope* QueryScope::find(JNIEnv& env, jlong token) noexcept {
    if (!activeScope || activeScope->token_ != token) {
        raise(env, "java/lang/IllegalStateException", "Expired, suspended or wrong-thread scope");
        return nullptr;
    }
    return activeScope;
}
ResourceFailure QueryScope::failure() const noexcept {
    return context_.work.exhausted() ? ResourceFailure::workLimit : failure_;
}
void* QueryScope::allocate(std::size_t bytes, std::size_t alignment) {
    // A failed grant is final for this scope. O(1) guard, no upstream work or
    // metadata growth after failure; allocator/VM costs remain excluded.
    if (failure() != ResourceFailure::none)
        return nullptr;
    try {
        auto* pointer = context_.memory.allocate(bytes, alignment);
        try {
            allocations_.push_back({pointer, bytes, alignment});
        } catch (...) {
            context_.memory.deallocate(pointer, bytes, alignment);
            throw;
        }
        return pointer;
    } catch (const rgn::QuotaResource::LimitExceeded&) {
        if (failure_ == ResourceFailure::none)
            failure_ = ResourceFailure::memoryLimit;
    } catch (const std::bad_alloc&) {
        if (failure_ == ResourceFailure::none)
            failure_ = ResourceFailure::allocationFailure;
    }
    return nullptr;
}
SuspendedQueryScope::SuspendedQueryScope(QueryScope& parent) : parent_(parent) {
    if (activeScope != &parent)
        throw std::logic_error("Inactive parent query scope");
    activeScope = nullptr;
}
SuspendedQueryScope::~SuspendedQueryScope() {
    if (activeScope)
        std::terminate();
    activeScope = &parent_;
}
}
using namespace rgn_java::jni;
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_support_NativeQueryContext_remaining(JNIEnv* env,
                                                                                   jclass,
                                                                                   jlong token) {
    auto* scope = QueryScope::find(*env, token);
    return scope ? static_cast<jlong>(scope->context().work.limit() - scope->context().work.used())
                 : 0;
}
JNIEXPORT jboolean JNICALL Java_rgn_internal_jni_support_NativeQueryContext_consumeCredits(
    JNIEnv* env, jclass, jlong token, jlong credits) {
    auto* scope = QueryScope::find(*env, token);
    if (!scope)
        return JNI_FALSE;
    if (credits < 0) {
        raise(*env, "java/lang/IllegalArgumentException", "Negative native credits");
        return JNI_FALSE;
    }
    return scope->context().work.consume(static_cast<std::uint64_t>(credits));
}
JNIEXPORT jlong JNICALL Java_rgn_internal_jni_support_NativeQueryContext_allocateScratch(
    JNIEnv* env, jclass, jlong token, jlong bytes, jlong alignment) {
    auto* scope = QueryScope::find(*env, token);
    if (!scope)
        return 0;
    if (bytes <= 0 || alignment <= 0
        || static_cast<std::uint64_t>(bytes) > std::numeric_limits<std::size_t>::max()
        || static_cast<std::uint64_t>(alignment) > std::numeric_limits<std::size_t>::max()
        || !std::has_single_bit(static_cast<std::uint64_t>(alignment))) {
        raise(*env, "java/lang/IllegalArgumentException", "Invalid native scratch request");
        return 0;
    }
    try {
        const auto pointer = reinterpret_cast<std::uintptr_t>(
            scope->allocate(static_cast<std::size_t>(bytes), static_cast<std::size_t>(alignment)));
        static_assert(sizeof(pointer) <= sizeof(jlong));
        return std::bit_cast<jlong>(static_cast<std::uint64_t>(pointer));
    } catch (const std::exception& error) {
        raise(*env, "java/lang/IllegalStateException", error.what());
    } catch (...) {
        raise(*env, "java/lang/IllegalStateException", "Unexpected native allocator failure");
    }
    return 0;
}

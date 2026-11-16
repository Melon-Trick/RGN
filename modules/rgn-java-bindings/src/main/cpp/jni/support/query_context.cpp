// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "query_context.h"
#include "call.h"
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
QueryScope::QueryScope(rgn::WorkContext& context, std::pmr::monotonic_buffer_resource* arena)
    : context_(context), arena_(arena), allocations_(&context.memory),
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
        if (arena_)
            return arena_->allocate(bytes, alignment);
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

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <jni.h>
#include <rgn/support/work_context.h>
#include <memory_resource>
#include <vector>

namespace rgn_java::jni {
enum class ResourceFailure {
    none,
    workLimit,
    memoryLimit,
    allocationFailure
};
// Stack-borrowed synchronous work/scratch. This is technical support, not a
// movement/search status. A family maps the failure to its own result type.
class QueryScope {
public:
    // An explicit synchronous arena owns and releases all its allocations.
    // Other callers retain the existing individually tracked scratch.
    explicit QueryScope(rgn::WorkContext&, std::pmr::monotonic_buffer_resource* arena = nullptr);
    ~QueryScope();
    QueryScope(const QueryScope&) = delete;
    QueryScope& operator=(const QueryScope&) = delete;
    static QueryScope* current() noexcept;
    static QueryScope* find(JNIEnv&, jlong token) noexcept;
    jlong token() const noexcept {
        return token_;
    }
    rgn::WorkContext& context() const noexcept {
        return context_;
    }
    ResourceFailure failure() const noexcept;
    void* allocate(std::size_t bytes, std::size_t alignment);

private:
    struct Allocation {
        void* pointer;
        std::size_t bytes, alignment;
    };
    rgn::WorkContext& context_;
    std::pmr::monotonic_buffer_resource* const arena_;
    std::pmr::vector<Allocation> allocations_;
    const jlong token_;
    ResourceFailure failure_{};
};

// Mask the parent during a synchronous query that creates its own child scope.
// Existing payload memory remains owned until the parent ends; no grant is reset.
class SuspendedQueryScope {
public:
    explicit SuspendedQueryScope(QueryScope&);
    ~SuspendedQueryScope();
    SuspendedQueryScope(const SuspendedQueryScope&) = delete;
    SuspendedQueryScope& operator=(const SuspendedQueryScope&) = delete;

private:
    QueryScope& parent_;
};
}

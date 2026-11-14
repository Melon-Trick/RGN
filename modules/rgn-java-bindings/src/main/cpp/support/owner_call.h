// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
namespace rgn_java::support {
// A technical owner-call exclusion scope, shared by the language backends.
// Pure value operations do not create a scope. Nested native services preserve
// their parent's exclusion; public entry points check busy() before construction.
class OwnerCallGuard {
public:
    OwnerCallGuard() noexcept;
    ~OwnerCallGuard();
    OwnerCallGuard(const OwnerCallGuard&) = delete;
    OwnerCallGuard& operator=(const OwnerCallGuard&) = delete;
    static bool busy() noexcept;

private:
    bool previous_;
};
}

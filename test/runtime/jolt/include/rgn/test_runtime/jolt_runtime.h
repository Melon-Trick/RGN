#pragma once

namespace rgn::test_runtime {

// Lease on this linked Jolt instance's registration, not on a physics world.
// Acquire before constructing any Jolt resource; destroy resources/join their
// jobs before releasing. Leases may overlap on different threads. The last
// lease unregisters only a Factory created by this owner. A host-provided
// Factory must already be registered and outlive every lease and Jolt resource;
// its owner must serialize external registration, teardown and allocator changes.
// Never replace Factory/allocators while leases/resources exist. This contract
// covers one linked runtime; independently loaded Jolt copies need host wiring.
// An incomplete host allocator throws std::logic_error before registration;
// allocation/registration exceptions propagate without retaining a lease.
class JoltRuntimeLease final {
public:
    JoltRuntimeLease();
    ~JoltRuntimeLease();
    JoltRuntimeLease(const JoltRuntimeLease&) = delete;
    JoltRuntimeLease& operator=(const JoltRuntimeLease&) = delete;
    JoltRuntimeLease(JoltRuntimeLease&&) = delete;
    JoltRuntimeLease& operator=(JoltRuntimeLease&&) = delete;
};

} // namespace rgn::test_runtime

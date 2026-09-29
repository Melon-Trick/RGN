# Java resource destruction owner

`NativeResource` now accepts an optional immutable thread for its first close.
The legacy constructor leaves close unrestricted. Admission checks ownership and
active borrows before publishing the null handle; refusal preserves the resource.
Destruction and cleanup hooks still run outside the monitor. Already closed
handles remain idempotent on every thread. No new user callback runs under a lock.

The dependency-free lifecycle suite checks wrong-thread refusal, an owner closing
while a worker borrows the handle, then successful owner cleanup and cross-thread
idempotence. Existing cleanup reentrance, exception and borrowed-close tests pass.
This is a destruction policy, not general thread safety for resource operations.

Gradle `check` and `nativeTest` pass through `development.py` in **11.51 seconds**
(`java-owner/20260929-124628-6d4739fc`); existing compiled classes are reused.
The first manual invocation passed Java contracts but omitted the correct Gradle
system properties for the ABI tool; its setup failure is retained separately.

This foundation prepares the owned avoidance jobs. It does not claim that their
asynchronous native/C/Java/Studio integration is already delivered.

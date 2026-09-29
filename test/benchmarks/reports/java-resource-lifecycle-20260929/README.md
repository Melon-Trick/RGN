# Java resource cleanup ownership

`NativeResource.close()` previously held its Java monitor while invoking the extensible
`destroy()` and `afterClose()` hooks. A hook waiting for an owned worker callback could
deadlock: that callback needed the monitor to observe the already closed handle and
reject a new borrow. This concerns cleanup callbacks; ordinary concurrent operations
and close remain outside the documented thread-safety contract.

The same regression fails before the fix after its bounded two-second callback join.
After the fix, four checks pass: callbacks from both cleanup hooks, refusal of close
during an active borrow, and exactly-once final cleanup after a destruction exception.
Closed state is published under the monitor; native destruction and final cleanup run
after releasing it. Reentrant close sees the closed owner and does not repeat cleanup.

The isolated proof compiled only the changed runtime unit and the new test against
existing Gradle dependency classes, with Microsoft JDK 25.0.3, release 25, all warnings
and warnings-as-errors. See [results](results.json). The retained test is
`bindings/java/src/test/java/fr/vriege/beyondthestar/JavaResourceLifecycleTest.java`.
Its calls are included in the existing dependency-free `contractTest` task.

Official validation: `bindings/java/gradlew.bat contractTest --console=plain` with
`JAVA_HOME=C:/Users/vriegert/.jdks/ms-25.0.3` passed `compileJava`, `compileTestJava` and
`contractTest` in 13 seconds on 29 September 2026. Spotless then formatted only the
runtime file and new test through its `spotlessIdeHook` absolute-path selector.
No native test, Javadoc or publication campaign is claimed by this report.

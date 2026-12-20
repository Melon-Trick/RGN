# Profile creation and request derivation

The JNI adapter now has one owner for handle limits, conversion memory, work reporting and translation of catalogue, profile, text, quota and allocation failures. The two operations still use different native entry points. Creation charges its initial credit and records capture and staging. Derivation checks the parent, revisions and permissions. An operation borrows its working state on the stack. Reporting happens inside the original JNI frame so a saved callback cause remains valid.

The kernel continues to resolve the [profile and request layers](../cpp/navigation/README.md). The [Java API](../java/navigation/README.md) has no new ownership or configuration rules.

## Contract checks

The original test expected every section in the enum to have a profile origin. This failed on the unchanged Windows library at `5ddc6ce1f`. The fixture supplies twelve sections. Both optional route policies are absent. The corrected test checks the exact cardinality, all twelve origins and both absent values. It passes on both Windows libraries. The separate public composition contract checks common, profile and request origins for an explicitly selected corridor preference.

Seven checks passed on both Windows x64 Release and Linux x64 Debug with JDK 25 and `-Xcheck:jni`. They cover JNI composition, contracts, ownership, resources and consumers, plus the public request and composition suites including Ground and Volume. No JVM warnings were reported. Refusing a quota is exercised separately from actual system allocation failure. No system OOM was induced.

## Paired Release measurements

Each of 21 pairs used fresh Windows JVMs with alternating order, OpenJDK 25.0.1, `-Xbatch -XX:TieredStopAtLevel=1`, the same classes and the original or updated Release DLL. Each process warmed up for 200 iterations before timing 2,000. Percentiles use nearest rank. Per iteration, create a fresh root with the single surface movement from the request fixture, derive an empty request at revision (203, 1), verify the reported request revision and close child then parent. Reuse the immutable request across iterations. The timed loop in the test package is equivalent to the following.

```java
try (var parent = ProfileRequestContract.root(ProfileRequestContract.builder());
     var child = parent.forRequest(request, ProfileRequestContract.RESOLUTION)) {
    if (!child.requestReport().orElseThrow().configuration().request()
            .orElseThrow().equals(request.revision()))
        throw new AssertionError();
}
```

| Metric | Before | After |
|---|---:|---:|
| Wall time per batch, median | 329.14 ms | 324.76 ms |
| Wall time per batch, p95 | 366.84 ms | 333.98 ms |
| Calling thread CPU per batch, median | 296.88 ms | 296.88 ms |
| Calling thread CPU per batch, p95 | 328.13 ms | 312.50 ms |
| Java bytes per iteration, median | 5,400 | 5,400 |

The median paired wall time ratio was 0.988. CPU timing has coarse resolution. Allocation counters measure the Java thread and exclude native allocations. There is no demonstrated speedup. The reason to keep the change is a single reporting contract. These operations have no world traversal, actuator, first command or arrival. They cannot explain Voyager latency on their own.

## CPU attribution

[Before](autonomy-profile-before.svg) and [after](autonomy-profile-after.svg) use Linux Debug under WSL, OpenJDK 25, the same JVM options plus preserved frame pointers, 200 warmup and 20,000 measured iterations. Capture the full process with perf at 199 Hz using user CPU clock and frame pointer stacks. Collapse with the pinned FlameGraph tools. Retain stacks rooted at the native profile entry points, including warmup, normalize anonymous JIT map names and render with minimum width 2. Percentages use the retained period weight. JVM-only work above the native boundary is excluded.

| Function | Before inclusive | After inclusive | Before self | After self |
|---|---:|---:|---:|---:|
| JNI GetFieldID | 19.6% | 17.1% | 1.1% | 1.3% |
| JNI FindClass | 10.2% | 11.8% | 0.0% | 0.8% |
| SymbolTable lookup_shared | 6.9% | 6.4% | 6.9% | 6.4% |
| FieldInfoReader read_field_info | 5.7% | 5.3% | 5.7% | 5.3% |

Each run issues 20,200 creations and 20,200 derivations. The shared boundary removes duplicated logic, with no lookup elimination. These samples identify metadata lookup as a candidate for a separate experiment. Inclusive costs overlap. A zero sample count does not prove a zero cost.

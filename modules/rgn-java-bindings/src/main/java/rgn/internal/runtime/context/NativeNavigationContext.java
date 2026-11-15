// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.context;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.ref.Reference;
import java.util.Objects;
import java.util.List;
import rgn.movement.HostMovementModel;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.volume.VolumeGeometry;
import rgn.internal.runtime.geometry.NativeGroundMesh;
import rgn.internal.runtime.geometry.NativeVolume;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationContextReport;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.ffm.RgnVolumeVariant;
import rgn.internal.runtime.search.NavigationRegistryBindings;
import rgn.internal.runtime.movement.catalogue.NativeMovementCatalogue;
import rgn.internal.transport.source.MovementSourceWire;
import rgn.navigation.context.NavigationContext.Source;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire;
import rgn.internal.transport.context.SourceCompositionWire;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.VolumeResource;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.IncrementalRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** One native context, retained sampler scope and optional shared search root.
 * No geometry/profile Java input table retained. */
public final class NativeNavigationContext implements NavigationContext {
    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final HostCallbacks callbacks;
    private final Report report;
    private MemorySegment handle;
    private NavigationRegistryBindings registries;
    private NativeVolume provider;
    private List<HostMovementModel> modelRoots;
    private boolean busy;

    private NativeNavigationContext(MemorySegment handle, Arena lifetime, HostCallbacks callbacks,
                                    Report report, NavigationRegistryBindings registries,
                                    NativeVolume provider, List<HostMovementModel> modelRoots) {
        this.modelRoots = modelRoots;
        this.registries = registries;
        this.provider = provider;
        this.handle = handle;
        this.lifetime = lifetime;
        this.callbacks = callbacks;
        this.report = report;
    }
    @FunctionalInterface
    private interface Setup {
        int create(Payload wire, Arena lifetime, HostCallbacks callbacks, MemorySegment output,
                   MemorySegment report, MemorySegment search);
        default HostCallbacks callbacks() { return new HostCallbacks(); }
        default List<HostMovementModel> takeModelRoots() { return List.of(); }
    }
    private static NativeNavigationContext create(Limits limits, SearchRegistry search,
                                                  IncrementalRegistry repair, Setup setup) {
        return create(limits, search, repair, setup, null);
    }
    private static NativeNavigationContext create(Limits limits, SearchRegistry search,
                                                  IncrementalRegistry repair, Setup setup,
                                                  NativeVolume provider) {
        Objects.requireNonNull(limits);
        var lifetime = Arena.ofConfined();
        var callbacks = provider == null ? setup.callbacks() : provider.diagnosticsRoot();
        var handle = MemorySegment.NULL;
        boolean transferred = false;
        var bindings = new NavigationRegistryBindings(search, repair);
        try (var selected = bindings.borrow(); var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            try {
                var output = wire.allocate(ADDRESS);
                var reportBuffer = RgnNavigationContextReport.allocate(wire);
                int status;
                try {
                    status = setup.create(wire, lifetime, callbacks, output, reportBuffer,
                                          selected.write(wire));
                } finally {
                    handle = output.get(ADDRESS, 0);
                }
                var code = NativeStatus.decode(status);
                // Reentrant C calls intentionally leave all output records untouched.
                var report = code == Status.REENTRANT
                                 ? new Report(code, 0, 0, wire.used(), 0, 0, 0, 0, 0, 0)
                                 : ContextWire.report(reportBuffer, wire.used());
                if (report.status() != code)
                    throw new LinkageError("RGN context report/status mismatch");
                if (report.status() != Status.READY)
                    throw new CreationException(report, callbacks.failure());
                if (handle.equals(MemorySegment.NULL))
                    throw new LinkageError("Missing native context");
                var context =
                    new NativeNavigationContext(handle, lifetime, callbacks, report, bindings,
                                                provider, setup.takeModelRoots());
                transferred = true;
                return context;
            } catch (PlanningException failed) {
                throw new CreationException(
                    new Report(failed.report().status(), 0, 0, wire.used(), 0, 0, 0, 0, 0, 0),
                    failed.getCause());
            } catch (SearchException refused) {
                throw new CreationException(
                    new Report(refused.status(), 0, 0, wire.used(), 0, 0, 0, 0, 0, 0), refused);
            }
        } finally {
            if (!transferred) {
                if (!handle.equals(MemorySegment.NULL))
                    RgnNative.rgnNavigationContextDestroy(handle);
                lifetime.close();
            }
        }
    }
    public static NavigationContext ground(Ground setup, Sampler sampler, Limits limits) {
        return ground(setup, sampler, limits, null, null);
    }
    public static NavigationContext ground(Ground setup, Sampler sampler, Limits limits,
                                           SearchRegistry search) {
        return ground(setup, sampler, limits, search, null);
    }
    public static NavigationContext ground(Ground setup, Sampler sampler, Limits limits,
                                           SearchRegistry search, IncrementalRegistry repair) {
        Objects.requireNonNull(setup);
        Objects.requireNonNull(sampler);
        return create(limits, search, repair,
                      (wire, lifetime, callbacks, output, report, registry) -> {
                          var geometry = ContextWire.ground(wire, setup);
                          var source = ContextWire.groundSource(wire, setup);
                          var triangles = ContextWire.triangles(wire, setup);
                          var caps = ContextWire.limits(wire, limits);
                          var sample = GroundHostWire.sampler(sampler, lifetime, callbacks);
                          return RgnNative.rgnNavigationContextGroundWithRegistries(
                              registry, geometry, source, triangles,
                              triangles.byteSize() / RgnTriangle.sizeof(), sample,
                              MemorySegment.NULL, caps, output, report);
                      });
    }
    public static NavigationContext volume(Volume setup, Classifier classifier, Limits limits) {
        return volume(setup, classifier, limits, null, null);
    }
    public static NavigationContext volume(Volume setup, Classifier classifier, Limits limits,
                                           SearchRegistry search) {
        return volume(setup, classifier, limits, search, null);
    }
    public static NavigationContext volume(Volume setup, Classifier classifier, Limits limits,
                                           SearchRegistry search, IncrementalRegistry repair) {
        Objects.requireNonNull(setup);
        Objects.requireNonNull(classifier);
        return create(
            limits, search, repair, (wire, lifetime, callbacks, output, report, registry) -> {
                var revision = RgnRevision.allocate(wire);
                GeometryWire.write(revision, setup.revision());
                var geometry = ContextWire.volume(wire, setup);
                var variants = ContextWire.variants(wire, setup);
                var caps = ContextWire.limits(wire, limits);
                // This stub is consumed synchronously; its temporary scope closes at return.
                try (var classifyScope = Arena.ofConfined()) {
                    var classify = VolumeHostWire.classifier(classifyScope, callbacks, classifier);
                    return RgnNative.rgnNavigationContextVolumeWithRegistries(
                        registry, revision, geometry, variants,
                        variants.byteSize() / RgnVolumeVariant.sizeof(), classify,
                        MemorySegment.NULL, caps, output, report);
                }
            });
    }
    public static NavigationContext ground(GroundMesh mesh, GroundSource source, Sampler sampler,
                                           Limits limits, SearchRegistry search,
                                           IncrementalRegistry repair) {
        Objects.requireNonNull(mesh);
        Objects.requireNonNull(source);
        Objects.requireNonNull(sampler);
        return create(
            limits, search, repair, (wire, lifetime, callbacks, output, report, registry) -> {
                try (var geometry = NativeGroundMesh.borrow(mesh)) {
                    return RgnNative.rgnNavigationContextGroundMesh(
                        geometry.handle(), ContextWire.groundSource(wire, source),
                        GroundHostWire.sampler(sampler, lifetime, callbacks), MemorySegment.NULL,
                        registry, ContextWire.limits(wire, limits), output, report);
                }
            });
    }
    public static NavigationContext volume(VolumeGeometry volume, List<Variant> variants,
                                           VolumeSource source, Limits limits,
                                           SearchRegistry search, IncrementalRegistry repair) {
        Objects.requireNonNull(volume);
        Objects.requireNonNull(variants);
        Objects.requireNonNull(source);
        return create(limits, search,
                      repair, (wire, lifetime, callbacks, output, report, registry) -> {
                          try (var geometry = NativeVolume.borrow(volume)) {
                              callbacks.clearFailure();
                              var values = ContextWire.variants(wire, variants);
                              return RgnNative.rgnNavigationContextVolumeResource(
                                  geometry.handle(), ContextWire.volumeSource(wire, source), values,
                                  values.byteSize() / RgnVolumeVariant.sizeof(), registry,
                                  ContextWire.limits(wire, limits), output, report);
                          }
                      }, NativeVolume.retained(volume));
    }
    public static NavigationContext composition(NavigationSourceComposition setup, Limits limits) {
        return composition(setup, limits, null, null);
    }
    public static NavigationContext composition(NavigationSourceComposition setup, Limits limits,
                                                SearchRegistry search) {
        return composition(setup, limits, search, null);
    }
    public static NavigationContext composition(NavigationSourceComposition setup, Limits limits,
                                                SearchRegistry search, IncrementalRegistry repair) {
        Objects.requireNonNull(setup);
        NativeVolume provider = null;
        if (setup.volume().isPresent() && setup.volume().get().geometry() instanceof
                                              VolumeResource resource)
            provider = NativeVolume.retained(resource.volume());
        return create(
            limits, search, repair, (wire, lifetime, callbacks, output, report, registry) -> {
                try (var call = Arena.ofConfined();
                     var resources = new SourceCompositionWire.Resources(setup)) {
                    callbacks.clearFailure();
                    var input = SourceCompositionWire.write(wire, lifetime, call, callbacks, setup,
                                                            resources, limits.maximumWireBytes());
                    return RgnNative.rgnNavigationContextCompositionWithRegistries(
                        registry, input, ContextWire.limits(wire, limits), output, report);
                }
            }, provider);
    }
    public static NavigationContext source(Source setup, Limits limits, SearchRegistry search,
                                           IncrementalRegistry repair) {
        return create(limits, search, repair,
                      new SourceSetup(Objects.requireNonNull(setup), limits));
    }
    /** Retain only source diagnostics and model capsules, never geometry/setup tables. */
    private static final class SourceSetup implements Setup {
        private Source input;
        private Throwable metadataFailure;
        private List<HostMovementModel> modelRoots = List.of();
        private final Limits limits;
        SourceSetup(Source input, Limits limits) {
            this.input = input;
            this.limits = limits;
        }
        private void metadataFailed(Throwable error) {
            if (metadataFailure == null)
                metadataFailure = error;
        }
        @Override
        public List<HostMovementModel> takeModelRoots() {
            var result = modelRoots;
            modelRoots = List.of();
            return result;
        }
        @Override
        public HostCallbacks callbacks() {
            return new HostCallbacks(null, () -> metadataFailure);
        }
        @Override
        public int create(Payload wire, Arena lifetime, HostCallbacks callbacks,
                          MemorySegment output, MemorySegment report, MemorySegment registries) {
            var setup = input;
            input = null;
            try (var models = NativeMovementCatalogue.borrow(setup.models())) {
                modelRoots = models.modelRoots();
                var adapter = new MovementSourceWire(setup.topology(), lifetime, wire, callbacks,
                                                     this::metadataFailed, setup.callbacks());
                return RgnNative.rgnNavigationContextSource(
                    adapter.binding(), models.handle(), setup.initial(), setup.terminal(),
                    registries, ContextWire.limits(wire, limits), output, report);
            }
        }
    }
    @Override
    public Report report() {
        requireOpen();
        return report;
    }
    @Override
    public AgentPlanRequest agent(long body, AgentPlanRequest.Limits limits) {
        Objects.requireNonNull(limits);
        requireOpen();
        // This retiring C25 entry has no aggregate PMR parameter. Never silently
        // accept a finite JNI cap; its one-argument historical calls remain valid.
        if (limits.maximumPlanBytes() != Long.MAX_VALUE ||
            limits.maximumSessionBytes() != Long.MAX_VALUE)
            throw new IllegalArgumentException(
                "Finite aggregate request limits require the JNI context");
        callbacks.clearFailure();
        busy = true;
        var result = MemorySegment.NULL;
        boolean transferred = false;
        try (var call = Arena.ofConfined()) {
            var wire = new Payload(call, limits.maximumWireBytes());
            var output = wire.allocate(ADDRESS);
            var status =
                NativeStatus.decode(RgnNative.rgnNavigationContextAgent(handle, body, output));
            result = output.get(ADDRESS, 0);
            check(status, callbacks);
            if (result.equals(MemorySegment.NULL))
                throw new LinkageError("Missing native agent request");
            var request = new NativeAgentPlanRequest(this, result, limits);
            transferred = true;
            return request;
        } finally {
            if (!transferred && !result.equals(MemorySegment.NULL))
                RgnNative.rgnAgentRequestDestroy(result);
            Reference.reachabilityFence(this);
            busy = false;
        }
    }
    NavigationRegistryBindings.Call borrowRegistries() {
        return registries.isEmpty() ? null : registries.newQuery().borrow();
    }
    HostCallbacks callbacks() { return callbacks; }
    List<HostMovementModel> modelRoots() { return modelRoots; }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("RGN context belongs to another thread");
    }
    void requireOpen() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            throw new IllegalStateException("RGN context is closed");
        if (busy)
            throw failure(Status.REENTRANT, callbacks);
    }
    static PlanningException failure(Status status, HostCallbacks callbacks) {
        return new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0),
                                     callbacks.failure());
    }
    static void check(Status status, HostCallbacks callbacks) {
        if (status != Status.READY)
            throw failure(status, callbacks);
    }
    @Override
    public void close() {
        requireOwner();
        if (handle.equals(MemorySegment.NULL))
            return;
        requireOpen();
        callbacks.clearFailure();
        busy = true;
        try {
            check(NativeStatus.decode(RgnNative.rgnNavigationContextDestroy(handle)), callbacks);
            handle = MemorySegment.NULL;
            lifetime.close();
            registries = null;
            provider = null;
            modelRoots = List.of();
        } finally {
            Reference.reachabilityFence(this);
            busy = false;
        }
    }
}

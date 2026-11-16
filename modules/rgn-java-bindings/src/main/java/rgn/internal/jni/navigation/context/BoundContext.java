// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Function;
import rgn.geometry.GeometryException;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.volume.VolumeGeometry;
import rgn.internal.jni.geometry.ground.BoundGroundMesh;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.geometry.volume.BoundVolume;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.internal.jni.navigation.search.BoundRegistry;
import rgn.internal.jni.navigation.search.FactoryValues.Selection;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.internal.jni.support.Utf8;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.GroundBuild;
import rgn.navigation.context.NavigationSourceComposition.GroundResource;
import rgn.navigation.context.NavigationSourceComposition.VolumeBuild;
import rgn.navigation.context.NavigationSourceComposition.VolumeResource;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.search.IncrementalRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.Status;

/** Entire public context over its sole captured native owner. No Java lifetime automaton. */
public final class BoundContext extends NativeOwner.View implements NavigationContext {
    private final NativeContext peer;
    private final Report report;
    private BoundContext(NativeContext peer, Report report) {
        super(peer);
        this.peer = peer;
        this.report = report;
    }
    public NativeContext nativeValue() {
        enter();
        leave();
        if (NativeRawQuery.ownerCallActive())
            throw failure(Status.REENTRANT, 0, 0, null);
        return peer;
    }
    private static CreationException failure(Status status, long work, long wire, Throwable cause) {
        return new CreationException(new Report(status, work, 0, wire, 0, 0, 0, 0, 0, 0), cause);
    }
    private static Selection registries(SearchRegistry search, IncrementalRegistry repair) {
        if (search != null && !(search instanceof BoundRegistry) ||
            repair != null && !(repair instanceof BoundRegistry))
            throw new IllegalArgumentException("JNI registry owners required");
        return new Selection(
            search == null ? Optional.empty() : Optional.of(((BoundRegistry)search).nativeValue()),
            repair == null ? Optional.empty() : Optional.of(((BoundRegistry)repair).nativeValue()));
    }
    private static BoundContext create(Limits limits,
                                       Function<Capture, NativeContext.Build> build) {
        return create(limits, false, build);
    }
    private static BoundContext create(Limits limits, boolean copiedInputsOnly,
                                       Function<Capture, NativeContext.Build> build) {
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            throw failure(Status.REENTRANT, 0, 0, null);
        try (var capture = new Capture(limits, copiedInputsOnly)) {
            try {
                return capture.publish(build.apply(capture));
            } catch (ArithmeticException overflow) {
                throw failure(Status.MEMORY_LIMIT, capture.work, capture.wire, overflow);
            }
        } catch (WrongThreadException wrong) {
            throw failure(Status.WRONG_THREAD, 0, 0, wrong);
        } catch (GeometryException error) {
            throw failure(error.status(), 0, 0, error);
        } catch (SearchException error) {
            throw failure(error.status(), 0, 0, error);
        }
    }
    /** Six public factory inputs share this fixed-size setup accumulator. No tables retained.
     * Geometry stages are sequential, so logical/conversion peaks use max, retained geometry
     * uses sum, and work uses sum. Host/JVM/control allocation costs remain separate. */
    private static final class Capture implements AutoCloseable {
        final Limits limits;
        final boolean copiedInputsOnly;
        final ContextControls controls = NativeContext.controls();
        long work, wire, geometryBytes, geometryControls;
        GroundMesh temporaryGround;
        VolumeGeometry temporaryVolume;
        Capture(Limits limits, boolean copiedInputsOnly) {
            this.limits = limits;
            this.copiedInputsOnly = copiedInputsOnly;
        }
        void input(long bytes) {
            wire = Math.max(wire, bytes);
            if (wire > limits.maximumWireBytes())
                throw failure(Status.MEMORY_LIMIT, work, wire, null);
        }
        void spend(long credits) {
            if (credits < 0 || credits > limits.work() - work)
                throw new LinkageError("Invalid native context work accounting");
            work += credits;
        }
        NativeContext.Limits remaining() { return remaining(limits.inputBytes()); }
        NativeContext.Limits remaining(long inputBytes) {
            return new NativeContext.Limits(limits.maximumChoices(), limits.maximumDurations(),
                                            limits.maximumVariants(), limits.maximumBytes(),
                                            inputBytes, limits.work() - work, controls.peerBytes(),
                                            copiedInputsOnly);
        }
        NativeGroundMesh ground(NavigationSourceComposition.GroundGeometry input) {
            if (input instanceof GroundResource resource) {
                if (!(resource.mesh() instanceof BoundGroundMesh bound))
                    throw new IllegalArgumentException("JNI Ground owner required");
                return bound.nativeValue();
            }
            var setup = (GroundBuild)input;
            var caps = setup.limits();
            var built = BoundGroundMesh.build(
                setup.revision(), setup.mesh(),
                new GroundMesh.Limits(limits.work() - work, limits.inputBytes(),
                                      caps.temporaryBytes(), caps.retainedBytes(), caps.cells(),
                                      limits.maximumWireBytes()));
            temporaryGround = built.mesh().orElse(null);
            var facts = built.report();
            spend(facts.work());
            input(facts.wireBytes());
            if (temporaryGround == null)
                throw failure(facts.status(), work, wire, null);
            geometryBytes = Math.addExact(geometryBytes, facts.statistics().retainedBytes());
            geometryControls = Math.addExact(geometryControls, facts.statistics().controlBytes());
            return ((BoundGroundMesh)temporaryGround).nativeValue();
        }
        NativeVolume volume(NavigationSourceComposition.VolumeGeometryInput input) {
            if (input instanceof VolumeResource resource) {
                if (!(resource.volume() instanceof BoundVolume bound))
                    throw new IllegalArgumentException("JNI Volume owner required");
                return bound.nativeValue();
            }
            var setup = (VolumeBuild)input;
            var caps = setup.limits();
            var built = BoundVolume.build(
                setup.revision(), setup.domain(), setup.classifier(),
                new VolumeGeometry.Limits(limits.work() - work, caps.temporaryBytes(),
                                          caps.retainedBytes(), caps.cells(),
                                          limits.maximumWireBytes()));
            temporaryVolume = built.volume().orElse(null);
            var facts = built.report();
            spend(facts.work());
            input(facts.wireBytes());
            if (temporaryVolume == null)
                throw failure(facts.status(), work, wire, facts.failure().orElse(null));
            geometryBytes = Math.addExact(geometryBytes, facts.statistics().retainedBytes());
            geometryControls = Math.addExact(geometryControls, facts.statistics().controlBytes());
            return ((BoundVolume)temporaryVolume).nativeValue();
        }
        long variants(List<Variant> variants) {
            if (variants.size() > limits.maximumVariants())
                throw failure(Status.MEMORY_LIMIT, work, wire, null);
            return Math.multiplyExact(variants.size(), controls.variantBytes());
        }
        BoundContext publish(NativeContext.Build built) {
            var owner = built.context();
            boolean published = false;
            try {
                var facts = built.report();
                if ((facts.status() == Status.READY) != owner.isPresent())
                    throw new LinkageError("Native context status/owner mismatch");
                spend(facts.work());
                var stats = facts.statistics();
                long control = facts.handleBytes();
                if (owner.isPresent()) {
                    control = Math.addExact(control, owner.orElseThrow().callbackControlBytes());
                    control = Math.addExact(control, owner.orElseThrow().registryControlBytes());
                }
                var report =
                    new Report(facts.status(), work, stats.work(), wire, stats.residentBytes(),
                               stats.peakBytes(), stats.quotaControlBytes(), geometryBytes,
                               geometryControls, control);
                if (owner.isEmpty())
                    throw new CreationException(report, null);
                var result = new BoundContext(owner.orElseThrow(), report);
                published = true;
                return result;
            } finally {
                if (!published)
                    owner.ifPresent(NativeContext::close);
            }
        }
        @Override
        public void close() {
            try {
                if (temporaryVolume != null)
                    temporaryVolume.close();
            } finally {
                if (temporaryGround != null)
                    temporaryGround.close();
            }
        }
    }
    public static BoundContext ground(Ground setup, Sampler sampler, Limits limits,
                                      SearchRegistry search, IncrementalRegistry repair) {
        return ground(setup, sampler, limits, search, repair, false, null, limits.inputBytes());
    }
    public static BoundContext groundForOpening(Ground setup, Sampler sampler, Limits limits) {
        return ground(setup, sampler, limits, null, null, true, null, limits.inputBytes());
    }
    public static BoundContext groundForOpening(Ground setup, Sampler sampler, Limits limits,
                                                NativeContext.Standalone standalone,
                                                long conversionBytes) {
        return ground(setup, sampler, limits, null, null, true, standalone, conversionBytes);
    }
    private static BoundContext ground(Ground setup, Sampler sampler, Limits limits,
                                       SearchRegistry search, IncrementalRegistry repair,
                                       boolean copiedInputsOnly, NativeContext.Standalone input,
                                       long conversionBytes) {
        Objects.requireNonNull(setup);
        Objects.requireNonNull(sampler);
        return create(limits, copiedInputsOnly, capture -> {
            var selected = registries(search, repair);
            var mesh =
                capture.ground(new GroundBuild(setup.revision(), setup.mesh(), setup.limits()));
            capture.input(capture.controls.groundBytes());
            var sampling = BoundSampling.single(setup.revision(), sampler);
            var source = new NativeContext.GroundSetup(setup.source(),
                                                       NativeComposition.controls().samplerBytes());
            return input == null ? NativeContext.ground(mesh, sampling, source, selected,
                                                        capture.remaining(conversionBytes))
                                 : NativeContext.ground(mesh, sampling, source, selected,
                                                        capture.remaining(conversionBytes), input);
        });
    }
    public static BoundContext ground(GroundMesh mesh, GroundSource source, Sampler sampler,
                                      Limits limits, SearchRegistry search,
                                      IncrementalRegistry repair) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(sampler);
        return create(limits, capture -> {
            var selected = registries(search, repair);
            var geometry = capture.ground(new GroundResource(mesh));
            capture.input(capture.controls.groundBytes());
            return NativeContext.ground(
                geometry, BoundSampling.single(geometry.inspect().geometry().revision(), sampler),
                new NativeContext.GroundSetup(source, NativeComposition.controls().samplerBytes()),
                selected, capture.remaining());
        });
    }
    public static BoundContext volume(Volume setup, Classifier classifier, Limits limits,
                                      SearchRegistry search, IncrementalRegistry repair) {
        return volume(setup, classifier, limits, search, repair, false, null, limits.inputBytes());
    }
    public static BoundContext volumeForOpening(Volume setup, Classifier classifier,
                                                Limits limits) {
        return volume(setup, classifier, limits, null, null, true, null, limits.inputBytes());
    }
    public static BoundContext volumeForOpening(Volume setup, Classifier classifier, Limits limits,
                                                NativeContext.Standalone standalone,
                                                long conversionBytes) {
        return volume(setup, classifier, limits, null, null, true, standalone, conversionBytes);
    }
    private static BoundContext volume(Volume setup, Classifier classifier, Limits limits,
                                       SearchRegistry search, IncrementalRegistry repair,
                                       boolean copiedInputsOnly, NativeContext.Standalone input,
                                       long conversionBytes) {
        Objects.requireNonNull(setup);
        Objects.requireNonNull(classifier);
        return create(limits, copiedInputsOnly, capture -> {
            var selected = registries(search, repair);
            long variantBytes = capture.variants(setup.variants());
            capture.input(Math.addExact(capture.controls.volumeBytes(), variantBytes));
            // The native adapter must reserve the contiguous variant table before
            // capture. Reject an impossible quota before invoking the classifier.
            // Exact lower bound in O(1) time/space, excluding the list's size().
            if (variantBytes > conversionBytes || variantBytes > limits.maximumBytes() ||
                (!copiedInputsOnly && limits.maximumBytes() == 0))
                throw failure(Status.MEMORY_LIMIT, capture.work, capture.wire, null);
            var geometry = capture.volume(
                new VolumeBuild(setup.revision(), setup.domain(), setup.limits(), classifier));
            // The classifier can change the caller's borrowed list during the build.
            capture.input(
                Math.addExact(capture.controls.volumeBytes(), capture.variants(setup.variants())));
            return input == null
                ? NativeContext.volume(geometry, setup.variants(), setup.source(), selected,
                                       capture.remaining(conversionBytes))
                : NativeContext.volume(geometry, setup.variants(), setup.source(), selected,
                                       capture.remaining(conversionBytes), input);
        });
    }
    public static BoundContext volume(VolumeGeometry geometry, List<Variant> variants,
                                      VolumeSource source, Limits limits, SearchRegistry search,
                                      IncrementalRegistry repair) {
        Objects.requireNonNull(variants);
        Objects.requireNonNull(source);
        return create(limits, capture -> {
            var selected = registries(search, repair);
            capture.input(
                Math.addExact(capture.controls.volumeBytes(), capture.variants(variants)));
            return NativeContext.volume(capture.volume(new VolumeResource(geometry)), variants,
                                        source, selected, capture.remaining());
        });
    }
    public static BoundContext source(Source setup, Limits limits, SearchRegistry search,
                                      IncrementalRegistry repair) {
        Objects.requireNonNull(setup);
        return create(limits, capture -> {
            var selected = registries(search, repair);
            capture.input(capture.controls.sourceBytes());
            if (!(setup.models() instanceof BoundCatalogue models))
                throw new IllegalArgumentException("JNI catalogue owner required");
            // No separate source scratch cap in this public contract. Each callback still
            // allocates under the actual plan/session scratch resource and cumulative grant.
            var source = new NativeContext.SourceSetup(
                setup.topology(), models.nativeValue(), setup.initial(), setup.terminal(),
                new NativeContext.SourceLimits(NativeContext.sourceControls().controlBytes(),
                                               Long.MAX_VALUE,
                                               setup.callbacks().maximumCallbackBytes()));
            return NativeContext.source(source, selected, capture.remaining());
        });
    }
    public static BoundContext composition(NavigationSourceComposition setup, Limits limits,
                                           SearchRegistry search, IncrementalRegistry repair) {
        return composition(setup, limits, search, repair, false);
    }
    public static BoundContext compositionForOpening(NavigationSourceComposition setup,
                                                     Limits limits) {
        return composition(setup, limits, null, null, true);
    }
    private static BoundContext composition(NavigationSourceComposition setup, Limits limits,
                                            SearchRegistry search, IncrementalRegistry repair,
                                            boolean copiedInputsOnly) {
        Objects.requireNonNull(setup);
        return create(limits, copiedInputsOnly, capture -> {
            var selected = registries(search, repair);
            capture.input(compositionBytes(setup, capture));
            var controls = NativeComposition.controls();
            var ground = setup.ground().map(
                domain
                -> new NativeComposition.Ground(
                    capture.ground(domain.geometry()), domain.source(),
                    BoundSampling.provider(domain.sampling(), domain.samplingLimits(),
                                           capture.controls.stateBytes()),
                    new NativeComposition.ProviderLimits(controls.providerBytes(),
                                                         controls.samplerBytes()),
                    domain.movements()));
            var volume = setup.volume().map(
                domain
                -> new NativeComposition.Volume(
                    capture.volume(domain.geometry()), domain.variants(), domain.source(),
                    domain.translation(), domain.frame(), domain.movements()));
            var input = new NativeComposition.Input(ground, volume, setup.ports(),
                                                    setup.transfers(), setup.initialDomain(),
                                                    setup.terminalDomain(), setup.limits());
            // Classifiers can mutate borrowed source lists synchronously. Recheck after
            // geometry callbacks, before native conversion: O(K+U) visited metadata,
            // O(1) temporary state, charged to the same grant; no retained table copy.
            if (capture.temporaryGround != null || capture.temporaryVolume != null)
                capture.input(compositionBytes(setup, capture));
            return NativeContext.composition(input, selected, capture.remaining());
        });
    }
    private static long compositionBytes(NavigationSourceComposition setup, Capture capture) {
        var controls = capture.controls;
        long bytes = controls.compositionBytes();
        if (setup.ports().size() > setup.limits().maximumPorts() ||
            setup.transfers().size() > setup.limits().maximumTransfers())
            throw failure(Status.MEMORY_LIMIT, capture.work, capture.wire, null);
        long keys = setup.transfers().size();
        if (setup.ground().isPresent())
            keys += setup.ground().orElseThrow().movements().size();
        if (setup.volume().isPresent())
            keys += setup.volume().orElseThrow().movements().size();
        if (keys > setup.limits().maximumMovementKeys())
            throw failure(Status.MEMORY_LIMIT, capture.work, capture.wire, null);
        bytes =
            Math.addExact(bytes, Math.multiplyExact(setup.ports().size(), controls.portBytes()));
        bytes = Math.addExact(
            bytes, Math.multiplyExact(setup.transfers().size(), controls.transferBytes()));
        capture.input(bytes);
        if (setup.ground().isPresent())
            bytes = keys(bytes, setup.ground().orElseThrow().movements(), capture);
        if (setup.volume().isPresent()) {
            var volume = setup.volume().orElseThrow();
            bytes = Math.addExact(bytes, capture.variants(volume.variants()));
            bytes = keys(bytes, volume.movements(), capture);
        }
        for (var transfer : setup.transfers())
            bytes = key(bytes, transfer.movement(), capture);
        return bytes;
    }
    private static long keys(long bytes, List<String> keys, Capture capture) {
        for (String key : keys)
            bytes = key(Math.addExact(bytes, capture.controls.keyBytes()), key, capture);
        return bytes;
    }
    private static long key(long bytes, String key, Capture capture) {
        Objects.requireNonNull(key);
        // U UTF-16 units: bound traversal before the O(U), O(1)-space UTF-8 length
        // calculation; no encoded copy. This is an additional visited conversion pass,
        // charged cumulatively; native decoding/capture also debits its own work.
        long visited = Math.addExact(1L, key.length());
        if (visited > capture.limits.work() - capture.work)
            throw failure(Status.WORK_LIMIT, capture.work, capture.wire, null);
        capture.spend(visited);
        long length = Utf8.length(key);
        if (length < 0)
            throw failure(Status.INVALID, capture.work, capture.wire, null);
        long total = Math.addExact(bytes, length);
        capture.input(total);
        return total;
    }
    @Override
    public Report report() {
        nativeValue();
        return report;
    }
    @Override
    public BoundAgentRequest agent(long body, AgentPlanRequest.Limits limits) {
        return BoundAgentRequest.create(nativeValue(), body, limits);
    }
    @Override
    public void close() {
        if (NativeRawQuery.ownerCallActive())
            throw new PlanningException(new NavigationPlan.Report(Status.REENTRANT, 0, 0, 0, 0),
                                        null);
        peer.close();
    }
}

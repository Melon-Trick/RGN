package fr.vriege.beyondthestar.internal.query.provider;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.inspection.NativeInspection;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.internal.query.path.NativePathCallback;
import fr.vriege.beyondthestar.internal.query.path.NativePathData;
import fr.vriege.beyondthestar.internal.query.services.NativeQueryCapabilities;
import fr.vriege.beyondthestar.internal.query.services.NativeQueryServices;
import fr.vriege.beyondthestar.navigation.providers.ProviderConstraint;
import fr.vriege.beyondthestar.navigation.providers.ProviderInspection;
import fr.vriege.beyondthestar.navigation.providers.ProviderSetup;
import fr.vriege.beyondthestar.navigation.providers.ProviderStrategy;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.nio.charset.StandardCharsets;
import java.util.Objects;
import java.util.function.LongSupplier;

/** Host provider bridge sharing descriptor validation and the retained callback protocol. */
public final class NativeProvider {
    private record Callbacks(
            ProviderStrategy strategy,
            LongSupplier revision,
            NativeFunctions functions,
            ProviderInspection inspection,
            ProviderConstraint constraint)
            implements NativePathCallback.Callbacks {}

    private static final MemorySegment REVISION = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "revision",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);

    private static final MemorySegment INSPECT = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "inspect",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class);
    private static final MemorySegment CONSTRAINT = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "constraint",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class);

    private NativeProvider() {}

    @SuppressWarnings("restricted")
    private static int inspect(MemorySegment token, MemorySegment request, MemorySegment output) {
        try (var arena = Arena.ofConfined()) {
            var host = NativeCallbackOwner.callback(token, Callbacks.class);
            var config = NativeInspection.request(request.reinterpret(NativeAbi.InspectionSettings.SIZE));
            var value = Objects.requireNonNull(host.inspection().inspect(config));
            // Reject before marshalling so a malformed host result cannot allocate an oversized native copy.
            if (value.primitives().size() > config.maximumPrimitives() || value.workItems() > config.maximumWorkItems())
                throw new IllegalArgumentException("host inspection exceeds requested budgets");
            var result = NativeInspection.create(host.functions(), value, arena);
            output.reinterpret(ADDRESS.byteSize()).set(ADDRESS, 0, result);
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }

    @SuppressWarnings("restricted")
    private static int constraint(MemorySegment token, MemorySegment path, MemorySegment output) {
        try (var arena = Arena.ofConfined()) {
            var host = NativeCallbackOwner.callback(token, Callbacks.class);
            var value = host.constraint().capture(NativePathData.capture(host.functions(), path));
            if (value == null) return NativeStatus.NOT_SUPPORTED.nativeValue();
            var result = NativeTrajectoryConstraint.retain(host.functions(), value, arena);
            output.reinterpret(ADDRESS.byteSize()).set(ADDRESS, 0, result);
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }

    public static MemorySegment create(NativeFunctions functions, ProviderSetup setup) {
        var callbacks =
                new Callbacks(setup.strategy(), setup.revision(), functions, setup.inspection(), setup.constraint());
        byte[] name = setup.name().getBytes(StandardCharsets.UTF_8);
        if (name.length == 0 || name.length > 1024 || setup.domain() == 0)
            throw new IllegalArgumentException("provider requires a name and nonzero domain");
        try (var owner = new NativeCallbackOwner(callbacks);
                Arena arena = Arena.ofConfined()) {
            var descriptor = NativeStructures.structure(arena, NativeAbi.PluginProviderDescriptor.SIZE);
            var text = arena.allocate(name.length);
            text.copyFrom(MemorySegment.ofArray(name));
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.NAME, text);
            descriptor.set(JAVA_LONG, NativeAbi.PluginProviderDescriptor.NAME + Long.BYTES, name.length);
            descriptor.set(JAVA_LONG, NativeAbi.PluginProviderDescriptor.DOMAIN, setup.domain());
            NativeGeometry.writeBounds(descriptor, NativeAbi.PluginProviderDescriptor.BOUNDS, setup.bounds());
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.USER_DATA, owner.token());
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.PLAN, NativePathCallback.PLAN);
            descriptor.set(
                    JAVA_LONG,
                    NativeAbi.PluginProviderDescriptor.QUERY_SERVICES,
                    NativeQueryServices.mask(setup.services()));
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.CHECKED_REVISION, REVISION);
            NativeQueryCapabilities.write(
                    descriptor.asSlice(
                            NativeAbi.PluginProviderDescriptor.QUERY_CAPABILITIES, NativeAbi.QueryCapabilities.SIZE),
                    setup.capabilities());
            var settings = NativeStructures.structure(arena, NativeAbi.ProviderSettings.SIZE);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.DESCRIPTOR, descriptor);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.ProviderSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.RELEASE, NativeCallbackOwner.RELEASE);
            if (setup.inspection() != null) settings.set(ADDRESS, NativeAbi.ProviderSettings.INSPECT, INSPECT);
            if (setup.constraint() != null)
                settings.set(ADDRESS, NativeAbi.ProviderSettings.CAPTURE_CONSTRAINT, CONSTRAINT);
            return functions.provider().providerCreate(settings, arena);
        }
    }

    @SuppressWarnings("restricted")
    private static int revision(MemorySegment token, MemorySegment output) {
        try {
            output.reinterpret(Long.BYTES)
                    .set(
                            JAVA_LONG,
                            0,
                            NativeCallbackOwner.callback(token, Callbacks.class)
                                    .revision()
                                    .getAsLong());
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}

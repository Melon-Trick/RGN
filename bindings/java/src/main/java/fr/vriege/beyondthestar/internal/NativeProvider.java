package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.providers.ProviderSetup;
import fr.vriege.beyondthestar.navigation.providers.ProviderStrategy;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.nio.charset.StandardCharsets;
import java.util.function.LongSupplier;

/** Host provider bridge sharing descriptor validation and the retained callback protocol. */
public final class NativeProvider {
    private record Callbacks(ProviderStrategy strategy, LongSupplier revision, NativeFunctions functions)
            implements NativePathCallback.Callbacks {}

    private static final MemorySegment REVISION = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "revision",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class);

    private NativeProvider() {}

    public static MemorySegment create(NativeFunctions functions, ProviderSetup setup) {
        var callbacks = new Callbacks(setup.strategy(), setup.revision(), functions);
        byte[] name = setup.name().getBytes(StandardCharsets.UTF_8);
        if (name.length == 0 || name.length > 1024 || setup.domain() == 0)
            throw new IllegalArgumentException("provider requires a name and nonzero domain");
        try (var owner = new NativeCallbackOwner(callbacks);
                Arena arena = Arena.ofConfined()) {
            var descriptor = NativeMemory.structure(arena, NativeAbi.PluginProviderDescriptor.SIZE);
            var text = arena.allocate(name.length);
            text.copyFrom(MemorySegment.ofArray(name));
            descriptor.set(ADDRESS, NativeAbi.PluginProviderDescriptor.NAME, text);
            descriptor.set(JAVA_LONG, NativeAbi.PluginProviderDescriptor.NAME + Long.BYTES, name.length);
            descriptor.set(JAVA_LONG, NativeAbi.PluginProviderDescriptor.DOMAIN, setup.domain());
            NativeMemory.writeBounds(descriptor, NativeAbi.PluginProviderDescriptor.BOUNDS, setup.bounds());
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
            var settings = NativeMemory.structure(arena, NativeAbi.ProviderSettings.SIZE);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.DESCRIPTOR, descriptor);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.ProviderSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.ProviderSettings.RELEASE, NativeCallbackOwner.RELEASE);
            return functions.providerCreate(settings, arena);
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

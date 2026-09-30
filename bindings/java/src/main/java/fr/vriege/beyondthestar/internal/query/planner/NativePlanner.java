package fr.vriege.beyondthestar.internal.query.planner;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.query.path.NativePathCallback;
import fr.vriege.beyondthestar.internal.query.services.NativeQueryServices;
import fr.vriege.beyondthestar.navigation.planners.PlannerSetup;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.charset.StandardCharsets;

/** Retained host planner using the shared plugin query bridge. */
public final class NativePlanner {
    private NativePlanner() {}

    public static MemorySegment create(NativeFunctions functions, PlannerSetup setup) {
        byte[] name = setup.name().getBytes(StandardCharsets.UTF_8);
        if (name.length == 0 || name.length > 1024) throw new IllegalArgumentException("invalid planner name");
        try (var owner = new NativeCallbackOwner(new NativePathCallback.PlannerCallbacks(setup.strategy(), functions));
                Arena arena = Arena.ofConfined()) {
            var descriptor = NativeStructures.structure(arena, NativeAbi.PluginPlannerDescriptor.SIZE);
            var text = arena.allocate(name.length);
            text.copyFrom(MemorySegment.ofArray(name));
            descriptor.set(ADDRESS, NativeAbi.PluginPlannerDescriptor.NAME, text);
            descriptor.set(JAVA_LONG, NativeAbi.PluginPlannerDescriptor.NAME + 8, name.length);
            descriptor.set(ADDRESS, NativeAbi.PluginPlannerDescriptor.USER_DATA, owner.token());
            descriptor.set(ADDRESS, NativeAbi.PluginPlannerDescriptor.PLAN, NativePathCallback.PLAN);
            descriptor.set(
                    JAVA_LONG,
                    NativeAbi.PluginPlannerDescriptor.QUERY_SERVICES,
                    NativeQueryServices.mask(setup.services()));
            var settings = NativeStructures.structure(arena, NativeAbi.PlannerSettings.SIZE);
            settings.set(ADDRESS, NativeAbi.PlannerSettings.DESCRIPTOR, descriptor);
            settings.set(ADDRESS, NativeAbi.PlannerSettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.PlannerSettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.PlannerSettings.RELEASE, NativeCallbackOwner.RELEASE);
            return functions.planner().plannerCreate(settings, arena);
        }
    }
}

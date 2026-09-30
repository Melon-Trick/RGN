package fr.vriege.beyondthestar.internal.query.policy;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import java.lang.foreign.MemorySegment;

/** Shared spatial-policy context marshalling. */
public final class NativeQueryPolicyMemory {
    private static final QueryPolicyOperation[] OPERATIONS = QueryPolicyOperation.values();

    private NativeQueryPolicyMemory() {}

    public static QueryPolicyContext read(MemorySegment c) {
        return new QueryPolicyContext(
                c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.DOMAIN),
                c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.SOURCE),
                c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.REVISION),
                c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.REFERENCE_FRAME),
                c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.FRAME_REVISION),
                NativeGeometry.readVec3(c, NativeAbi.QueryPolicyContext.FROM),
                NativeGeometry.readVec3(c, NativeAbi.QueryPolicyContext.TO),
                c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.FROM_REFERENCE),
                c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.TO_REFERENCE),
                OPERATIONS[c.get(JAVA_INT, NativeAbi.QueryPolicyContext.OPERATION)],
                c.get(JAVA_FLOAT, NativeAbi.QueryPolicyContext.DEFAULT_VALUE));
    }

    public static void write(MemorySegment c, QueryPolicyContext value) {
        c.set(JAVA_LONG, NativeAbi.QueryPolicyContext.DOMAIN, value.domain());
        c.set(JAVA_LONG, NativeAbi.QueryPolicyContext.SOURCE, value.source());
        c.set(JAVA_LONG, NativeAbi.QueryPolicyContext.REVISION, value.revision());
        c.set(JAVA_LONG, NativeAbi.QueryPolicyContext.REFERENCE_FRAME, value.referenceFrame());
        c.set(JAVA_LONG, NativeAbi.QueryPolicyContext.FRAME_REVISION, value.frameRevision());
        NativeGeometry.writeVec3(c, NativeAbi.QueryPolicyContext.FROM, value.from());
        NativeGeometry.writeVec3(c, NativeAbi.QueryPolicyContext.TO, value.to());
        c.set(JAVA_LONG, NativeAbi.QueryPolicyContext.FROM_REFERENCE, value.fromReference());
        c.set(JAVA_LONG, NativeAbi.QueryPolicyContext.TO_REFERENCE, value.toReference());
        c.set(
                JAVA_INT,
                NativeAbi.QueryPolicyContext.OPERATION,
                value.operation().ordinal());
        c.set(JAVA_FLOAT, NativeAbi.QueryPolicyContext.DEFAULT_VALUE, value.defaultValue());
    }
}

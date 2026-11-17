// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.CellRef;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeProvider;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** Irregular three-cell host geometry shared by the Volume contracts. */
final class ExternalVolumeFixture implements VolumeProvider {
    final Revision original;
    Revision current;
    final Domain domain;
    final List<Cell> cells;
    final boolean known;
    long calls, visits;
    QueryContext expired;
    MemorySegment scratch;
    long scratchBytes;
    boolean overdraw, absent, ignoreStop, invalidCell, wrongRegionBranch, nullResult;
    RuntimeException error, metadataError;
    Runnable duringQuery, duringMetadata;
    ExternalVolumeFixture(Revision revision, Domain domain, boolean known) {
        original = revision;
        current = revision;
        this.domain = domain;
        this.known = known;
        double low = domain.localBounds().minimum().x(),
               size = domain.localBounds().maximum().x() - low;
        double[] cuts = {low, low + size / 4, low + size * 5 / 8, low + size};
        long[] ids = {17, 203, 4097};
        var result = new ArrayList<Cell>();
        for (int i = 0; i < 3; ++i)
            result.add(
                new Cell(new CellRef(revision, ids[i]),
                         new Bounds(new Vec3(cuts[i], domain.localBounds().minimum().y(),
                                             domain.localBounds().minimum().z()),
                                    new Vec3(cuts[i + 1], domain.localBounds().maximum().y(),
                                             domain.localBounds().maximum().z())),
                         known ? Region.FREE : Region.UNKNOWN, 1, true));
        cells = List.copyOf(result);
    }
    VolumeGeometry.Info metadata() {
        return new VolumeGeometry.Info(
            original, domain.origin(), domain.localBounds(), domain.maximumDepth(), known,
            new VolumeGeometry.Statistics(0, 0, 3, 0, 3, known ? 3 : 0, 0, 0, known ? 0 : 3, 0,
                                          0, 0, 0, 0, 1),
            VolumeGeometry.StorageKind.EXTERNAL, 12345);
    }
    @Override
    public Revision revision() {
        if (duringMetadata != null)
            duringMetadata.run();
        if (metadataError != null)
            throw metadataError;
        return current;
    }
    void begin(QueryContext context) {
        ++calls;
        expired = context;
        context.consume(1);
        if (overdraw)
            context.consume(Long.MAX_VALUE);
        if (scratchBytes > 0) {
            try {
                scratch = context.allocate(scratchBytes, 8);
            } catch (RuntimeException ignored) {
            }
        }
        if (error != null)
            throw error;
        if (duringQuery != null)
            duringQuery.run();
    }
    CellResult answer(Cell value, long visited) {
        if (nullResult)
            return null;
        if (absent)
            return new CellResult(Detail.READY, Optional.empty(), visited);
        if (invalidCell)
            value = new Cell(
                new CellRef(new Revision(original.identity(), 99), value.reference().value()),
                value.bounds(), value.region(), value.depth(), value.leaf());
        return new CellResult(Detail.READY, Optional.of(value), visited);
    }
    @Override
    public CellResult locate(Vec3 local, QueryContext context) {
        begin(context);
        for (int i = 0; i < cells.size(); ++i) {
            var cell = cells.get(i);
            if (local.x() >= cell.bounds().minimum().x() &&
                local.x() <= cell.bounds().maximum().x())
                return answer(cell, i + 1);
        }
        return new CellResult(Detail.OUTSIDE, Optional.empty(), 3);
    }
    @Override
    public CellResult cell(long id, QueryContext context) {
        begin(context);
        for (var cell : cells)
            if (cell.reference().value() == id)
                return answer(cell, 1);
        return new CellResult(Detail.INVALID_INPUT, Optional.empty(), 3);
    }
    @Override
    public RegionResult classify(Bounds bounds, QueryContext context) {
        begin(context);
        if (nullResult)
            return null;
        if (wrongRegionBranch)
            return new RegionResult(Detail.MISSING_DATA, Optional.of(Region.FREE), 3);
        return new RegionResult(
            Detail.READY,
            absent ? Optional.empty() : Optional.of(known ? Region.FREE : Region.UNKNOWN), 3);
    }
    @Override
    public VisitResult visit(Bounds bounds, Sink sink, QueryContext context) {
        begin(context);
        ++visits;
        long checked = 0;
        for (var cell : cells) {
            if (cell.bounds().minimum().x() > bounds.maximum().x() ||
                cell.bounds().maximum().x() < bounds.minimum().x())
                continue;
            ++checked;
            try {
                if (!sink.offer(cell) && !ignoreStop)
                    return new VisitResult(Detail.STOPPED, checked);
            } catch (RuntimeException failed) {
                if (!ignoreStop)
                    throw failed;
            }
        }
        return new VisitResult(Detail.READY, checked);
    }
}

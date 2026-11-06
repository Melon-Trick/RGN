// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

/** Identifies the face-connected exposed top surfaces at each captured height. */
final class FloorSupports {
    private final int[] labels;

    FloorSupports(int width, int depth, boolean[] cells) {
        int area = width * depth;
        labels = new int[cells.length];
        int[] queue = new int[area];
        // Each of C captured cells is considered once and enqueued at most
        // once. O(C) work and retained labels, with O(A) scratch for a layer
        // of A cells since a component never crosses heights.
        for (int seed = 0; seed < labels.length; ++seed) {
            if (!exposed(cells, seed, area) || labels[seed] != 0) {
                continue;
            }
            int label = seed + 1;
            labels[seed] = label;
            queue[0] = seed;
            int end = 1;
            for (int next = 0; next < end; ++next) {
                int cell = queue[next];
                int x = (cell % area) / depth;
                int z = cell % depth;
                if (x > 0) {
                    end = enqueue(cells, queue, end, cell - depth, label, area);
                }
                if (x + 1 < width) {
                    end = enqueue(cells, queue, end, cell + depth, label, area);
                }
                if (z > 0) {
                    end = enqueue(cells, queue, end, cell - 1, label, area);
                }
                if (z + 1 < depth) {
                    end = enqueue(cells, queue, end, cell + 1, label, area);
                }
            }
        }
    }

    int at(int index) {
        return labels[index];
    }

    private int enqueue(boolean[] cells, int[] queue, int end, int cell, int label, int area) {
        if (labels[cell] == 0 && exposed(cells, cell, area)) {
            labels[cell] = label;
            queue[end++] = cell;
        }
        return end;
    }

    private static boolean exposed(boolean[] cells, int cell, int area) {
        return cells[cell] && (cell >= cells.length - area || !cells[cell + area]);
    }
}

// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

/** Identifies face-connected supports in one captured layer of full blocks. */
final class FloorSupports {
    private final int[] labels;

    FloorSupports(int width, int depth, boolean[] cells) {
        labels = new int[width * depth];
        int[] queue = new int[labels.length];
        // Each floor cell is considered once as a seed and enqueued at most
        // once. O(A) work and storage for A floor cells, including O(A) scratch.
        // The first occupied cell in scan order names its component.
        for (int seed = 0; seed < labels.length; ++seed) {
            if (!cells[seed] || labels[seed] != 0) {
                continue;
            }
            int label = seed + 1;
            labels[seed] = label;
            queue[0] = seed;
            int end = 1;
            for (int next = 0; next < end; ++next) {
                int cell = queue[next];
                int x = cell / depth;
                int z = cell % depth;
                if (x > 0) {
                    end = enqueue(cells, queue, end, cell - depth, label);
                }
                if (x + 1 < width) {
                    end = enqueue(cells, queue, end, cell + depth, label);
                }
                if (z > 0) {
                    end = enqueue(cells, queue, end, cell - 1, label);
                }
                if (z + 1 < depth) {
                    end = enqueue(cells, queue, end, cell + 1, label);
                }
            }
        }
    }

    int at(int index) {
        return labels[index];
    }

    private int enqueue(boolean[] cells, int[] queue, int end, int cell, int label) {
        if (cells[cell] && labels[cell] == 0) {
            labels[cell] = label;
            queue[end++] = cell;
        }
        return end;
    }
}

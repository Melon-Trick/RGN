// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import rgn.navigation.mixed.MixedPlanner;

public final class MixedParityContract {
    private MixedParityContract() {}

    public static void main(String[] args) throws Exception {
        var planner = MixedPlanner.load(Path.of(args[0]));
        var corpus = Path.of(args[2]);
        var traces = new ArrayList<String>();
        for (var scenario : ParityTrace.scenarios(corpus)) {
            traces.add(MixedContract.parity(planner, scenario));
        }
        ParityTrace.compare(args[1], corpus, traces);
    }
}

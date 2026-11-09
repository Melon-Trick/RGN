// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import rgn.motion.steering.Steering;

/** Focused entry point for composition/codec changes, without following or group campaigns. */
public final class SteeringCompositionContract {
    private SteeringCompositionContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var steering = Steering.load(Path.of(args[0]));
        SteeringContract.runComposition(steering);
        SteeringTargetsContract.run(steering);
    }
}

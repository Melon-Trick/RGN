// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import rgn.motion.steering.Steering;

/** Direct mode/snapshot regressions without the following or Studio campaigns. */
public final class SteeringModesContract {
    private SteeringModesContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var steering = Steering.load(Path.of(args[0]));
        SteeringPhaseContract.run(steering);
        FlockBatchContract.run();
        System.out.println("PASS steering modes: values, physics, validity, ownership, resources");
    }
}

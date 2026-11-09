// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;

/** Direct consumers of the common plan/execution scope, without a steering/group campaign. */
public final class FollowingOwnersContract {
    private FollowingOwnersContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        FollowingContract.run(Path.of(args[0]));
        OrientedFollowingContract.run(Path.of(args[0]));
    }
}

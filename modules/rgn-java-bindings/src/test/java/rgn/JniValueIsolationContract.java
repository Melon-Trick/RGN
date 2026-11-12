// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.net.URL;
import java.net.URLClassLoader;
import java.nio.file.Path;
import java.lang.reflect.InvocationTargetException;
import rgn.geometry.Bounds;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundFrame;
import rgn.geometry.ground.GroundMesh;
import rgn.motion.controls.PlanarControls;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.support.Status;

/** Public values and library loading must work without any generated FFM class. */
public final class JniValueIsolationContract {
    private static void require(boolean value, String detail) {
        if (!value)
            throw new AssertionError(detail);
    }
    private static void child(Path library) throws Exception {
        Rotation.load(library);
        var vector = new Vec3(3, 4, 0);
        require(vector.length() == 5 && vector.unit().isPresent(), "Native vector");
        var box = Bounds.fromCorners(new Vec3(0, 0, 0), vector).orElseThrow();
        require(box.center().equals(new Vec3(1.5, 2, 0)), "Native bounds");
        require(new GroundFrame(new Vec3(1, 0, 0), Up.POSITIVE_Y)
                    .toWorld(vector)
                    .orElseThrow()
                    .equals(new Vec3(4, 4, 0)),
                "Native frame");
        require(new GroundMesh.Settings(.5, .25, 1, .2, .5, 1e-5, 45, 1.3F, 12, 0, 0, 6).valid(),
                "Native settings");
        var rotation = new Rotation.Quaternion(1, new Vec3(0, 0, 0));
        require(rotation.inspect().status() == Status.READY &&
                    rotation.rotate(vector).value().orElseThrow().equals(vector),
                "Native rotation");
        var controls = PlanarControls.load(library);
        var selected =
            controls.select(new Vec3(0, 0, 1), new Vec3(0, 0, 1),
                            new PlanarControls.Settings(new Vec3(0, 1, 0), .1, .01, true));
        require(selected.status() == Status.READY && selected.longitudinal() == 1,
                "Native controls");
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 2 && args[1].equals("child")) {
            child(Path.of(args[0]));
            return;
        }
        URL jar = Vec3.class.getProtectionDomain().getCodeSource().getLocation();
        URL contracts =
            JniValueIsolationContract.class.getProtectionDomain().getCodeSource().getLocation();
        int[] attempted = {0};
        try (var loader = new URLClassLoader(new URL[] {jar, contracts},
                                             ClassLoader.getPlatformClassLoader()) {
            @Override
            protected Class<?> loadClass(String name, boolean resolve)
                throws ClassNotFoundException {
                if (name.startsWith("rgn.internal.ffm.")) {
                    ++attempted[0];
                    throw new ClassNotFoundException(
                        "Generated FFM is forbidden in this qualification");
                }
                return super.loadClass(name, resolve);
            }
        }) {
            var entry = loader.loadClass(JniValueIsolationContract.class.getName())
                            .getMethod("main", String[].class);
            try {
                entry.invoke(null, (Object) new String[] {args[0], "child"});
            } catch (InvocationTargetException error) {
                throw new AssertionError("Public JNI isolation failed", error.getCause());
            }
        }
        require(attempted[0] == 0, "A public value attempted to load FFM");
        System.out.println(
            "PASS public geometry/rotation/controls and loader without generated FFM");
    }
}

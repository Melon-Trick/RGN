/**
 * Java SDK for the engine-independent BeyondTheStars navigation runtime.
 *
 * <h2>What this package provides</h2>
 *
 * <p>This module is a high-level, memory-safe facade over the stable BeyondTheStars C ABI. It
 * exposes volume construction, synchronous and asynchronous pathfinding, immutable world
 * snapshots, continuous trajectories and movement-command generation without exposing raw native
 * pointers. The implementation uses the standard Java Foreign Function and Memory API introduced
 * in Java 22; it does not require JNI, generated JNI headers or a Java-specific native shim.</p>
 *
 * <p>The public API deliberately models native ownership. Every object that owns a native handle
 * implements {@link java.lang.AutoCloseable}. Applications should therefore use
 * {@code try}-with-resources and should regard a closed object as permanently unusable. Calling
 * {@code close()} more than once is safe, but every other operation after close throws
 * {@link java.lang.IllegalStateException} before entering native code.</p>
 *
 * <h2>Runtime requirements and loading</h2>
 *
 * <ul>
 *   <li>JDK 22 or newer;</li>
 *   <li>a BeyondTheStars C API library implementing ABI 1.7 or newer within ABI major 1;</li>
 *   <li>native access enabled for this module, or for {@code ALL-UNNAMED} when using the classpath;
 *   </li>
 *   <li>the native library's platform runtime dependencies available to the operating-system
 *       loader.</li>
 * </ul>
 *
 * <p>For a named-module deployment, launch with
 * {@code --enable-native-access=fr.vriege.beyondthestar}. For a classpath deployment, use
 * {@code --enable-native-access=ALL-UNNAMED}. The binding never downloads a native binary and never
 * changes the process library path.</p>
 *
 * <p>{@link fr.vriege.beyondthestar.BeyondTheStars#load(java.nio.file.Path)} is recommended in
 * production because it makes the selected binary explicit. For tools and local development,
 * {@link fr.vriege.beyondthestar.BeyondTheStars#loadDefault()} searches, in order:</p>
 *
 * <ol>
 *   <li>the {@code beyondthestars.native.library} system property;</li>
 *   <li>the {@code BEYOND_THE_STARS_NATIVE_LIBRARY} environment variable;</li>
 *   <li>well-known native build directories below the current working directory.</li>
 * </ol>
 *
 * <p>The loader validates the ABI immediately. A library with a different ABI major, an ABI minor
 * older than 1.2, or missing required symbols is rejected during loading rather than failing during
 * a later gameplay request. {@link fr.vriege.beyondthestar.BeyondTheStars#version()} reports the
 * exact product version and optional capabilities of the selected binary.</p>
 *
 * <h2>Coordinates, units and identifiers</h2>
 *
 * <p>The SDK does not impose an engine coordinate convention. A host may use Y-up or Z-up as long
 * as every volume, query, movement state and obstacle uses the same convention. Coordinates,
 * distances, radii, heights, speeds and accelerations are expressed in host-defined world units.
 * Time values passed to {@link fr.vriege.beyondthestar.navigation.movement.MovementController#update(
 * fr.vriege.beyondthestar.navigation.movement.MovementState, float)} are seconds. Scheduler budgets and wait timeouts
 * use {@link java.time.Duration}. Angles are radians.</p>
 *
 * <p>Traversal domains and actions in {@link fr.vriege.beyondthestar.navigation.AgentProfile} are opaque
 * 64-bit identifiers owned by the application or an application plugin. The SDK does not reserve
 * values for walking, flying, swimming, teleportation or any other game-specific behavior. This
 * keeps the core generic: a project registers its own semantics and can represent custom movement
 * without changing the Java binding.</p>
 *
 * <h2>Typical synchronous query</h2>
 *
 * {@snippet lang="java" :
 * BeyondTheStars navigation = BeyondTheStars.load(nativeLibrary);
 * Bounds3 bounds = new Bounds3(Vec3.ZERO, new Vec3(64, 64, 16));
 *
 * try (NavigationVolume volume = navigation.createVolume(
 *          VolumeConfig.defaults(bounds, 0.5F))) {
 *     // Mark or clear cells after importing geometry.
 *     volume.setOccupied(12, 8, 2, true);
 *
 *     PathQuery request = PathQuery
 *         .between(new Vec3(1, 1, 1), new Vec3(60, 52, 4))
 *         .withClearance(0.75F, 2.0F)
 *         .withSmoothing(3);
 *
 *     try (NavigationPath path = volume.findPath(request)) {
 *         PathInfo diagnostics = path.info();
 *         for (PathPoint point : path.points()) {
 *             simulation.debugDraw(point.position(), point.clearance());
 *         }
 *     }
 * }
 * }
 *
 * <p>A {@link fr.vriege.beyondthestar.runtime.NativeException} means the native runtime rejected or failed
 * the operation. Inspect {@link fr.vriege.beyondthestar.runtime.NativeException#status()} to distinguish a
 * missing path from invalid input, an exhausted budget or an internal failure. Java-side contract
 * violations such as a negative radius, null argument, invalid bounds or use-after-close are
 * reported with standard Java exceptions before native code is called.</p>
 *
 * <h2>World snapshots and asynchronous queries</h2>
 *
 * <p>{@link fr.vriege.beyondthestar.navigation.world.NavigationWorld} is a mutable assembly surface. Add active
 * volumes, remove retired volumes, then capture a {@link fr.vriege.beyondthestar.navigation.world.NavigationSnapshot}
 * for query work. A snapshot is immutable: subsequent world edits do not alter requests already
 * using it. This gives a simulation tick, server job or AI batch a coherent navigation view while
 * streaming and reconstruction continue on the mutable side.</p>
 *
 * {@snippet lang="java" :
 * try (NavigationWorld world = navigation.createWorld();
 *      NavigationScheduler scheduler = navigation.createScheduler(
 *          new SchedulerConfig(4, 4096))) {
 *     world.addVolume(volume);
 *     try (NavigationSnapshot snapshot = world.captureSnapshot();
 *          NavigationQuery query = scheduler.submit(
 *              snapshot,
 *              new AsyncPathQuery(
 *                  request,
 *                  100,
 *                  Duration.ofMillis(20),
 *                  Duration.ofMillis(8)))) {
 *         if (!query.await(Duration.ofMillis(2))) {
 *             // The request is still running; poll on a later simulation update.
 *             return;
 *         }
 *         if (query.state() == QueryState.SUCCEEDED) {
 *             try (NavigationPath result = query.result()) {
 *                 consume(result);
 *             }
 *         }
 *     }
 * }
 * }
 *
 * <p>A zero queue or runtime budget means the native scheduler default/no-limit behavior defined by
 * ABI 1.2; it does not mean immediate cancellation. {@link fr.vriege.beyondthestar.navigation.query.NavigationQuery#await(
 * java.time.Duration)} returning {@code false} only means the supplied wait interval elapsed. It
 * does not cancel the query and is distinct from a query whose state is
 * {@link fr.vriege.beyondthestar.navigation.query.QueryState#TIMED_OUT}. Call
 * {@link fr.vriege.beyondthestar.navigation.query.NavigationQuery#cancel()} explicitly when the result is no longer
 * useful.</p>
 *
 * <h2>Trajectories and movement integration</h2>
 *
 * <p>A {@link fr.vriege.beyondthestar.navigation.query.NavigationPath} is a discrete spatial solution. A
 * {@link fr.vriege.beyondthestar.navigation.trajectory.NavigationTrajectory} adds continuous distance-based sampling,
 * tangents, facing and curvature suitable for locomotion. A
 * {@link fr.vriege.beyondthestar.navigation.movement.MovementController} goes one step further and converts a path or
 * trajectory plus the host's current physical state into desired velocity, acceleration, jerk,
 * orientation and target commands.</p>
 *
 * <p>The movement controller is intentionally not a physics engine. The host remains responsible
 * for collision response, traction, gravity, suspension, thrust, braking and final integration.
 * Feed the observed state back on the next update rather than assuming the requested command was
 * achieved. This supports characters, vehicles, aircraft and custom 6-DoF actors without baking a
 * monogame movement model into navigation.</p>
 *
 * {@snippet lang="java" :
 * try (MovementController controller = navigation.createMovementController(
 *          AgentProfile.defaults(), MovementControllerConfig.defaults())) {
 *     controller.setTrajectory(path, volume, TrajectoryConfig.defaults());
 *
 *     MovementState observed = MovementState.stationaryAt(spawnPosition);
 *     MovementCommand command = controller.update(observed, fixedDeltaSeconds);
 *     if (command.valid() && !command.reachedPathEnd()) {
 *         physics.requestVelocity(command.desiredVelocity());
 *         physics.requestAcceleration(command.desiredAcceleration());
 *     }
 * }
 * }
 *
 * <h2>Ownership and lifetime rules</h2>
 *
 * <table>
 *   <caption>Native-resource ownership</caption>
 *   <thead>
 *     <tr><th scope="col">Java type</th><th scope="col">Owns a handle</th><th scope="col">Retains</th></tr>
 *   </thead>
 *   <tbody>
 *     <tr><th scope="row">NavigationVolume</th><td>yes</td><td>nothing</td></tr>
 *     <tr><th scope="row">NavigationPath</th><td>yes</td><td>nothing</td></tr>
 *     <tr><th scope="row">NavigationWorld</th><td>yes</td><td>added Java volumes</td></tr>
 *     <tr><th scope="row">NavigationSnapshot</th><td>yes</td><td>source volumes</td></tr>
 *     <tr><th scope="row">NavigationScheduler</th><td>yes</td><td>native worker pool</td></tr>
 *     <tr><th scope="row">NavigationQuery</th><td>yes</td><td>source snapshot</td></tr>
 *     <tr><th scope="row">NavigationTrajectory</th><td>yes</td><td>source path and volume</td></tr>
 *     <tr><th scope="row">MovementController</th><td>yes</td><td>active path and volume</td></tr>
 *   </tbody>
 * </table>
 *
 * <p>The Java references listed above prevent accidental premature destruction. They do not make
 * it valid to close a retained object manually while another object is using it. Close resources
 * in reverse dependency order, which naturally follows from nested {@code try}-with-resources.
 * There is deliberately no finalizer and no promise of prompt garbage-collector cleanup: native
 * memory, scheduler threads and world data are deterministic resources.</p>
 *
 * <h2>Thread-safety</h2>
 *
 * <ul>
 *   <li>Immutable value records are thread-safe.</li>
 *   <li>Snapshots may be queried concurrently while they remain open.</li>
 *   <li>A scheduler is designed for concurrent submission and statistics reads.</li>
 *   <li>World mutation, volume mutation and movement-controller updates should be serialized by the
 *       application unless a stronger native guarantee is documented for a future ABI.</li>
 *   <li>Never race {@code close()} against another operation on the same object. Establish an
 *       application ownership boundary or wait for dependent jobs before closing.</li>
 * </ul>
 *
 * <h2>Performance guidance</h2>
 *
 * <p>FFM calls avoid JNI glue but still cross a language boundary. Prefer batch-oriented work:
 * capture one snapshot for a group of queries, reuse one scheduler, and read
 * {@link fr.vriege.beyondthestar.navigation.query.PathInfo} before materializing every point. The convenience method
 * {@link fr.vriege.beyondthestar.navigation.query.NavigationPath#points()} performs one native call per point and is
 * intended for consumption or debugging, not a per-frame hot loop over thousands of paths.</p>
 *
 * <p>Keep mutable geometry updates separate from read-heavy query phases. Use scheduler queue and
 * runtime budgets to bound latency, and inspect {@link fr.vriege.beyondthestar.navigation.scheduler.SchedulerStats} for
 * saturation. Do not create a scheduler per request: scheduler construction owns worker threads
 * and is intended to be application- or world-scoped.</p>
 *
 * <h2>Compatibility policy</h2>
 *
 * <p>This Java artifact targets native ABI major 1 and requires ABI minor 2. Additive native fields
 * and entry points may appear in newer ABI 1.x libraries; the binding initializes every extensible
 * structure with its ABI size and version so such libraries can preserve backward compatibility.
 * A future ABI major requires a deliberate Java binding update. Public Java source and binary
 * compatibility follows semantic versioning once the Java artifact reaches 1.0.</p>
 *
 * @see fr.vriege.beyondthestar.BeyondTheStars
 * @see fr.vriege.beyondthestar.navigation.world.NavigationVolume
 * @see fr.vriege.beyondthestar.navigation.world.NavigationSnapshot
 * @see fr.vriege.beyondthestar.navigation.scheduler.NavigationScheduler
 * @see fr.vriege.beyondthestar.navigation.movement.MovementController
 */
package fr.vriege.beyondthestar;

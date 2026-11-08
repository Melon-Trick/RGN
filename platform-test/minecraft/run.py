"""Run the isolated Paper Ground and Minecraft client input contracts."""
import argparse
from collections import deque
from contextlib import contextmanager
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
import threading
from zipfile import ZIP_DEFLATED, ZipFile


SOURCE = Path(__file__).resolve().parent
ROOT = SOURCE.parent.parent
BUILD = ROOT / "build/gradle/validation/minecraft-ground"
CLIENT_BUILD = ROOT / "build/gradle/validation/minecraft-player"
CLIENT_NAME = "minecraft-26.1.2-client.jar"
CLIENT_BYTES = 38113927
CLIENT_SHA256 = "b1b3158572666445eff01e82fad8c7de2e4953db6d354f311730d77a8359d0b0"
FABRIC_LOADER = ("fabric-loader-0.20.1.jar", 1988880,
                 "d0c5a082e07410aaff9de7ab196aa6b4236002870f9ba3ad5c1260fcce5110ad")
FABRIC_API = ("fabric-api-0.155.3+26.1.2.jar", 2521340,
              "7fe7bea3dbb7b2e9ff998ab583130cd62fab22ab8a5229656ff14b2e648c91dd")
FABRIC_COMPILE_MODULES = ("fabric-api-base-", "fabric-lifecycle-events-v1-",
                          "fabric-networking-api-v1-")
PAPER_NAME = "paper-26.1.2-74.jar"
PAPER_SHA256 = "1d70b1dab9cf4a6de615209a536f3a45a2186240253c428213ce2188ab95e5f7"
PAPER_BYTES = 52893229
MOJANG_BYTES = 60417480
RUNTIME_LIMIT = 256 * 1024 * 1024
COMPILE_ARTIFACTS = (
    "io.papermc.paper:paper-api:", "net.kyori:adventure-api:", "net.kyori:adventure-key:",
    "net.kyori:examination-api:", "net.kyori:examination-string:",
    "com.google.guava:guava:",
)
COMPILE_ANNOTATIONS = {
    "annotations-26.0.2.jar": "2037be378980d3ba9333e97955f3b2cde392aa124d04ca73ce2eee6657199297",
    "jspecify-1.0.0.jar": "1fad6e6be7557781e4d33729d49ae1cdc8fdda6fe477bb0cc68ce351eafdfbab",
}
PROPERTIES = (
    "server-ip=127.0.0.1\nserver-port=0\nlevel-type=minecraft:flat\n"
    "generate-structures=false\nview-distance=3\nsimulation-distance=3\n"
    "spawn-protection=0\npause-when-empty-seconds=-1\nenable-rcon=false\nenable-query=false\n"
)
SPIGOT_FIXTURE = "world-settings:\n  default:\n    entity-activation-range:\n      misc: 0\n"
SERVER_EVENTS = ("ARRIVAL", "BLOCKED", "STOP", "REPAIRED", "CLOSED_IN_MOTION", "RESUMED", "DONE")
GROUP_EVENTS = (
    "GROUP_ARRIVAL", "GROUP_CROSSING", "GROUP_NEIGHBOR", "GROUP_STALE", "GROUP_QUOTA",
    "GROUP_BRAKE", "GROUP_BRAKE_HOLD", "GROUP_BRAKE_REFUSALS", "GROUP_EXTERNAL_PASS",
    "GROUP_EXTERNAL_MOVING", "GROUP_EXTERNAL_CONFLICT", "GROUP_EXTERNAL_UNBOUNDED", "DONE",
)
PROBE_LOG = re.compile(r"\[\d{2}:\d{2}:\d{2} (INFO|WARN|ERROR)\]: \[RGNGroundProbe\] RGN_MINECRAFT_(.*)")
VOLUME_EVENTS = (
    "VOLUME_AXES", "VOLUME_CONTACT", "VOLUME_REST", "VOLUME_DETOUR", "VOLUME_BLOCKED",
    "VOLUME_UNKNOWN", "VOLUME_QUOTA", "VOLUME_STOP", "DONE",
)
MIXED_EVENTS = (
    "MIXED_APPROACH", "MIXED_CONTACT", "MIXED_SUPPORT", "MIXED_LIFT",
    "MIXED_GUIDE", "MIXED_OBSTRUCTED", "MIXED_NO_SUPPORT", "DONE",
)
MODE_EVENTS = {"ground": SERVER_EVENTS, "group": GROUP_EVENTS, "volume": VOLUME_EVENTS, "mixed": MIXED_EVENTS}
PASS_NAMES = "|".join(name for events in MODE_EVENTS.values() for name in events[:-1])
PASS_EVENT = re.compile(rf"PASS ({PASS_NAMES}) tick=[0-9]+(?:\.[0-9]+)? position=.+")


def digest(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def runtime_manifest(paper):
    runtime = BUILD / "runtime"
    if runtime.resolve() != runtime:
        raise RuntimeError("The Paperclip cache must remain in the fixture build")
    with ZipFile(paper) as bundle:
        expected, _, name = bundle.read("META-INF/download-context").decode().strip().split("\t")
        original = runtime / "cache" / name
        entries = {}
        for category in ("versions", "libraries"):
            for line in bundle.read(f"META-INF/{category}.list").decode().splitlines():
                checksum, _, name = line.split("\t")
                entries[runtime / category / name] = checksum
    for path in (original, *entries):
        if not path.is_relative_to(runtime) or path.resolve() != path:
            raise RuntimeError(f"Unexpected Paperclip path: {path}")
    if (not original.is_file() or original.stat().st_size != MOJANG_BYTES
            or digest(original) != expected):
        raise RuntimeError(f"Verified Mojang server JAR required: {original} ({expected})")
    return runtime, entries


def verify_runtime(entries):
    total = MOJANG_BYTES
    for path in entries:
        if not path.is_file():
            raise RuntimeError(f"Paperclip runtime entry missing: {path}")
        total += path.stat().st_size
    if total > RUNTIME_LIMIT:
        raise RuntimeError(f"Paperclip runtime exceeds {RUNTIME_LIMIT} bytes: {total}")
    # One linear scan of the verified distribution; hashing holds a fixed
    # buffer and does not copy the cache or materialize an SDK per launch.
    for path, expected in entries.items():
        if digest(path) != expected:
            raise RuntimeError(f"Paperclip runtime entry checksum mismatch: {path}")
    return total


def java_environment():
    # Prevent ambient JVM options from overriding the patch-only exit or
    # changing the isolated server's working configuration.
    omitted = {"JDK_JAVA_OPTIONS", "JAVA_TOOL_OPTIONS", "_JAVA_OPTIONS"}
    return {key: value for key, value in os.environ.items() if key.upper() not in omitted}


@contextmanager
def fixture_lock(lock):
    if lock.resolve() != lock:
        raise RuntimeError(f"Unexpected fixture lock path: {lock}")
    lock.open("x").close()
    try:
        yield
    finally:
        lock.unlink()


def prepare_runtime(java, paper):
    runtime, entries = runtime_manifest(paper)
    with fixture_lock(runtime / ".rgn-paperclip.lock"):
        if (any(not path.is_file() for path in entries)
                and shutil.disk_usage(runtime).free < RUNTIME_LIMIT - MOJANG_BYTES):
            raise RuntimeError("Insufficient free space for the Paperclip fixture cache")
        subprocess.run([java, "-Xmx512m", "-Dpaperclip.patchonly=true",
                        f"-DbundlerRepoDir={runtime}", "-jar", paper],
                       cwd=runtime, env=java_environment(), check=True, timeout=120,
                       creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
        total = verify_runtime(entries)
        print(f"Verified Paperclip cache: {len(entries)} runtime JARs, {total} bytes including Mojang",
              flush=True)


def artifact_paths():
    windows = os.name == "nt"
    product = ROOT / "build/gradle/products/rgn-java-bindings"
    jar = product / ("libs/rgn-java-bindings-windows-x64.jar" if windows else "libs/rgn-java-bindings-linux-x64.jar")
    native = product / ("native/Windows/rgn_java.dll" if windows else "native/Linux/librgn_java.so")
    return jar, native


def client_libraries(paper, rgn_jar):
    client = CLIENT_BUILD / CLIENT_NAME
    if (CLIENT_BUILD.resolve() != CLIENT_BUILD or client.resolve() != client
            or not client.is_file() or client.stat().st_size != CLIENT_BYTES
            or digest(client) != CLIENT_SHA256):
        raise RuntimeError(f"Verified Mojang client required: {client}")
    runtime, entries = runtime_manifest(paper)
    verify_runtime(entries)
    # Reuse libraries from the verified Paper fixture without putting its
    # server classes on the classpath. Only the exact client supplies game types.
    libraries = [path for path in entries if path.is_relative_to(runtime / "libraries")]
    return (client, rgn_jar, *libraries)


def check_client_input(java, javac, paper, rgn_jar, native):
    classpath = os.pathsep.join(map(str, client_libraries(paper, rgn_jar)))
    sources = SOURCE / "client"
    with TemporaryDirectory(dir=CLIENT_BUILD, prefix="contract-") as directory:
        classes = Path(directory).resolve()
        if classes.parent != CLIENT_BUILD:
            raise RuntimeError("Client compiler output outside the owned build")
        subprocess.run([javac, "--release", "25", "-cp", classpath, "-d", classes,
                        *sorted((sources / "src").glob("*.java")),
                        *sorted((SOURCE / "shared").glob("*.java")),
                        *sorted((sources / "test").glob("*.java"))],
                       cwd=classes, env=java_environment(), check=True, timeout=60)
        for category in ("directions", "freshness", "release", "refusals", "flight"):
            subprocess.run([java, "--enable-native-access=ALL-UNNAMED", "-cp",
                            os.pathsep.join((str(classes), classpath)),
                            "rgn.minecraft.client.PlayerInputContract", native, category],
                           cwd=classes, env=java_environment(), check=True, timeout=30)


def fabric_artifact(spec):
    name, size, expected = spec
    path = CLIENT_BUILD / "fabric" / name
    if (path.resolve() != path or not path.is_file() or path.stat().st_size != size
            or digest(path) != expected):
        raise RuntimeError(f"Verified Fabric dependency required: {path}")
    return path


def fabric_compile_libraries(directory, api):
    with ZipFile(api) as bundle:
        for prefix in FABRIC_COMPILE_MODULES:
            matches = [item for item in bundle.infolist()
                       if item.filename.startswith("META-INF/jars/" + prefix)
                       and item.filename.endswith(".jar")]
            if len(matches) != 1 or matches[0].file_size > FABRIC_API[1]:
                raise RuntimeError(f"Unexpected Fabric module: {prefix}")
            path = directory / Path(matches[0].filename).name
            path.write_bytes(bundle.read(matches[0]))
            yield path


def embed_rgn(output, rgn_jar):
    with ZipFile(rgn_jar) as rgn:
        for entry in rgn.infolist():
            if entry.filename.endswith(".class") or entry.filename == "META-INF/LICENSE":
                output.writestr(entry.filename, rgn.read(entry))


def embed_classes(output, classes):
    for file in sorted(classes.rglob("*.class")):
        output.write(file, file.relative_to(classes).as_posix())


def build_connected_client(javac, paper, rgn_jar):
    libraries = client_libraries(paper, rgn_jar)
    loader, api = (fabric_artifact(spec) for spec in (FABRIC_LOADER, FABRIC_API))
    platform = CLIENT_BUILD / ("windows-x64" if os.name == "nt" else "linux-x64")
    if platform.resolve() != platform:
        raise RuntimeError("Client output must remain in the fixture build")
    platform.mkdir(exist_ok=True)
    sources = SOURCE / "client"
    output = platform / "rgn-minecraft-player-client.jar"
    if output.resolve() != output:
        raise RuntimeError("Unexpected client JAR output")
    with TemporaryDirectory(dir=platform, prefix="compile-") as directory:
        scratch = Path(directory).resolve()
        if scratch.parent != platform:
            raise RuntimeError("Client compiler scratch outside the fixture build")
        classes = scratch / "classes"
        dependencies = (*libraries, loader, *fabric_compile_libraries(scratch, api))
        classpath = os.pathsep.join(map(str, dependencies))
        subprocess.run([javac, "--release", "25", "-cp", classpath, "-d", classes,
                        *sorted((sources / "src").glob("*.java")),
                        *sorted((sources / "fabric").glob("*.java")),
                        *sorted((SOURCE / "shared").glob("*.java"))],
                       cwd=scratch, env=java_environment(), check=True, timeout=60)
        candidate = scratch / output.name
        with ZipFile(candidate, "w", ZIP_DEFLATED) as mod:
            embed_rgn(mod, rgn_jar)
            embed_classes(mod, classes)
            mod.write(sources / "fabric.mod.json", "fabric.mod.json")
        candidate.replace(output)
    return output


def compile_libraries(paper):
    target = BUILD / "compile-api"
    target.mkdir(exist_ok=True)
    jars = []
    with ZipFile(paper) as bundle:
        for line in bundle.read("META-INF/libraries.list").decode().splitlines():
            expected, coordinate, name = line.split("\t")
            if not coordinate.startswith(COMPILE_ARTIFACTS):
                continue
            jar = target / Path(name).name
            if not jar.is_file() or jar.stat().st_size > 4 * 1024 * 1024 or digest(jar) != expected:
                try:
                    entry = bundle.getinfo("META-INF/libraries/" + name)
                except KeyError:
                    raise RuntimeError(f"Verified compile dependency required: {jar} ({expected})") from None
                if entry.file_size > 4 * 1024 * 1024:
                    raise RuntimeError(f"Compiler dependency too large: {coordinate}")
                payload = bundle.read(entry)
                if hashlib.sha256(payload).hexdigest() != expected:
                    raise RuntimeError(f"Compiler dependency hash mismatch: {coordinate}")
                jar.write_bytes(payload)
            jars.append(jar)
    if not any(jar.name.startswith("paper-api-") for jar in jars):
        raise RuntimeError("Paper API missing from verified bundle")
    for name, expected in COMPILE_ANNOTATIONS.items():
        jar = target / name
        if not jar.is_file() or jar.stat().st_size > 65536 or digest(jar) != expected:
            raise RuntimeError(f"Verified compile-only annotations required: {jar}")
        jars.append(jar)
    return jars


def compile_probe(javac, paper, rgn_jar):
    platform = BUILD / ("windows-x64" if os.name == "nt" else "linux-x64")
    if platform.resolve() != platform:
        raise RuntimeError("The platform output must remain in the fixture build")
    platform.mkdir(parents=True, exist_ok=True)
    libraries = compile_libraries(paper)
    output = platform / "rgn-minecraft-ground.jar"
    with TemporaryDirectory(dir=platform, prefix="compile-") as directory:
        classes = Path(directory).resolve()
        if classes.parent != platform:
            raise RuntimeError("Compiler output outside the owned build")
        subprocess.run([javac, "--release", "25", "-cp", os.pathsep.join(map(str, (rgn_jar, *libraries))),
                        "-d", classes, *sorted((SOURCE / "src").glob("*.java")),
                        *sorted((SOURCE / "shared").glob("*.java"))],
                       check=True, timeout=60)
        candidate = classes / output.name
        with ZipFile(candidate, "w", ZIP_DEFLATED) as plugin:
            embed_rgn(plugin, rgn_jar)
            embed_classes(plugin, classes)
            plugin.write(SOURCE / "plugin.yml", "plugin.yml")
        candidate.replace(output)
    return output, libraries


def check_contract(java, javac, plugin, dependencies, native):
    classpath = os.pathsep.join(map(str, (plugin, *dependencies)))
    with TemporaryDirectory(dir=plugin.parent, prefix="contract-") as directory:
        classes = Path(directory).resolve()
        if classes.parent != plugin.parent:
            raise RuntimeError("Contract output outside the owned build")
        subprocess.run([javac, "--release", "25", "-cp", classpath, "-d", classes,
                        *sorted((SOURCE / "test").glob("*.java"))], check=True, timeout=60)
        subprocess.run([java, "--enable-native-access=ALL-UNNAMED", "-cp",
                        str(classes) + os.pathsep + classpath,
                        "rgn.minecraft.probe.TerrainContract", native], check=True, timeout=60)
        subprocess.run([java, "-cp", str(classes) + os.pathsep + classpath,
                        "rgn.minecraft.probe.PlayerWindowContract"], check=True, timeout=30)


def run_server(java, paper, native, plugin, *, mode):
    server = BUILD / "server"
    eula = server / "eula.txt"
    properties = server / "server.properties"
    plugins = server / "plugins"
    lock = server / ".rgn-ground.lock"
    for path in (server, eula, properties, plugins, plugins / plugin.name, server / "spigot.yml", lock):
        if path.resolve() != path:
            raise RuntimeError(f"Unexpected server fixture path: {path}")
    if not eula.is_file() or "eula=true" not in eula.read_text(encoding="utf-8").splitlines():
        raise RuntimeError(f"Explicit acceptance required in {eula}")
    with fixture_lock(lock):
        runtime, entries = runtime_manifest(paper)
        with fixture_lock(runtime / ".rgn-paperclip.lock"):
            verify_runtime(entries)
            run_isolated(java, paper, native, plugin, server, properties, plugins, runtime, mode=mode)


def consume_server_output(pipe, observed, tail):
    for line in pipe:
        line = line.rstrip()
        tail.append(line[-1024:])
        entry = PROBE_LOG.fullmatch(line)
        if entry is None:
            continue
        level, message = entry.groups()
        if level == "INFO" and message == "DONE":
            event = "DONE"
        elif level == "INFO" and (result := PASS_EVENT.fullmatch(message)):
            event = result[1]
        else:
            event = "INVALID"
        observed.append(event)
        print(line, flush=True)


def run_isolated(java, paper, native, plugin, server, properties, plugins, runtime, *, mode):
    if properties.exists():
        settings = dict(line.split("=", 1) for line in properties.read_text().splitlines()
                        if line and not line.startswith("#") and "=" in line)
        required = dict(line.split("=", 1) for line in PROPERTIES.splitlines())
        # Paper writes its canonical defaults back after the first boot.
        if any(settings.get(key, "").replace("\\:", ":") != value
               for key, value in required.items()):
            raise RuntimeError("Existing server properties differ from the isolated fixture")
    else:
        properties.write_text(PROPERTIES, encoding="ascii")
    spigot = server / "spigot.yml"
    if not spigot.exists():
        with spigot.open("x", encoding="ascii") as fixture:
            fixture.write(SPIGOT_FIXTURE)
    plugins.mkdir(exist_ok=True)
    if any(path.suffix == ".jar" and path.name != plugin.name for path in plugins.iterdir()):
        raise RuntimeError("The fixture requires a dedicated plugins directory")
    shutil.copyfile(plugin, plugins / plugin.name)
    command = [java, "--enable-native-access=ALL-UNNAMED", "-Xms256m", "-Xmx1g", "-Dterminal.ansi=false",
               f"-Duser.home={server}", f"-DbundlerRepoDir={runtime}", "-Drgn.minecraft.probe=true",
               f"-Drgn.minecraft.native={native}"]
    if mode != "ground":
        command.append(f"-Drgn.minecraft.{mode}.probe=true")
    command.extend(("-jar", paper, "nogui", "--noconsole"))
    # Keep one extra slot so even an arbitrarily long stream of duplicate
    # events cannot be mistaken for exactly one complete run.
    events = MODE_EVENTS[mode]
    observed = deque(maxlen=len(events) + 1)
    tail = deque(maxlen=80)

    with subprocess.Popen(command, cwd=server, env=java_environment(), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          stdin=subprocess.DEVNULL, text=True, encoding="utf-8", errors="replace",
                          creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0) as process:
        reader = threading.Thread(target=consume_server_output, args=(process.stdout, observed, tail))
        reader.start()
        try:
            code = process.wait(timeout=150)
        except BaseException:
            process.terminate()
            try:
                process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
            raise
        finally:
            reader.join()
        if code or tuple(observed) != events:
            raise RuntimeError("Minecraft qualification failed\n" + "\n".join(tail))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jdk", required=True, type=Path)
    parser.add_argument("--prepare-runtime", action="store_true")
    parser.add_argument("--check-contract", action="store_true")
    parser.add_argument("--check-client-input", action="store_true")
    parser.add_argument("--build-player-adapters", action="store_true")
    server_mode = parser.add_mutually_exclusive_group()
    server_mode.add_argument("--run-server", dest="server_mode", action="store_const", const="ground")
    server_mode.add_argument("--run-group-server", dest="server_mode", action="store_const", const="group")
    server_mode.add_argument("--run-volume-server", dest="server_mode", action="store_const", const="volume")
    server_mode.add_argument("--run-mixed-server", dest="server_mode", action="store_const", const="mixed")
    args = parser.parse_args()
    run_probe = args.server_mode is not None
    tools = args.jdk.resolve(strict=True) / "bin"
    suffix = ".exe" if os.name == "nt" else ""
    paper = BUILD / PAPER_NAME
    if BUILD.resolve() != BUILD:
        parser.error("The Minecraft build directory must be owned by this workspace")
    if not paper.is_file() or paper.stat().st_size != PAPER_BYTES or digest(paper) != PAPER_SHA256:
        parser.error(f"Verified Paper bundle required: {paper}")
    java, javac = (tools / (name + suffix) for name in ("java", "javac"))
    if args.prepare_runtime:
        prepare_runtime(java, paper)
        if not (args.check_contract or run_probe or args.check_client_input
                or args.build_player_adapters):
            return
    rgn_jar, native = artifact_paths()
    if not rgn_jar.is_file() or not native.is_file():
        parser.error("Build :rgn-java-bindings:assemble for this platform first")
    if args.check_client_input:
        check_client_input(java, javac, paper, rgn_jar, native)
        if not (args.check_contract or run_probe or args.build_player_adapters):
            return
    plugin, dependencies = compile_probe(javac, paper, rgn_jar)
    print(f"Built {plugin}", flush=True)
    if args.build_player_adapters:
        mod = build_connected_client(javac, paper, rgn_jar)
        print(f"Built {mod}", flush=True)
    if args.check_contract:
        check_contract(java, javac, plugin, dependencies, native)
    if run_probe:
        run_server(java, paper, native, plugin, mode=args.server_mode)


if __name__ == "__main__":
    main()

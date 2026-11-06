"""Build and optionally run the isolated Paper Ground qualification."""
import argparse
from collections import deque
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import threading
from zipfile import ZIP_DEFLATED, ZipFile


SOURCE = Path(__file__).resolve().parent
ROOT = SOURCE.parents[4]
BUILD = ROOT / "build/gradle/validation/minecraft-ground"
PAPER_NAME = "paper-26.1.2-74.jar"
PAPER_SHA256 = "1d70b1dab9cf4a6de615209a536f3a45a2186240253c428213ce2188ab95e5f7"
PAPER_BYTES = 52893229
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


def digest(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def artifact_paths():
    windows = os.name == "nt"
    product = ROOT / "build/gradle/products/rgn-java"
    jar = product / ("libs/rgn-java-windows-x64.jar" if windows else "libs/rgn-java-linux-x64.jar")
    native = product / ("native/Windows/rgn_java.dll" if windows else "native/Linux/librgn_java.so")
    return jar, native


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
                        "-d", classes, *sorted((SOURCE / "src").glob("*.java"))],
                       check=True, timeout=60)
        candidate = classes / output.name
        with ZipFile(candidate, "w", ZIP_DEFLATED) as plugin, ZipFile(rgn_jar) as rgn:
            for entry in rgn.infolist():
                if entry.filename.endswith(".class") or entry.filename == "META-INF/LICENSE":
                    plugin.writestr(entry.filename, rgn.read(entry))
            for file in sorted(classes.rglob("*.class")):
                plugin.write(file, file.relative_to(classes).as_posix())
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


def run_server(java, paper, native, plugin):
    server = BUILD / "server"
    eula = server / "eula.txt"
    properties = server / "server.properties"
    plugins = server / "plugins"
    lock = server / ".rgn-ground.lock"
    for path in (server, eula, properties, plugins, plugins / plugin.name, lock):
        if path.resolve() != path:
            raise RuntimeError(f"Unexpected server fixture path: {path}")
    if not eula.is_file() or "eula=true" not in eula.read_text(encoding="utf-8").splitlines():
        raise RuntimeError(f"Explicit acceptance required in {eula}")
    lock.open("x").close()
    try:
        run_isolated(java, paper, native, plugin, server, properties, plugins)
    finally:
        lock.unlink()


def run_isolated(java, paper, native, plugin, server, properties, plugins):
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
    plugins.mkdir(exist_ok=True)
    if any(path.suffix == ".jar" and path.name != plugin.name for path in plugins.iterdir()):
        raise RuntimeError("The fixture requires a dedicated plugins directory")
    shutil.copyfile(plugin, plugins / plugin.name)
    command = [java, "--enable-native-access=ALL-UNNAMED", "-Xms256m", "-Xmx1g",
               f"-Duser.home={server}", "-Drgn.minecraft.probe=true",
               f"-Drgn.minecraft.native={native}", "-jar", paper, "nogui"]
    observed = set()
    tail = deque(maxlen=80)

    def consume(pipe):
        for line in iter(pipe.readline, ""):
            line = line.rstrip()
            tail.append(line[-1024:])
            for marker in ("RGN_MINECRAFT_PASS ARRIVAL", "RGN_MINECRAFT_PASS BLOCKED",
                           "RGN_MINECRAFT_PASS STOP", "RGN_MINECRAFT_DONE", "RGN_MINECRAFT_FAIL"):
                if marker in line:
                    observed.add(marker)
                    print(line, flush=True)

    with subprocess.Popen(command, cwd=server, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          stdin=subprocess.DEVNULL, text=True, encoding="utf-8", errors="replace",
                          creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0) as process:
        reader = threading.Thread(target=consume, args=(process.stdout,))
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
        if code or len(observed) != 4 or "RGN_MINECRAFT_FAIL" in observed:
            raise RuntimeError("Minecraft qualification failed\n" + "\n".join(tail))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jdk", required=True, type=Path)
    parser.add_argument("--check-contract", action="store_true")
    parser.add_argument("--run-server", action="store_true")
    args = parser.parse_args()
    tools = args.jdk.resolve(strict=True) / "bin"
    suffix = ".exe" if os.name == "nt" else ""
    paper = BUILD / PAPER_NAME
    if BUILD.resolve() != BUILD:
        parser.error("The Minecraft build directory must be owned by this workspace")
    if not paper.is_file() or paper.stat().st_size != PAPER_BYTES or digest(paper) != PAPER_SHA256:
        parser.error(f"Verified Paper bundle required: {paper}")
    rgn_jar, native = artifact_paths()
    if not rgn_jar.is_file() or not native.is_file():
        parser.error("Build :rgn-java:assemble for this platform first")
    java, javac = (tools / (name + suffix) for name in ("java", "javac"))
    plugin, dependencies = compile_probe(javac, paper, rgn_jar)
    print(f"Built {plugin}", flush=True)
    if args.check_contract:
        check_contract(java, javac, plugin, dependencies, native)
    if args.run_server:
        run_server(java, paper, native, plugin)


if __name__ == "__main__":
    main()

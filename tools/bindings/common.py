"""Development-only Clang/format/publishing mechanisms; no downloads or runtime dependency."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
JAVA_STYLE = "{Language: Java, BasedOnStyle: LLVM, IndentWidth: 4, ColumnLimit: 100, SortIncludes: Never, ReflowComments: Never, BreakStringLiterals: false}"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


class Frontend:
    def __init__(self, clang, java_home=None, wsl=False, *, kernel_includes=()):
        self.prefix = ["wsl.exe", "--exec"] if wsl else []
        self.clang = clang
        self.root = (subprocess.check_output(self.prefix + ["wslpath", "-a", str(ROOT)], text=True, timeout=15).strip()
                     if wsl else str(ROOT))
        self.java_home = str(java_home).replace("\\", "/") if java_home else None
        self.platform = "linux" if wsl or os.name != "nt" else "win32"
        self.includes = []
        if self.java_home:
            self.includes.extend(("-I" + self.root + "/modules/rgn-java-bindings/src/main/cpp",
                                  "-I" + self.java_home + "/include",
                                  "-I" + self.java_home + "/include/" + self.platform))
        self.includes.extend("-I" + directory for directory in
                             (kernel_includes or (self.root + "/modules/rgn-kernel/include",)))
        self.headers = set()
        version = self.run([clang, "--version"], text=True).stdout
        if not re.search(r"\bversion 22\.", version):
            raise RuntimeError("Clang 22 required")
        self.version = version.splitlines()[0]

    def run(self, command, **kwargs):
        return subprocess.run(self.prefix + list(map(str, command)), cwd=ROOT, check=True,
                              capture_output=True, timeout=60, **kwargs)

    def declaration(self, name, header):
        nodes = [node for node in self.matching_declarations(name, header)
                 if node.get("completeDefinition") or node["kind"] in ("EnumDecl", "TypeAliasDecl")]
        if len(nodes) != 1:
            raise RuntimeError("Expected one complete declaration: " + name)
        return nodes[0]

    def matching_declarations(self, name, header):
        self.headers.add(header)
        command = [self.clang, "-std=c++20", "-fsyntax-only", *self.includes,
                   "-Xclang", "-ast-dump=json", "-Xclang", "-ast-dump-filter=" + name,
                   "-x", "c++", "-"]
        result = self.run(command, input='#include "' + header + '"\n', text=True).stdout
        if len(result.encode()) > 8 << 20:
            raise RuntimeError("AST exceeds 8 MiB after capture (not a compiler RAM bound)")
        decoder, nodes = json.JSONDecoder(), []
        remaining = result.lstrip()
        while remaining:
            node, consumed = decoder.raw_decode(remaining)
            if node.get("name") == name.split("::")[-1]:
                nodes.append(node)
            remaining = remaining[consumed:].lstrip()
        return nodes

    def dependencies(self, target):
        # For H distinct public headers, O(H) retained paths and O(H log H)
        # ordering per scan, excluding compiler work and depfile contents.
        # Scan the transitive includes together and let Clang quote paths.
        command = [self.clang, "-std=c++20", *self.includes, "-MM", "-MQ", target.as_posix(),
                   "-x", "c++", "-"]
        includes = "".join(f'#include "{header}"\n' for header in sorted(self.headers))
        return self.run(command, input=includes, text=True).stdout

    def format(self, data, cpp=False):
        version = self.run(["clang-format-22", "--version"], text=True).stdout
        if "version 22.1.8" not in version:
            raise RuntimeError("Pinned clang-format22.1.8 required")
        command = ["clang-format-22", "--assume-filename=" +
                   (self.root + "/modules/rgn-java-bindings/src/main/cpp/jni/generated.h" if cpp else "Binding.java"),
                   "--style=file" if cpp else "--style=" + JAVA_STYLE]
        result = self.run(command, input=data).stdout
        if b"".join(data.split()) != b"".join(result.split()):
            raise RuntimeError("Formatter changed tokens")
        if result != self.run(command, input=result).stdout:
            raise RuntimeError("Formatter is not idempotent")
        if not cpp:
            body = re.sub(r"(?m)^\s*(?:package|import)\s+[^;]+;", "", result.decode())
            body = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"', "", body, flags=re.S)
            if re.search(r"\b(?:java|rgn)\.[a-z]\w*\.", body):
                raise RuntimeError("Qualified Java type outside imports")
        return result


def owned(path):
    resolved = path.resolve()
    parents = [ROOT / "build/gradle/products/rgn-java-bindings/generated",
               ROOT / "modules/rgn-java-bindings/src/generated"]
    if not any(resolved != p.resolve() and resolved.is_relative_to(p.resolve()) for p in parents):
        raise RuntimeError("Binding output outside its owned generated tree")
    return resolved


def publish(directory, stage, inputs, tools, maximum_files=32):
    directory, stage = owned(directory), owned(stage)
    files = sorted((p for p in stage.rglob("*") if p.is_file()), key=lambda p: p.relative_to(stage).as_posix())
    if maximum_files < 1 or len(files) > maximum_files or any(not p.is_file() or p.is_symlink() or p.stat().st_size > 4 << 20 for p in files):
        raise RuntimeError("Invalid generated inventory")
    if sum(p.stat().st_size for p in files) > 16 << 20:
        raise RuntimeError("Generated output exceeds 16 MiB")
    manifest = directory / "manifest.json"
    previous = json.loads(manifest.read_text())["outputs"] if manifest.exists() else {}
    current = {p.relative_to(stage).as_posix(): digest(p) for p in files}
    for name, expected in previous.items():
        if Path(name).is_absolute() or ".." in Path(name).parts:
            raise RuntimeError("Invalid previous output name")
        path = owned(directory / name)
        if path.exists() and digest(path) != expected:
            raise RuntimeError("Generated output was edited: " + name)
    # F files/B bytes: O(B) comparisons and O(F) digests; O(largest file)
    # temporary bytes. Preserve stable timestamps; only retired owned files are
    # removed. Compiler/formatter/VM and filesystem metadata costs excluded.
    for path in files:
        name = path.relative_to(stage).as_posix()
        target = owned(directory / name)
        if target.exists() and name not in previous:
            raise RuntimeError("Refusing to replace an unowned output")
        target.parent.mkdir(parents=True, exist_ok=True)
        if target.exists() and target.read_bytes() == path.read_bytes():
            path.unlink()
        else:
            path.replace(target)
    for name in set(previous) - set(current):
        target = owned(directory / name)
        if target.exists():
            target.unlink()
            parent = target.parent
            while parent != directory and not any(parent.iterdir()):
                parent.rmdir()
                parent = parent.parent
    encoded = json.dumps(dict(inputs=inputs, tools=tools, outputs=current), indent=2) + "\n"
    if not manifest.exists() or manifest.read_text() != encoded:
        manifest.write_text(encoded, encoding="utf-8", newline="\n")


def verify(directory, inputs):
    directory = owned(directory)
    manifest = json.loads((directory / "manifest.json").read_text())
    if manifest["inputs"] != inputs:
        raise RuntimeError("Generated binding is stale; regenerate explicitly")
    for name, expected in manifest["outputs"].items():
        if Path(name).is_absolute() or ".." in Path(name).parts or digest(owned(directory / name)) != expected:
            raise RuntimeError("Generated binding changed: " + name)

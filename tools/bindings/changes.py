"""Generate the product JNI change-family projection from its C++ declarations."""
import argparse
import json
from pathlib import Path
import re
import subprocess
from common import ROOT, Frontend, digest, owned, publish, verify

CPP = "rgn_java::jni::navigation::"
HEADER = "jni/navigation/search/changes.h"
PACKAGE = "rgn.internal.jni.navigation.search"
OWNER = PACKAGE.replace(".", "/") + "/NativeChanges"
OUTPUT = ROOT / "modules/rgn-java-bindings/src/generated/changes"
NAMES = {"rgn::SourceRevision": "Revision", "rgn::SearchChangeStatistics": "Statistics",
         "rgn::SearchChangeStatus": "BuildStatus", **{CPP + "Changes" + name: name for name in
         ("Limits", "Info", "Report", "Build", "Page", "PageStatus")}}
BUILD_STATUS = dict(ready="READY", invalidRevision="INVALID", stateLimit="MEMORY_LIMIT",
                    workLimit="WORK_LIMIT", memoryLimit="MEMORY_LIMIT", allocationFailure="ALLOCATION_FAILURE",
                    resourceFailure="NATIVE_FAILURE")
PAGE_STATUS = dict(ready="READY", invalidRange="INVALID", memoryLimit="MEMORY_LIMIT", workLimit="WORK_LIMIT")
SCALARS = ("std::size_t", "std::uint64_t")
SPAN = "std::span<const rgn::SearchState>"


def inputs():
    paths = [Path(__file__).resolve(), ROOT / "tools/bindings/common.py", ROOT / "tools/bindings/changes.i",
             ROOT / "modules/rgn-java-bindings/src/main/cpp" / HEADER,
             ROOT / "modules/rgn-java-bindings/src/main/cpp/jni/support/generated_values.h",
             ROOT / "modules/rgn-java-bindings/src/main/java/rgn/support/Revision.java",
             ROOT / ".clang-format", ROOT / ".clang-format-version"]
    paths += [ROOT / "modules/rgn-kernel/include/rgn" / name for name in
              ("planning/search_graph.h", "planning/search.h", "support/source_revision.h")]
    return {p.relative_to(ROOT).as_posix(): digest(p) for p in paths}


def upper(name):
    return re.sub(r"(?<!^)(?=[A-Z])", "_", name).upper()


class Projection:
    def __init__(self, frontend):
        self.frontend, self.nodes = frontend, {}
        owner = frontend.declaration(CPP + "ChangesPeer", HEADER)
        methods = {n["name"] for n in owner["inner"] if n["kind"] == "CXXMethodDecl"
                   and not n.get("isImplicit") and not n.get("explicitlyDeleted")}
        fields = [(n["name"], n["type"]["qualType"]) for n in owner["inner"] if n["kind"] == "FieldDecl"]
        if methods != {"create", "inspect", "share", "states"} or fields != [("value", "const rgn::SearchChangeSet")]:
            raise RuntimeError("Unclassified change owner shape")
        state = frontend.declaration("rgn::SearchState", HEADER)
        if [(n["name"], n["type"]["qualType"]) for n in state["inner"] if n["kind"] == "FieldDecl"] != [("value", "std::uint64_t")]:
            raise RuntimeError("State ID array policy changed")
        for name in NAMES:
            self.add(name)

    def qualify(self, name):
        if name.startswith("std::optional<"):
            return "std::optional<" + self.qualify(name[14:-1]) + ">"
        if name in (*SCALARS, SPAN, "rgn::SearchChangeSet") or name in NAMES:
            return name
        choices = [key for key in NAMES if key.split("::")[-1] == name]
        if len(choices) != 1:
            raise RuntimeError("Unclassified binding value: " + name)
        return choices[0]

    def add(self, name):
        name = self.qualify(name)
        if name.startswith("std::optional<"):
            self.add(name[14:-1]); return
        if name in self.nodes or name in (*SCALARS, SPAN, "rgn::SearchChangeSet"):
            return
        node = self.frontend.declaration(name, HEADER)
        if node["kind"] == "EnumDecl":
            values = [n["name"] for n in node["inner"] if n["kind"] == "EnumConstantDecl"]
            expected = BUILD_STATUS if name == "rgn::SearchChangeStatus" else PAGE_STATUS
            if set(values) != set(expected):
                raise RuntimeError("Unclassified status mapping: " + name)
            self.nodes[name] = ("enum", values); return
        if node.get("bases") or node.get("tagUsed") != "struct":
            raise RuntimeError("Expected a public value record: " + name)
        fields = [(n["name"], self.qualify(n["type"]["qualType"])) for n in node["inner"] if n["kind"] == "FieldDecl"]
        if not fields or len(fields) > 32:
            raise RuntimeError("Invalid value fields")
        if name == "rgn::SourceRevision" and fields != [("identity", "std::uint64_t"), ("revision", "std::uint64_t")]:
            raise RuntimeError("External Revision identity policy changed")
        if name == CPP + "ChangesPage" and fields != [("status", CPP + "ChangesPageStatus"), ("work", "std::uint64_t"), ("states", SPAN)]:
            raise RuntimeError("Page lifetime/cap policy changed")
        for _, field_type in fields:
            self.add(field_type)
        self.nodes[name] = ("record", fields)

    def java_type(self, name):
        if name in SCALARS: return "long"
        if name == SPAN: return "long[]"
        if name == "rgn::SearchChangeSet": return "NativeChanges"
        if name.startswith("std::optional<"): return "Optional<" + self.java_type(name[14:-1]) + ">"
        return NAMES[name]

    def descriptor(self, name):
        if name in SCALARS: return "J"
        if name == SPAN: return "[J"
        if name == "rgn::SearchChangeSet": return "L" + OWNER + ";"
        if name.startswith("std::optional<"): return "Ljava/util/Optional;"
        return "Lrgn/support/Revision;" if name == "rgn::SourceRevision" else "L" + OWNER + "$" + NAMES[name] + ";"

    def field_name(self, name, field):
        return "nativeStatus" if name in (CPP + "ChangesReport", CPP + "ChangesPage") and field == "status" else field

    def records(self):
        result = []
        for name, (kind, fields) in self.nodes.items():
            short = NAMES[name]
            if name == "rgn::SourceRevision": continue
            if kind == "enum":
                mapping = BUILD_STATUS if name == "rgn::SearchChangeStatus" else PAGE_STATUS
                result.append("public enum " + short + " {" + ",".join(upper(v) for v in fields) + ";\npublic Status status(){return switch(this){" + "".join("case " + upper(v) + " -> Status." + mapping[v] + ";" for v in fields) + "};}\n")
                if name == "rgn::SearchChangeStatus":
                    result.append("public Phase phase(){return switch(this){" + "".join("case " + upper(v) + " -> Phase." + upper(v) + ";" for v in fields) + "};}\n")
                result.append("}\n"); continue
            result.append("public record " + short + "(" + ",".join(self.java_type(t) + " " + self.field_name(name, f) for f,t in fields) + "){\npublic " + short + "{\n")
            for field, field_type in fields:
                java_field = self.field_name(name, field)
                if field_type not in SCALARS: result.append("Objects.requireNonNull(" + java_field + ");\n")
                elif short == "Limits": result.append("nonnegative(" + java_field + ");\n")
            result.append("}\n")
            if short in ("Report", "Page"): result.append("public Status status(){return nativeStatus.status();}\n")
            if short == "Report": result.append("public Phase phase(){return statistics.isPresent()?nativeStatus.phase():Phase.NOT_STARTED;}\n")
            result.append("}\n")
        return "".join(result)

    def codec(self):
        output = ['// Generated from the C++ declarations; do not edit.\n#pragma once\n#include "jni/support/generated_values.h"\n#include "' + HEADER + '"\nnamespace rgn_java::jni::generated {\n']
        for name, (kind, fields) in self.nodes.items():
            short, target = NAMES[name], self.descriptor(name)[1:-1]
            output.append("template<>struct Codec<" + name + ">{\n")
            if kind == "enum":
                output.append("static jobject copy(JNIEnv& env," + name + " value){switch(value){" + "".join("case " + name + "::" + v + ':return enumValue(env,"' + target + '","' + upper(v) + '","L' + target + ';");' for v in fields) + '}throw std::invalid_argument("Unknown native enum");}\n};\n')
                continue
            if short == "Build":
                if fields != [("report", CPP + "ChangesReport"), ("changes", "std::optional<rgn::SearchChangeSet>")]:
                    raise RuntimeError("Build publication policy changed")
                output.append('static jobject copy(JNIEnv& env,const ' + name + '& value){\nLocalFrame frame(env,64);checked(env,frame.valid());\nauto report=copyValue(env,value.report);\nauto finish=[&](jobject owner){return construct(env,"' + target + '","(' + self.descriptor(CPP + "ChangesReport") + 'Ljava/util/Optional;)V",report,optional(env,owner));};\nif(!value.changes)return frame.pop(finish(nullptr));\nreturn frame.pop(publishPeer(env,std::make_unique<' + CPP + 'ChangesPeer>(*value.changes),[&](jlong handle){auto owner=construct(env,"' + OWNER + '","(J)V",handle);return finish(owner);}));\n}\n};\n')
                continue
            if short in ("Revision", "Limits"):
                output.append('static ' + name + ' read(JNIEnv& env,jobject value){LocalFrame frame(env,64);checked(env,frame.valid());auto type=checked(env,env.FindClass("' + target + '"));requireInstance(env,value,type);Record input(env,value);\nreturn {' + ",".join('std::bit_cast<std::uint64_t>(input.wide("' + f + '"))' if short == "Revision" else 'countValue<' + t + '>(input.wide("' + f + '"))' for f,t in fields) + '};}\n')
            output.append('static jobject copy(JNIEnv& env,const ' + name + '& value){LocalFrame frame(env,64);checked(env,frame.valid());\n')
            arguments = []
            for i, (field, field_type) in enumerate(fields):
                member = "value." + field
                if field_type in SCALARS:
                    expression = "std::bit_cast<jlong>(" + member + ")" if short == "Revision" else "countValue(" + member + ")"
                elif field_type == SPAN:
                    expression = "copyLongArray(env," + member + ".size(),[&](std::size_t i){return std::bit_cast<jlong>(" + member + "[i].value);})"
                else:
                    expression = "copyValue(env," + member + ")"
                output.append("auto field" + str(i) + "=" + expression + ";\n")
                arguments.append("field" + str(i))
            output.append('return frame.pop(construct(env,"' + target + '","(' + "".join(self.descriptor(t) for _,t in fields) + ')V",' + ",".join(arguments) + '));}\n};\n')
        return "".join(output) + "}\n"

    def maps(self):
        output = []
        for name in self.nodes:
            java_name = self.java_type(name)
            for mapping in ("jni", "jtype", "jstype"):
                target = "jobject" if mapping == "jni" else ("NativeChanges." + java_name if mapping == "jtype" and name != "rgn::SourceRevision" else java_name)
                output.append('%typemap(' + mapping + ') ' + name + ' "' + target + '";\n')
            output.append('%typemap(javain) ' + name + ' "Objects.requireNonNull($javainput)";\n')
            if name in ("rgn::SourceRevision", CPP + "ChangesLimits"):
                output.append('%typemap(in) ' + name + ' {$1=rgn_java::jni::invokeValue<' + name + '>(*jenv,[&]{return rgn_java::jni::generated::readValue<' + name + '>(*jenv,$input);});if(jenv->ExceptionCheck())return $null;}\n')
            output.append('%typemap(out) ' + name + ' {$result=rgn_java::jni::invokeValue<jobject>(*jenv,[&]{return rgn_java::jni::generated::copyValue(*jenv,$1);});}\n')
            output.append('%typemap(javaout) ' + name + ' {enter();try{return $jnicall;}finally{leave();}}\n')
        output.append('%typemap(javaout) ' + CPP + 'ChangesBuild create {return $jnicall;}\n')
        output.append('%typemap(javacode) ' + CPP + 'ChangesPeer %{\n' + self.records() + '\n%}\n')
        return "".join(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--verify", action="store_true")
    parser.add_argument("--swig", type=Path)
    parser.add_argument("--clang", default="clang++-22")
    parser.add_argument("--clang-java-home")
    parser.add_argument("--wsl", action="store_true")
    args = parser.parse_args()
    if args.verify:
        verify(OUTPUT, inputs()); print("Generated JNI changes: inputs/outputs verified"); return
    if not args.swig or not args.clang_java_home:
        parser.error("Explicit --swig and --clang-java-home required for generation")
    frontend = Frontend(args.clang, args.clang_java_home, args.wsl)
    version = subprocess.check_output([str(args.swig.resolve()), "-version"], text=True, timeout=15)
    if "SWIG Version 4.5.1" not in version: raise RuntimeError("SWIG4.5.1 required")
    output = owned(OUTPUT); output.mkdir(parents=True, exist_ok=True)
    stage = owned(ROOT / "build/gradle/products/rgn-java-bindings/generated/changes-stage")
    stage.mkdir(parents=True, exist_ok=True)
    if any(stage.iterdir()): raise RuntimeError("Unfinished binding stage; inspect before retry")
    try:
        projection = Projection(frontend)
        (stage / "changes_values.h").write_text(projection.codec(), encoding="utf-8")
        (stage / "changes_maps.i").write_text(projection.maps(), encoding="utf-8")
        subprocess.run([str(args.swig.resolve()), "-c++", "-java", "-Werror", "-package", PACKAGE,
                        "-I" + str(ROOT / "modules/rgn-java-bindings/src/main/cpp"), "-I" + str(stage),
                        "-outdir", str(stage), "-o", str(stage / "changes_wrap.cpp"), "tools/bindings/changes.i"],
                       cwd=ROOT, check=True, timeout=60)
        expected = {"changes_values.h", "changes_maps.i", "changes_wrap.cpp", "NativeChanges.java", "ChangesJni.java", "ChangesBindings.java"}
        if {p.name for p in stage.iterdir()} != expected: raise RuntimeError("Unexpected SWIG output inventory")
        empty_module = stage / "ChangesBindings.java"
        if not re.fullmatch(r"(?s).*public class ChangesBindings\s*\{\s*\}\s*", empty_module.read_text()):
            raise RuntimeError("Unclassified free function in generated module")
        empty_module.unlink()
        for path in list(stage.iterdir()):
            if path.suffix == ".i": path.unlink(); continue
            # Match Git's owned source attributes before hashing/publishing;
            # native Windows generators otherwise produce CRLF fingerprints
            # that fail after a fresh Linux checkout normalizes the same text.
            data = path.read_bytes().replace(b"\r\n", b"\n")
            if path.suffix == ".cpp":
                clean = b"\n".join(line.rstrip(b" \t") for line in data.splitlines()).rstrip() + b"\n"
                if b"".join(data.split()) != b"".join(clean.split()):
                    raise RuntimeError("Generated whitespace cleanup changed tokens")
                data = clean
            path.write_bytes(data)
            if path.suffix in (".h", ".java"): path.write_bytes(frontend.format(path.read_bytes(), cpp=path.suffix == ".h"))
            folder = stage / ("java/" + PACKAGE.replace(".", "/") if path.suffix == ".java" else "cpp")
            folder.mkdir(parents=True, exist_ok=True)
            path.replace(folder / path.name)
        publish(output, stage, inputs(), dict(swig="4.5.1", swig_sha256=digest(args.swig), clang=frontend.version))
        print("Generated JNI changes from C++ contracts: 4 sources")
    finally:
        for path in sorted(stage.rglob("*"), key=lambda p: len(p.parts), reverse=True):
            if path.is_file() and not path.is_symlink(): path.unlink()
            elif path.is_dir(): path.rmdir()
        stage.rmdir()


if __name__ == "__main__":
    main()

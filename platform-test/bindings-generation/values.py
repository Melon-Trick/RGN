# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Experimental value policy: Clang owns declarations; this module never parses C++."""
import json
import os
import re
import subprocess
import run as common

PACKAGE = "rgn.generated.probe"
JNI_PACKAGE = PACKAGE.replace(".", "/")
PREAMBLE = "// Generated from the real C++ AST; do not edit.\n"


def declaration(name, include=None, header="callback_probe.h", *, jni=True):
    root = common.clang_root()
    command = ["clang++-22", "-std=c++20", "-fsyntax-only",
               "-I" + root + "/modules/rgn-kernel/include",
               "-I" + root + "/platform-test/bindings-generation/cpp",
               "-Xclang", "-ast-dump=json", "-Xclang", "-ast-dump-filter=" + name,
               "-x", "c++", "-"]
    if jni:
        command[3:3] = ["-I/usr/lib/jvm/java-25-openjdk-amd64/include",
                        "-I/usr/lib/jvm/java-25-openjdk-amd64/include/linux"]
    if include:
        command[3:3] = ["-I" + root + "/" + include.relative_to(common.ROOT).as_posix()]
    if os.name == "nt":
        command = ["wsl.exe", "--exec", *command]
    result = subprocess.run(command, input='#include "' + header + '"\n',
                            text=True, capture_output=True, check=True, timeout=30)
    if len(result.stdout.encode()) > 8 << 20:
        raise RuntimeError("Value AST exceeds 8 MiB after capture")
    remaining, nodes = result.stdout.lstrip(), []
    decoder = json.JSONDecoder()
    while remaining:
        node, consumed = decoder.raw_decode(remaining)
        if node.get("name") == name.split("::")[-1] and (node.get("completeDefinition") or node["kind"] == "EnumDecl"):
            nodes.append(node)
        remaining = remaining[consumed:].lstrip()
    if len(nodes) != 1:
        raise RuntimeError("Expected one complete declaration: " + name)
    return nodes[0]


def qualify(name):
    if name in ("double", "bool", "std::uint64_t", "std::size_t"):
        return name
    if name.startswith("std::optional<"):
        return "std::optional<" + qualify(name[14:-1]) + ">"
    if "::" not in name:
        name = "rgn::" + name
    if not re.fullmatch(r"(?:rgn|rgn_probe)::[A-Z][A-Za-z0-9]*", name):
        raise RuntimeError("Unsupported value type: " + name)
    return name


class Values:
    def __init__(self, include=None, header="callback_probe.h", *, jni=True):
        self.nodes = {}
        self.include = include
        self.header = header
        self.jni = jni

    def add(self, name):
        name = qualify(name)
        if name.startswith("std::optional<"):
            self.add(name[14:-1])
            return
        if name in ("double", "bool", "std::uint64_t", "std::size_t") or name in self.nodes:
            return
        node = declaration(name, self.include, self.header, jni=self.jni)
        if node["kind"] == "EnumDecl":
            self.nodes[name] = ("enum", [n["name"] for n in node["inner"] if n["kind"] == "EnumConstantDecl"])
            return
        if node["kind"] != "CXXRecordDecl" or node.get("bases"):
            raise RuntimeError("Unsupported value shape: " + name)
        fields, access = [], "public" if node["tagUsed"] == "struct" else "private"
        for child in node["inner"]:
            if child["kind"] == "AccessSpecDecl":
                access = child["access"]
            elif child["kind"] == "FieldDecl":
                if access != "public" and name != "rgn::Aabb":
                    raise RuntimeError("Private field requires a value policy: " + name)
                fields.append((child["name"], qualify(child["type"]["qualType"])))
        if name == "rgn::Aabb":
            # A semantic class policy selects real accessors/factory, not its private layout.
            methods = {c["name"]: c for c in node["inner"] if c["kind"] == "CXXMethodDecl"}
            fields = []
            for getter in ("minimum", "maximum"):
                method = methods[getter]
                if method["type"]["qualType"] != "Vec3 () const noexcept":
                    raise RuntimeError("Aabb accessor contract changed")
                fields.append((getter, "rgn::Vec3"))
            if methods["fromCorners"]["type"]["qualType"] != "std::optional<Aabb> (Vec3, Vec3) noexcept":
                raise RuntimeError("Aabb factory contract changed")
        if name == "rgn::MovementExecutionSettings":
            # This non-aggregate retains a five-field compatibility constructor;
            # its public recovery field is assigned afterwards, never dropped.
            constructors = [n for n in node["inner"] if n["kind"] == "CXXConstructorDecl" and not n.get("isImplicit")]
            parameters = [[qualify(p["type"]["qualType"]) for p in n.get("inner", []) if p["kind"] == "ParmVarDecl"] for n in constructors]
            if len(fields) != 6 or fields[-1][0] != "recovery" or parameters != [[t for _,t in fields[:-1]]]:
                raise RuntimeError("Execution settings constructor policy changed")
        if not fields or len(fields) > 32:
            raise RuntimeError("Unsupported/oversized value record: " + name)
        for _, field_type in fields:
            self.add(field_type)
        self.nodes[name] = ("record", fields)

    def java_type(self, name):
        if name.startswith("std::optional<"):
            return "Optional<" + self.java_type(name[14:-1]) + ">"
        return {"double": "double", "bool": "boolean", "std::uint64_t": "BigInteger", "std::size_t": "BigInteger"}.get(name, name.split("::")[-1])

    def descriptor(self, name):
        if name in ("double", "bool"):
            return "D" if name == "double" else "Z"
        if name in ("std::uint64_t", "std::size_t"):
            return "Ljava/math/BigInteger;"
        if name.startswith("std::optional<"):
            return "Ljava/util/Optional;"
        return "L" + JNI_PACKAGE + "/" + name.split("::")[-1] + ";"

    def emit(self, directory):
        native = [PREAMBLE, '#pragma once\n#include "value_policy.h"\n#include "' + self.header + '"\nnamespace rgn_probe {\n']
        for name, (kind, fields) in self.nodes.items():
            short = name.split("::")[-1]
            if kind == "enum":
                java = f"public enum {short} {{" + ", ".join(fields) + "}\n"
                read = "".join(f'if(enumMatches(env, value, "{JNI_PACKAGE}/{short}", "{v}", "L{JNI_PACKAGE}/{short};")) return {name}::{v};\n' for v in fields)
                copy = "switch(value){\n" + "".join(f'case {name}::{v}: return enumValue(env,"{JNI_PACKAGE}/{short}","{v}","L{JNI_PACKAGE}/{short};");\n' for v in fields) + '} throw std::invalid_argument("Unknown native enum");\n'
                read += 'throw std::invalid_argument("Unknown Java enum");\n'
            else:
                java = f"public record {short}(" + ", ".join(self.java_type(t) + " " + n for n, t in fields) + ") {\n"
                java += f"public {short} {{\n" + "".join(f"Objects.requireNonNull({n});\n" for n, t in fields if t not in ("double", "bool")) + "}\n}\n"
                read = f'Record input(env,value);\n'
                expressions = []
                for n, t in fields:
                    if t == "double":
                        expression = f'input.number("{n}")'
                    elif t == "bool":
                        expression = f'input.flag("{n}")'
                    else:
                        expression = f'readValue<{t}>(env,input.object("{n}","{self.descriptor(t)}"))'
                    expressions.append(expression)
                if name == "rgn::Aabb":
                    read += "auto result=rgn::Aabb::fromCorners(" + ",".join(expressions) + ');\nif(!result) throw std::invalid_argument("Invalid Aabb corners");\nreturn *result;\n'
                elif name == "rgn::MovementExecutionSettings":
                    read += name + " result{" + ",".join(expressions[:-1]) + "};\nresult." + fields[-1][0] + "=" + expressions[-1] + ";\nreturn result;\n"
                else:
                    read += "return {" + ",".join(expressions) + "};\n"
                copied = []
                copy = ""
                for i, (n, t) in enumerate(fields):
                    member = "value." + n + ("()" if name == "rgn::Aabb" else "")
                    expression = member if t in ("double", "bool") else f"copyValue<{t}>(env,{member})"
                    copy += f"auto field{i}={expression};\n"
                    copied.append(f"field{i}")
                signature = "(" + "".join(self.descriptor(t) for _, t in fields) + ")V"
                copy += f'return frame.pop(construct(env,"{JNI_PACKAGE}/{short}","{signature}",' + ",".join(copied) + "));\n"
            java = PREAMBLE + f"package {PACKAGE};\nimport java.math.BigInteger;\nimport java.util.Objects;\nimport java.util.Optional;\n" + java
            (directory / (short + ".java")).write_text(java, encoding="utf-8")
            native.append(f'template<> struct ValueCodec<{name}> {{\nstatic {name} read(JNIEnv& env,jobject value) {{\nLocalFrame frame(env,64); checked(env,frame.valid());\nauto type=checked(env,env.FindClass("{JNI_PACKAGE}/{short}")); requireInstance(env,value,type);\n' + read + '}\n' + f'static jobject copy(JNIEnv& env,const {name}& value) {{\nLocalFrame frame(env,64); checked(env,frame.valid());\n' + (copy if kind == "record" else "return frame.pop([&]() -> jobject {" + copy + "}());\n") + '}\n};\n')
        native.append("}\n")
        (directory / "native_values.h").write_text("".join(native), encoding="utf-8")
        return {name.split("::")[-1] + ".java" for name in self.nodes} | {"native_values.h"}

    def swig(self):
        result = []
        for name in self.nodes:
            short = name.split("::")[-1]
            for form in (name, "const " + name + "&"):
                result += [f'%typemap(jni) {form} "jobject";', f'%typemap(jtype) {form} "{short}";',
                           f'%typemap(jstype) {form} "{short}";', f'%typemap(javain) {form} "$javainput";',
                           f'%typemap(out) {form} {{ $result = rgn_java::jni::invokeValue<jobject>(*jenv,[&] {{ return rgn_probe::copyValue<{name}>(*jenv,' + ("*$1" if "&" in form else "$1") + "); }); }"]
                # Only aggregate roots cross downcalls in this probe. Aabb is nested and uses its native factory.
                if name != "rgn::Aabb":
                    local = f"(std::optional<{name}> temporary)"
                    result.append(f'%typemap(in) {form} {local} {{ temporary = rgn_java::jni::invokeValue<std::optional<{name}>>(*jenv,[&] {{ return std::optional<{name}>{{rgn_probe::readValue<{name}>(*jenv,$input)}}; }}); if(jenv->ExceptionCheck()) return $null; ' + ("$1=&*temporary;" if "&" in form else "$1=std::move(*temporary);") + " }")
                result.append(f'%typemap(javaout) {form} {{ enter(); try {{ return $jnicall; }} finally {{ leave(); }} }}')
        return "\n".join(result) + "\n"

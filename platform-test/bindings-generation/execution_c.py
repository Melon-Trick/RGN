# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Generate the private C client of the shared execution fixture."""
import argparse
from pathlib import Path
import sys

from execution_codegen import DELIVERY, HEADER, SETUP, contract
from values import qualify

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/bindings"))
import c_values
import probe_exports


PREFIX = "rgnExecutionProbe"
TYPE = "RgnExecutionProbe"
STATUS = TYPE + "Status"
SCALARS = {"bool": "bool", "double": "double", "std::uint64_t": "uint64_t", "std::size_t": "size_t"}
NOTE = "/* Generated from the execution fixture declarations. Development probe only. */\n"


def c_type(native):
    if native in SCALARS:
        return SCALARS[native]
    if native.startswith("std::optional<"):
        return TYPE + "Optional" + native[14:-1].split("::")[-1]
    return TYPE + native.split("::")[-1]


def decoder(native):
    # Several distinct C enums are uint32_t aliases. A named decoder keeps
    # their domains distinct even though C++ cannot overload on those aliases.
    return "decode" + c_type(native).removeprefix(TYPE)


def convert(action, native, expression):
    conversion = decoder(native) if action == "decode" else action
    return expression if native in SCALARS else f"{conversion}({expression})"


def reachable_values(values, roots):
    reachable = set()

    def visit(native):
        if native in SCALARS or native in reachable or native == "void":
            return
        reachable.add(native)
        if native.startswith("std::optional<"):
            inner = native[14:-1]
            if inner not in values.nodes:
                raise RuntimeError("Unclassified C optional: " + native)
            visit(inner)
            return
        kind, fields = values.nodes[native]
        if kind == "record":
            for _, field_type in fields:
                visit(field_type)

    for root in roots:
        visit(root)
    return reachable


def value_projection(values, operations):
    declarations, codecs = [], []
    inputs = reachable_values(values, (SETUP, DELIVERY))
    outputs = reachable_values(values, (result for result, _, _ in operations.values()))
    options = {t[14:-1]: t for kind, fields in values.nodes.values() if kind == "record"
               for _, t in fields if t.startswith("std::optional<")}
    for native, (kind, members) in values.nodes.items():
        projected = c_type(native)
        if kind == "enum":
            prefix = PREFIX + native.split("::")[-1]
            declaration, encoder = c_values.status(native, projected, prefix, members)
            declarations.append(declaration)
            if native in outputs:
                codecs.append(encoder)
            if native in inputs:
                cases = "".join(f"case {prefix}{name[0].upper()}{name[1:]}: return {native}::{name};\n"
                                for name in members)
                codecs.append(f"inline {native} {decoder(native)}({projected} value) {{\n"
                              f"switch (value) {{\n{cases}}}\n"
                              "throw std::invalid_argument(\"Unknown execution option\");\n}\n")
        else:
            declarations.append(c_values.record(projected, ((name, c_type(t)) for name, t in members)))
            if native in outputs:
                encoded = ", ".join(convert("encode", t, f"value.{name}") for name, t in members)
                codecs.append(f"inline {projected} encode(const {native}& value) noexcept {{ "
                              f"return {{{encoded}}}; }}\n")
            if native in inputs:
                fields = [convert("decode", t, f"value.{name}") for name, t in members]
                # The compatibility constructor takes the first five fields.
                if native == "rgn::MovementExecutionSettings":
                    body = f"{native} result{{{', '.join(fields[:-1])}}}; result.recovery = {fields[-1]}; return result;"
                else:
                    body = f"return {{{', '.join(fields)}}};"
                codecs.append(f"inline {native} {decoder(native)}(const {projected}& value) {{ {body} }}\n")
        option = options.get(native)
        if option:
            projected_option = c_type(option)
            declarations.append(c_values.record(projected_option, [("present", "bool"), ("value", projected)]))
            if option in outputs:
                codecs.append(f"inline {projected_option} encode(const {option}& value) noexcept {{ "
                              f"return {{value.has_value(), value ? encode(*value) : {projected}{{}}}}; }}\n")
            if option in inputs:
                codecs.append(f"inline {option} {decoder(option)}(const {projected_option}& value) {{ "
                              f"if (!value.present) return {{}}; return {decoder(native)}(value.value); }}\n")
    return "".join(declarations), "".join(codecs)


def operation_projection(operations):
    prototypes, definitions = [], []
    for name, (result, parameters, constant) in operations.items():
        arguments = [f"{'const ' if constant else ''}{TYPE}* owner"]
        arguments.extend(f"{c_type(qualify(native))} {parameter}" for parameter, native in parameters)
        call_args = ", ".join(convert("decode", qualify(native), parameter) for parameter, native in parameters)
        call = f"owner->fixture.{name}({call_args})"
        if result == "void":
            invalid = "!owner"
            body = call + ";"
        else:
            arguments.append(f"{c_type(result)}* output")
            invalid = "!owner || !output"
            body = "*output = " + convert("encode", result, call) + ";"
        entry = STATUS + " " + PREFIX + name[0].upper() + name[1:] + f"({', '.join(arguments)})"
        prototypes.append(entry + ";\n")
        definitions.append(f"{entry} {{\n    if ({invalid}) return {PREFIX}Invalid;\n"
                           f"    return project([&] {{ {body} }});\n}}\n")
    return "".join(prototypes), "".join(definitions)


LIFETIME = f"""/* An output slot must start NULL. Close clears it only after release. */
{STATUS} {PREFIX}Create(const {c_type(SETUP)}* setup, {TYPE}** slot);
{STATUS} {PREFIX}Close({TYPE}** slot);
"""

SOURCE = f"""{NOTE}#include "execution_bridge.h"
#include "{HEADER}"
#include <stdexcept>

struct {TYPE} {{
    rgn_probe::ExecutionAssembly fixture;
}};
namespace {{
template<class Action>
{STATUS} project(Action action) noexcept {{
    try {{
        action();
        return {PREFIX}Ok;
    }} catch (const std::invalid_argument&) {{
        return {PREFIX}Invalid;
    }} catch (...) {{
        return {PREFIX}Failed;
    }}
}}
"""

CLOSE = f"""
{STATUS} {PREFIX}Create(const {c_type(SETUP)}* setup, {TYPE}** slot) {{
    if (!setup || !slot || *slot) return {PREFIX}Invalid;
    return project([&] {{ *slot = new {TYPE}{{rgn_probe::ExecutionAssembly({decoder(SETUP)}(*setup))}}; }});
}}
{STATUS} {PREFIX}Close({TYPE}** slot) {{
    if (!slot) return {PREFIX}Invalid;
    if (!*slot) return {PREFIX}Ok;
    if (!rgn_probe::ExecutionAccess::released((*slot)->fixture)) return {PREFIX}Unresolved;
    delete *slot;
    *slot = nullptr;
    return {PREFIX}Ok;
}}
"""


def emit(directory, export_format, operations, values):
    records, codecs = value_projection(values, operations)
    prototypes, definitions = operation_projection(operations)
    status = f"typedef uint32_t {STATUS};\nenum {{\n" + ",\n".join(
        f"    {PREFIX}{name} = {index}" for index, name in enumerate(("Ok", "Invalid", "Unresolved", "Failed"))) + "\n};\n"
    header = NOTE + """#ifndef RGN_EXECUTION_BRIDGE_H
#define RGN_EXECUTION_BRIDGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
"""
    header += f"typedef struct {TYPE} {TYPE};\n" + status + records + LIFETIME + prototypes
    header += '#ifdef __cplusplus\n}\n#endif\n#endif\n'
    outputs = {"execution_bridge.h": header,
               "execution_bridge.cpp": SOURCE + codecs + "}\n" + CLOSE + definitions,
               "probe." + export_format: probe_exports.render(LIFETIME + prototypes, PREFIX, export_format)}
    if sum(len(source.encode()) for source in outputs.values()) > 256 << 10:
        raise RuntimeError("Execution C projection exceeds 256 KiB")
    directory.mkdir(parents=True, exist_ok=True)
    for name, source in outputs.items():
        path = directory / name
        if not path.is_file() or path.read_text(encoding="utf-8") != source:
            path.write_text(source, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--export-format", choices=probe_exports.FORMATS, required=True)
    arguments = parser.parse_args()
    emit(arguments.output, arguments.export_format, *contract())

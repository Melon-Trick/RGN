"""Emit C value declarations and named conversions from selected C++ values."""


def record(target, members):
    fields = "".join(f"    {wire_type} {name};\n" for name, wire_type in members)
    return f"typedef struct {target} {{\n{fields}}} {target};\n"


def status(native, target, prefix, members, *, unsigned_constants=False):
    # Wire ordinals identify the projected cases. The native enum may use a
    # different representation, so translate by enumerator name.
    names = [(member, prefix + member[0].upper() + member[1:]) for member in members]
    cases = "".join(f"        case {native}::{member}: return {name};\n" for member, name in names)
    declaration = f"typedef uint32_t {target};\n"
    if unsigned_constants:
        # Bindgen otherwise follows the C compiler's choice of enum signedness.
        declaration += "".join(f"#define {name} {index}u\n" for index, (_, name) in enumerate(names))
    else:
        constants = ",\n".join(f"    {name} = {index}" for index, (_, name) in enumerate(names))
        declaration += f"enum {{\n{constants}\n}};\n"
    codec = (f"inline {target} encode({native} value) noexcept {{\n"
             f"    switch (value) {{\n{cases}    }}\n    std::terminate();\n}}\n")
    return declaration, codec

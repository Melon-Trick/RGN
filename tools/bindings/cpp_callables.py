"""Selected C++ callable declarations from Clang; no language/runtime policy.

Function signatures are opaque compiler spellings, never parsed with regex.
std::function components come from FunctionProtoType's actual type children.
Bodies, AST addresses and source locations are deliberately not retained.
"""
from dataclasses import dataclass


@dataclass(frozen=True)
class Parameter:
    name: str | None
    type: str
    defaulted: bool


@dataclass(frozen=True)
class Method:
    name: str
    type: str
    parameters: tuple[Parameter, ...]
    access: str
    static: bool
    declared_virtual: bool
    pure: bool
    deleted: bool


@dataclass(frozen=True)
class Field:
    name: str
    type: str
    access: str


@dataclass(frozen=True)
class Surface:
    name: str
    methods: tuple[Method, ...]
    fields: tuple[Field, ...]
    static_fields: tuple[Field, ...]
    constructors: tuple[Method, ...]
    destructor: Method | None
    bases: tuple[str, ...]

    def method(self, name):
        selected = [value for value in self.methods if value.name == name and not value.deleted]
        if len(selected) != 1:
            raise RuntimeError("Missing or overloaded selected method: " + self.name + "::" + name)
        return selected[0]


def surface(frontend, name, header):
    node = frontend.declaration(name, header)
    if node["kind"] != "CXXRecordDecl" or node.get("tagUsed") not in ("class", "struct"):
        raise RuntimeError("Expected a C++ class/struct surface: " + name)
    access = "private" if node["tagUsed"] == "class" else "public"
    methods, fields, static_fields, constructors = [], [], [], []
    destructor = None
    for item in node.get("inner", []):
        if item.get("isImplicit"):
            continue
        kind = item["kind"]
        if kind == "AccessSpecDecl":
            access = item["access"]
        elif kind == "FieldDecl":
            if not item.get("name") or item.get("isBitfield"):
                raise RuntimeError("Unclassified owner field: " + name)
            fields.append(Field(item["name"], item["type"]["qualType"], access))
        elif kind in ("CXXMethodDecl", "CXXConversionDecl", "CXXConstructorDecl", "CXXDestructorDecl"):
            parameters = tuple(Parameter(part.get("name"), part["type"]["qualType"], "init" in part)
                               for part in item.get("inner", []) if part["kind"] == "ParmVarDecl")
            method = Method(item["name"], item["type"]["qualType"], parameters, access,
                            item.get("storageClass") == "static", bool(item.get("virtual")),
                            bool(item.get("pure")), bool(item.get("explicitlyDeleted")
                                                        or item.get("explicitlyDefaulted") == "deleted"))
            if kind == "CXXConstructorDecl":
                constructors.append(method)
            elif kind == "CXXDestructorDecl":
                destructor = method
            else:
                methods.append(method)
        elif kind == "VarDecl" and item.get("storageClass") == "static":
            static_fields.append(Field(item["name"], item["type"]["qualType"], access))
        elif kind in ("FunctionTemplateDecl", "UsingDecl"):
            raise RuntimeError("Unclassified member declaration: " + name)
    return Surface(name, tuple(methods), tuple(fields), tuple(static_fields),
                   tuple(constructors), destructor,
                   tuple(base["type"]["qualType"] for base in node.get("bases", [])))


@dataclass(frozen=True)
class Function:
    name: str
    type: str
    result: str
    parameters: tuple[str, ...]
    calling_convention: str


def function(frontend, name, header):
    alias = frontend.declaration(name, header)
    if alias["kind"] != "TypeAliasDecl":
        raise RuntimeError("Expected a selected std::function alias: " + name)
    types = alias.get("inner", [])
    if len(types) != 1 or types[0]["kind"] != "TemplateSpecializationType":
        raise RuntimeError("Unclassified function alias: " + name)
    specialization = types[0]
    if specialization.get("templateName") != "std::function":
        raise RuntimeError("Unclassified function template: " + name)
    arguments = [value for value in specialization.get("inner", [])
                 if value["kind"] == "TemplateArgument"]
    if len(arguments) != 1 or len(arguments[0].get("inner", [])) != 1:
        raise RuntimeError("Unclassified function argument: " + name)
    prototype = arguments[0]["inner"][0]
    if prototype["kind"] != "FunctionProtoType" or prototype.get("variadic"):
        raise RuntimeError("Unclassified function prototype: " + name)
    parts = prototype.get("inner", [])
    if not parts or any("type" not in part for part in parts) or "cc" not in prototype:
        raise RuntimeError("Missing function components: " + name)
    return Function(name, prototype["type"]["qualType"], parts[0]["type"]["qualType"],
                    tuple(part["type"]["qualType"] for part in parts[1:]),
                    prototype["cc"])

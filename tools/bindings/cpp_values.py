"""Read selected C++ value declarations without language/ABI conversion policies.

Clang owns parsing. This graph represents only public records, enums and explicitly
classified leaf types, not arbitrary C++ or ownership. A backend must still select
representations, check closed enum mappings and classify non-value operations.
"""


class ValueGraph:
    def __init__(self, frontend, declarations, leaves):
        # Selection maps qualified C++ symbols to their owning input header. No
        # fields/signatures, Java names, wire widths or pointer policies live here.
        self.frontend = frontend
        self.declarations = dict(declarations)
        self.leaves = frozenset(leaves)
        self.nodes = {}
        self.pending = set()

    def qualify(self, name):
        if name.startswith("std::optional<") and name.endswith(">"):
            return "std::optional<" + self.qualify(name[14:-1]) + ">"
        if name in self.leaves or name in self.declarations:
            return name
        candidates = [key for key in self.declarations if key.split("::")[-1] == name]
        if len(candidates) != 1:
            raise RuntimeError("Unclassified binding value: " + name)
        return candidates[0]

    def add(self, name):
        name = self.qualify(name)
        if name.startswith("std::optional<"):
            self.add(name[14:-1])
            return
        if name in self.nodes or name in self.leaves:
            return
        if name in self.pending:
            raise RuntimeError("Recursive value representation: " + name)
        self.pending.add(name)
        try:
            node = self.frontend.declaration(name, self.declarations[name])
            if node["kind"] == "EnumDecl":
                values = [item["name"] for item in node["inner"]
                          if item["kind"] == "EnumConstantDecl"]
                if not values or len(values) != len(set(values)):
                    raise RuntimeError("Invalid value enumerators: " + name)
                self.nodes[name] = ("enum", values)
                return
            if node.get("bases") or node.get("tagUsed") != "struct":
                raise RuntimeError("Expected a public value record: " + name)
            fields = []
            access = "public"
            for item in node.get("inner", []):
                if item["kind"] == "AccessSpecDecl":
                    access = item["access"]
                elif item["kind"] == "FieldDecl":
                    if access != "public" or not item.get("name") or item.get("isBitfield"):
                        raise RuntimeError("Unclassified value field: " + name)
                    fields.append((item["name"], self.qualify(item["type"]["qualType"])))
            # A structural generation limit, not a runtime navigation setting.
            # Bound one record before backend emission. Target representation
            # and temporary storage requirements still belong to the backend.
            if not fields or len(fields) > 32:
                raise RuntimeError("Invalid value fields: " + name)
            for _, field_type in fields:
                self.add(field_type)
            self.nodes[name] = ("record", fields)
        finally:
            self.pending.remove(name)

    def load(self):
        for name in self.declarations:
            self.add(name)
        return self

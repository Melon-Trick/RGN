"""Pure selection contract for development feedback, not impact analysis.

Composition preserves every requested contract, runs each target/test once and
never weakens a full selection. No build, Git query or policy mutation occurs here.
"""


def automatic_scope(paths):
    # Unknown paths, native changes and fixture changes deliberately fall back to full.
    # Empty worktrees also mean full: they may follow an unvalidated commit.
    categories = set()
    for name in paths:
        if name.endswith(".md"):
            categories.add("docs")
        elif name.startswith("modules/rgn-java/"):
            categories.add("bindings")
        else:
            # This includes selector/guard changes, which cannot certify themselves narrowly.
            return "full"
    return "bindings" if categories == {"bindings"} or categories == {"docs", "bindings"} else (
        "docs" if categories == {"docs"} else "full")


def compose_scopes(policy, requested, paths):
    """Return explicit scope identities and their union; auto must stand alone."""
    # For S requested scopes and T/C target/test entries across them, stable
    # hash-based deduplication takes expected O(S+T+C) time and O(S+Ut+Uc)
    # retained/auxiliary entries (Ut/Uc distinct targets/tests). This assumes
    # ordinary string hashing; character hashing/comparison costs are additional.
    # The policy is borrowed unchanged. Each distinct validation runs once;
    # no requested contract or Java/Python stage is dropped. This avoids repeated
    # invocations, not algorithm work within a validation. Build/test/Gradle
    # execution, Git selection, allocation and reclamation costs are excluded;
    # no wall-time improvement is claimed by this orchestration change.
    names = list(dict.fromkeys(requested or ["auto"]))
    if "auto" in names:
        if len(names) != 1:
            raise ValueError("auto cannot be combined with explicit scopes")
        names = [automatic_scope(paths)]
    unknown = set(names) - policy["scopes"].keys()
    if unknown:
        raise ValueError(f"Unknown scopes: {', '.join(sorted(unknown))}; use --list-scopes")
    selected = [policy["scopes"][name] for name in names]
    full = any(scope["targets"] is None for scope in selected)
    union = {
        key: None if full else list(dict.fromkeys(
            entry for scope in selected for entry in scope[key]))
        for key in ("targets", "tests")
    }
    union.update({key: any(scope[key] for scope in selected) for key in ("java", "python")})
    return names, union


def scope_catalog(policy, query=""):
    """List matching scopes by name/target/test, independent of the working tree."""
    needle = query.casefold()
    return {name: scope for name, scope in sorted(policy["scopes"].items())
            if any(needle in entry.casefold() for entry in
                   [name, *(scope["targets"] or []), *(scope["tests"] or [])])}


def format_catalog(catalog):
    """Human-readable inventory; --plan supplies the complete machine-readable union."""
    lines = ["scope | build targets | CTest contracts | Java | Python"]
    for name, scope in catalog.items():
        counts = ["all" if scope[key] is None else str(len(scope[key]))
                  for key in ("targets", "tests")]
        switches = ["yes" if scope[key] else "-" for key in ("java", "python")]
        lines.append(" | ".join([name, *counts, *switches]))
    return "\n".join(lines)

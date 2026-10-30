"""Keep package-qualified Java type references in import declarations."""

from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
JAVA = ROOT / "modules/rgn-java/src"
LEXEME = re.compile(
    r'(?P<javadoc>/\*\*[\s\S]*?\*/)'
    r'|//[^\n]*|/\*[\s\S]*?\*/'
    r'|"""(?:\\[\s\S]|(?!""")[\s\S])*"""'
    r'|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\''
)
DECLARATION = re.compile(r"\b(?:package|import)\s+(?:static\s+)?[\w.\s*]+;")
QUALIFIED_TYPE = re.compile(r"\b(?:[a-z_]\w*\s*\.\s*){2,}[A-Z]\w*")


def blank(text):
    return re.sub(r"[^\n]", " ", text)


def violations(name, source):
    """Check executable source and Javadoc, preserving diagnostic line numbers.

    Module descriptors necessarily use qualified service/package identities.
    Strings and ordinary comments are data rather than Java type references.
    This lexical guard covers package chains, not Java symbol resolution.
    """
    if Path(name).name == "module-info.java":
        return []
    clean = LEXEME.sub(lambda match: match.group() if match.group("javadoc")
                       else blank(match.group()), source)
    clean = DECLARATION.sub(lambda match: blank(match.group()), clean)
    return [f"{name}:{clean.count(chr(10), 0, match.start()) + 1}: "
            f"import {''.join(match.group().split())} instead of qualifying the type"
            for match in QUALIFIED_TYPE.finditer(clean)]


def audit(root=JAVA):
    failures = []
    for path in sorted(root.rglob("*.java")):
        failures.extend(violations(path.relative_to(root).as_posix(), path.read_text(encoding="utf8")))
    return failures


if __name__ == "__main__":
    failures = audit()
    print("\n".join(failures) if failures else "Java type qualifications confined to imports")
    raise SystemExit(bool(failures))

"""Git evidence inventory: repository-wide or an explicitly declared subset.

Path limits never select tests. The caller must select explicit test scopes and
report the declared subset; this cannot certify unlisted changes. Automatic
selection still inventories the whole repository. Git treats every path literally.
"""
from pathlib import Path, PurePosixPath
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def declared_paths(values, scopes):
    if values is None:
        return None
    if not values:
        raise ValueError("Expected at least one declared path")
    if not scopes or "auto" in scopes:
        raise ValueError("--path requires explicit scopes; auto needs the repository inventory")
    paths = set()
    for value in values:
        path = PurePosixPath(value.replace("\\", "/"))
        if (not path.parts or path.is_absolute() or ".." in path.parts
                or ":" in path.parts[0] or "\0" in value):
            raise ValueError(f"Expected a repository-relative literal path: {value!r}")
        paths.add(path.as_posix())
    return sorted(paths)


def path_arguments(paths):
    if paths == []:
        raise ValueError("An empty path subset must not become a repository inventory")
    return ["--", *[":(top,literal)" + path for path in paths or []]]


def git_read_command(source, *args):
    """Build an inventory/check command without Git's optional index refresh.

    A stat-only difference in even one selected entry can make porcelain diff
    refresh unrelated entries too. Cross-OS stats can then hash U unrelated
    content bytes and rewrite the caller's index. Disable that side effect for
    this command only; real selected changes, deletions and whitespace still
    undergo ordinary Git comparison. No repository/global config is changed.
    O(A) list references for A arguments plus O(P) path-string storage; Git's
    index, comparison, attributes/I/O/allocation/reclamation costs are separate.
    This removes the optional refresh, not the necessary O(R) index read. See
    test/benchmarks/reports/scoped-git-readonly-20261101 for evidence and limits.
    """
    return ["git", "-c", "diff.autoRefreshIndex=false", "-C", str(source), *args]


def diff_command(base, source=ROOT, paths=None):
    return git_read_command(source, "diff", "--check", base, *path_arguments(paths))


def changed_files(base, source=ROOT, paths=None, timeout=None):
    """Preserve deletions, both rename sides and untracked files in the scope.

    For R tracked entries and declared paths covering F files, Git may still read
    its O(R) index and traverse directory metadata; this is not an O(F) total-time
    claim. Literal pathspecs limit expensive content checks to the declared subset,
    rather than hashing unrelated source/evidence blobs after cross-OS stat changes.
    Content-sensitive numstat is required with refresh disabled: name-only can
    otherwise report stat-only differences as changes. With renames disabled,
    each NUL record has two count fields then its literal path; split only those
    first two tabs so path tabs/newlines remain intact. This does not retain
    patches. For C returned changes and B total metadata/path bytes, Python
    materializes O(B) data,
    performs O(C log C) string comparisons and retains O(B+C) storage; string
    comparison cost depends on common-prefix length. Git's own index,
    subprocess/I/O/allocation/reclamation costs are separate. No persistent cache,
    index refresh, retries or weakened test selection. See the scoped-inventory
    report test/benchmarks/reports/scoped-inventory-20261027 for scope and limits.
    """
    def git(*args):
        return subprocess.check_output(git_read_command(source, *args),
                                       timeout=timeout).decode("utf-8").split("\0")

    suffix = path_arguments(paths)
    tracked = [entry.split("\t", 2)[2] for entry in
               git("diff", "--numstat", "--no-renames", "-z", base, *suffix) if entry]
    return sorted(set(filter(None,
        tracked
        + git("ls-files", "--others", "--exclude-standard", "-z", *suffix))))

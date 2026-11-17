"""Compare one machine-readable result from the independent Java and Rust processes."""
import os
import subprocess
import sys


def extract(command, prefix, environment=None):
    run = subprocess.run(command, env=environment, capture_output=True, text=True, timeout=60)
    if run.returncode or "WARNING in native method" in run.stdout + run.stderr:
        raise RuntimeError(run.stdout + run.stderr)
    lines = [line for line in run.stdout.splitlines() if line.startswith(prefix)]
    if len(lines) != 1:
        raise RuntimeError("Expected exactly one parity result: " + run.stdout)
    return lines[0]


def compare(java_command, rust, prefix, library_directory=None):
    java = extract(java_command, prefix)
    rust = rust.resolve()
    environment = dict(os.environ)
    variable = {"win32": "PATH", "darwin": "DYLD_LIBRARY_PATH"}.get(sys.platform, "LD_LIBRARY_PATH")
    runtime = library_directory if library_directory is not None else rust.parent
    environment[variable] = os.pathsep.join(filter(None, (str(runtime), environment.get(variable))))
    native = extract([rust, "--exact", "parity", "--nocapture"], prefix, environment)
    if native != java:
        raise RuntimeError(f"Java/Rust mismatch\n{java}\n{native}")
    print(java)

"""Marker-delimited OpenSSL run for an independent Windows stopwatch observation."""
import json
import argparse
import resource
import subprocess
import time
import sys

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--mode", choices=("openssl", "sleep"), default="openssl")
args = parser.parse_args()
command = (["/usr/bin/openssl", "speed", "-seconds", "3", "-bytes", "16384", "-elapsed", "sha256"]
           if args.mode == "openssl" else [sys.executable, "-c", "import time; time.sleep(3)"])

print("BTS_CLOCK_BEGIN", flush=True)
start = time.perf_counter()
cpu = resource.getrusage(resource.RUSAGE_CHILDREN)
result = subprocess.run(command, capture_output=True, text=True, timeout=30)
elapsed = (time.perf_counter() - start) * 1000
after = resource.getrusage(resource.RUSAGE_CHILDREN)
print("BTS_CLOCK_END", flush=True)
print(json.dumps({"mode": args.mode, "command": command, "linux_elapsed_ms": elapsed,
    "linux_cpu_ms": (after.ru_utime + after.ru_stime - cpu.ru_utime - cpu.ru_stime) * 1000,
    "exit_code": result.returncode, "output": result.stdout + result.stderr}), flush=True)
raise SystemExit(result.returncode)

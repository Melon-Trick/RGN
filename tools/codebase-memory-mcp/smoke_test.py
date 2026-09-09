#!/usr/bin/env python3
"""Check the real MCP transport and indexed BeyondTheStars symbols."""

import argparse
import json
import os
from pathlib import Path
import queue
import subprocess
import threading
import time


ROOT = Path(__file__).resolve().parent
TRACKER = "native/src/motion/trajectory/navigation_trajectory_tracker.cpp"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", required=True, help="Name returned by cli list_projects")
    parser.add_argument("--report", type=Path, default=ROOT / ".cache" / "smoke.json")
    args = parser.parse_args()
    args.report.parent.mkdir(parents=True, exist_ok=True)
    command = (["pwsh.exe", "-NoProfile", "-File", str(ROOT / "run.ps1")]
               if os.name == "nt" else ["bash", str(ROOT / "run.sh")])
    messages = queue.Queue()
    report = {}
    with args.report.with_suffix(".stderr.log").open("w", encoding="utf-8") as errors:
        process = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                   stderr=errors, text=True, encoding="utf-8")

        def read():
            for line in process.stdout:
                messages.put(line)
            messages.put(None)

        threading.Thread(target=read, daemon=True).start()

        def request(method, params):
            identity = len(report) + 1
            payload = {"jsonrpc": "2.0", "id": identity, "method": method, "params": params}
            started = time.monotonic()
            process.stdin.write(json.dumps(payload) + "\n")
            process.stdin.flush()
            deadline = started + 45
            while True:
                line = messages.get(timeout=max(0.001, deadline - time.monotonic()))
                if line is None:
                    raise RuntimeError("MCP server exited before responding")
                response = json.loads(line)
                if response.get("id") != identity:
                    if time.monotonic() >= deadline:
                        raise TimeoutError("MCP response deadline exceeded")
                    continue
                if "error" in response or response.get("result", {}).get("isError"):
                    raise RuntimeError(response)
                report[str(identity)] = {"method": method, "params": params,
                                         "elapsed_ms": (time.monotonic() - started) * 1000,
                                         "result": response["result"]}
                return response["result"]

        def call(name, arguments):
            result = request("tools/call", {"name": name, "arguments": arguments})
            text = "\n".join(item["text"] for item in result["content"] if item["type"] == "text")
            return json.loads(text)

        try:
            request("initialize", {"protocolVersion": "2024-11-05", "capabilities": {},
                                   "clientInfo": {"name": "bts-smoke", "version": "1"}})
            process.stdin.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}) + "\n")
            process.stdin.flush()
            names = {tool["name"] for tool in request("tools/list", {})["tools"]}
            if not {"search_graph", "trace_path", "check_index_coverage"} <= names:
                raise RuntimeError("Required MCP tools are missing")
            found = call("search_graph", {"project": args.project, "file_pattern": TRACKER,
                                           "name_pattern": "^update$", "format": "json"})
            matching = [(group, row) for group in found["groups"] for row in group["rows"]
                        if group["file"] == TRACKER and row[0] == "update"]
            if len(matching) != 1:
                raise RuntimeError("Expected one indexed tracker update implementation")
            group, row = matching[0]
            qualified = group["qn_prefix"] + "." + row[0]
            call("check_index_coverage", {"project": args.project, "paths": [TRACKER]})
            trace = call("trace_path", {"project": args.project, "function_name": qualified,
                                       "direction": "both", "depth": 1, "include_tests": True,
                                       "include_evidence": True, "format": "json"})
            if "retargetCache" not in json.dumps(trace.get("callers", {})):
                raise RuntimeError("The existing retarget regression must appear among callers")
            snippet = call("get_code_snippet", {"project": args.project, "qualified_name": qualified})
            marker = "target_ = targetPosition;"
            if marker not in json.dumps(snippet) or marker not in (ROOT.parents[1] / TRACKER).read_text():
                raise RuntimeError("Indexed snippet does not contain the current tracker fix")
            report["status"] = "passed"
        finally:
            process.stdin.close()
            try:
                process.wait(timeout=15)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
            args.report.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(f"MCP initialization, discovery, symbol search, coverage, call trace and source passed: {args.report}")


if __name__ == "__main__":
    main()

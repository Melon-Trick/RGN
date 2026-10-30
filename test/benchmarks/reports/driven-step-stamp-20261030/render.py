"""Render only the recorded correctness CSV with the existing visualization tool."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

report = Path(__file__).resolve().parent
root = report.parents[3]
with tempfile.TemporaryDirectory(prefix="rgn-driven-stamp-render-") as temporary:
    scratch = Path(temporary)
    output = scratch / "outcomes.png"
    command = ["python3", "-B", str(root / "tools/visualization/render_metric_table.py"),
               str(report / "outcomes.csv"), str(output), "--title",
               "Certificat du pas préparé — contrats ciblés", "--footer",
               "Certificats de destination corrects ; 12 variantes par OS. Source : sorties natives avant/après."]
    environment = dict(os.environ, MPLCONFIGDIR=str(scratch / "mpl"), PYTHONDONTWRITEBYTECODE="1")
    result = subprocess.run(command, env=environment, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (report / "render.log").write_bytes(result.stdout)
    assert result.returncode == 0, result.stdout
    destination = report / "outcomes.png"
    shutil.copyfile(output, destination)
    assert hashlib.sha256(output.read_bytes()).digest() == hashlib.sha256(destination.read_bytes()).digest()
    receipt = {"command": command, "exit": result.returncode, "verified_copy": True,
               "source_csv_sha256": hashlib.sha256((report / "outcomes.csv").read_bytes()).hexdigest(),
               "image_sha256": hashlib.sha256(destination.read_bytes()).hexdigest(),
               "initial_windows_attempts": "System and bundled Python lack matplotlib; no dependency installed; existing WSL matplotlib3.6.3 selected"}
    (report / "render.json").write_text(json.dumps(receipt, indent=2), encoding="utf-8")

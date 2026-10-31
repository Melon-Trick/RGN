"""Join native tracking observations and acknowledged terminal steps by frame."""

import csv
import json


def fields(line):
    return dict(item.split("=", 1) for item in line.split()[1:])


def read_completed(directory):
    journeys = []
    for run in json.loads((directory / "results.json").read_text()):
        if run["returncode"] != 0:
            continue
        name = run["case"]
        text = (directory / (name + ".log")).read_text()
        frames = {}

        def record(index, position, velocity):
            value = {"position": position, "velocity": velocity}
            if index in frames and frames[index] != value:
                raise ValueError(f"Inconsistent acknowledged frame {name}:{index}")
            frames[index] = value

        with (directory / name / "journey.csv").open(newline="") as stream:
            for row in csv.DictReader(stream):
                record(int(row["elapsed"]), [float(row[k]) for k in ("px", "py", "pz")],
                       [float(row[k]) for k in ("vx", "vy", "vz")])
        configuration, destinations, arrivals, terminal, observed = None, [], [], [], []
        for line in text.splitlines():
            if line.startswith("ground_configuration "):
                configuration = fields(line)
            elif line.startswith("ground_attempt_destination "):
                destinations.append([float(v) for v in fields(line)["leaf_endpoint"].split(",")])
            elif line.startswith("ground_journey_terminal_source "):
                row = fields(line)
                record(int(row["elapsed"]), [float(row[k]) for k in ("x", "y", "z")],
                       [float(row[k]) for k in ("vx", "vy", "vz")])
            elif line.startswith("ground_journey_terminal_application "):
                row = fields(line)
                record(int(row["elapsed"]), [float(row[k]) for k in ("x", "y", "z")],
                       [float(row[k]) for k in ("vx", "vy", "vz")])
                terminal.append(row)
            elif line.startswith("ground_journey_observed_arrival "):
                row = fields(line)
                record(int(row["elapsed"]), [float(row[k]) for k in ("x", "y", "z")],
                       [float(row[k]) for k in ("vx", "vy", "vz")])
                observed.append(row)
            elif line.startswith("ground_attempt_arrival "):
                arrivals.append(fields(line))
        count = int(run["metrics"]["updates"])
        if sorted(frames) != list(range(count + 1)) or len(destinations) != 2 or len(arrivals) != 2:
            raise ValueError(f"Incomplete native round-trip observations: {name}")
        if any(row.get("terminal") != "1" and row.get("observed") != "1" for row in arrivals):
            raise ValueError(f"Expected terminal acknowledgements: {name}")
        journeys.append({"run": run, "configuration": configuration,
                         "destinations": destinations, "arrivals": arrivals,
                         "terminal": terminal, "observed": observed,
                         "frames": [frames[i] for i in range(count + 1)]})
    return journeys

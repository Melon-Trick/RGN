"""Plot actual force-host observations and the host beacon; never simulate motion."""
import argparse
import csv
import io
import math
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("traces", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--maximum-input-bytes", type=int, required=True)
    parser.add_argument("--maximum-output-bytes", type=int, required=True)
    parser.add_argument("--strategy", action="append", choices=(
        "flee", "match-velocity", "pursue", "evade", "maintain-range", "maintain-band"))
    parser.add_argument("--distance-band", type=float, nargs=3, metavar=("MIN", "PREFERRED", "MAX"))
    args = parser.parse_args()
    if args.maximum_input_bytes <= 0 or args.maximum_output_bytes <= 0:
        parser.error("byte limits must be positive")
    args.output.mkdir(parents=True, exist_ok=True)
    strategies = args.strategy or ("flee", "match-velocity", "pursue", "evade")
    if len(set(strategies)) != len(strategies):
        parser.error("duplicate strategy")
    if any(strategy.startswith("maintain-") for strategy in strategies):
        if (args.distance_band is None or not all(map(math.isfinite, args.distance_band))
                or not 0 <= args.distance_band[0] <= args.distance_band[1] <= args.distance_band[2]):
            parser.error("relative plots require an explicit ordered finite distance band")
    spent = 0
    for domain in ("ground", "volume"):
        fig = plt.figure(figsize=(15, 3 * len(strategies)), layout="constrained")
        grid = fig.add_gridspec(len(strategies), 3)
        for index, strategy in enumerate(strategies):
            source = args.traces / ("linux-" + domain + "-" + strategy + ".csv")
            if source.stat().st_size > args.maximum_input_bytes:
                raise ValueError("trace input byte limit")
            with source.open(encoding="utf-8", newline="") as handle:
                reader = csv.reader(handle)
                header = next(reader)
                # Field order is owned by trace_format in the native driver.
                # Reject malformed data; no interpolation is a physics proof.
                if len(header) != 16:
                    raise ValueError("trace schema")
                rows = [tuple(map(float, row)) for row in reader]
            if len(rows) < 2 or any(
                len(row) != 16 or not all(map(math.isfinite, row)) for row in rows
            ):
                raise ValueError("trace rows")
            columns = list(zip(*rows))
            phase, time, x, y, z, vx, vy, vz, tx, ty, tz, tvx, tvy, tvz, owner, kind = columns
            if any(b <= a for a, b in zip(time, time[1:])):
                raise ValueError("observation times")
            spatial = fig.add_subplot(
                grid[index, 0], projection="3d" if domain == "volume" else None
            )
            if domain == "volume":
                spatial.plot(x, z, y, color="#176b9c", label="Corps observé")
                spatial.plot(tx, tz, ty, "--", color="#bc6417", label="Balise hôte")
                spatial.scatter(x[-1], z[-1], y[-1], color="#176b9c", s=22)
                spatial.scatter(tx[-1], tz[-1], ty[-1], color="#bc6417", marker="s", s=22)
                spatial.set(xlabel="X", ylabel="Z", zlabel="Y")
            else:
                spatial.plot(x, z, color="#176b9c", label="Corps observé")
                spatial.plot(tx, tz, "--", color="#bc6417", label="Balise hôte")
                spatial.scatter(x[-1], z[-1], color="#176b9c", s=22)
                spatial.scatter(tx[-1], tz[-1], color="#bc6417", marker="s", s=22)
                spatial.set(xlabel="X", ylabel="Z")
                spatial.set_aspect("equal", adjustable="datalim")
            spatial.set_title(strategy)
            spatial.legend(fontsize=8, loc="best")
            speed = [math.hypot(*v) for v in zip(vx, vy, vz)]
            target_speed = [math.hypot(*v) for v in zip(tvx, tvy, tvz)]
            velocity = fig.add_subplot(grid[index, 1])
            velocity.plot(time, speed, color="#176b9c", label="Corps")
            velocity.plot(time, target_speed, "--", color="#bc6417", label="Balise")
            velocity.set(xlabel="Temps physique (s)", ylabel="Vitesse (unités hôte/s)")
            velocity.grid(alpha=.2)
            velocity.legend(fontsize=8)
            distance = [math.dist(a, b) for a, b in zip(zip(x, y, z), zip(tx, ty, tz))]
            gap = fig.add_subplot(grid[index, 2])
            gap.plot(time, distance, color="#395b45")
            if strategy == "maintain-range":
                gap.axhline(args.distance_band[1], color="#775189", linestyle=":", label="Distance visée")
                gap.legend(fontsize=8)
            elif strategy == "maintain-band":
                gap.axhspan(args.distance_band[0], args.distance_band[2], alpha=.15,
                            color="#775189", label="Bande de préférence")
                gap.legend(fontsize=8)
            gap.set(
                xlabel="Temps physique (s)", ylabel="Distance corps–balise (unités hôte)"
            )
            gap.grid(alpha=.2)
        fig.suptitle(
            "RGN — réalisation " + domain + " des préférences sélectionnées\n"
            "Forces réellement intégrées · balise cinématique sans corps ni collision · "
            "aucune garantie de capture/évitement",
            fontsize=12,
        )
        for extension in ("png", "svg"):
            target = args.output / (domain + "." + extension)
            buffer = io.BytesIO()
            fig.savefig(buffer, format=extension, dpi=120)
            data = buffer.getvalue()
            spent += len(data)
            if spent > args.maximum_output_bytes:
                raise ValueError("aggregate figure byte limit")
            with target.open("xb") as handle:
                handle.write(data)
        plt.close(fig)
    print("Rendered Ground/Volume observed traces:", spent, "bytes")


if __name__ == "__main__":
    main()

"""Deterministic, editable Navigation Studio scenes; no substitute simulator."""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
from pathlib import Path


def plane(x0, y0, x1, y1, z=0):
    return [
        [[x0, y0, z], [x1, y0, z], [x1, y1, z]],
        [[x0, y0, z], [x1, y1, z], [x0, y1, z]],
    ]


def block(name, position, size, kind=0, yaw=0, traversal=0, entry=None, exit=None):
    x, y, z = position
    sx, sy, sz = size
    c, s = math.cos(yaw), math.sin(yaw)
    return {
        "name": name,
        "kind": kind,
        "enabled": True,
        "segments": 12,
        "transform": [
            sx * c,
            sx * s,
            0,
            0,
            -sy * s,
            sy * c,
            0,
            0,
            0,
            0,
            sz,
            0,
            x,
            y,
            z,
            1,
        ],
        "traversal": traversal,
        "traversal_entry": entry or [0, -3, 0],
        "traversal_exit": exit or [0, 3, 1],
    }


def actor(start, goal, name="Explorateur", flying=False, **capabilities):
    return {
        "name": name,
        "start": start,
        "goal": goal,
        "enabled": True,
        "body": 0,
        "query": {"search": {"algorithm": 0 if flying else 2}},
        "profile": {
            "radius": 0.3,
            "height": 0.6 if flying else 1.8,
            "maximumSpeed": 3,
            "maximumAcceleration": 8,
            "maximumDeceleration": 12,
            "maximumJerk": 64,
            "maximumTurnRateRadians": math.pi,
            "moveOnlyInFacingDirection": False,
        },
        "capabilities": {
            "walk": not flying,
            "jump": False,
            "drop": False,
            "climb": False,
            "ladder": False,
            "customLimits": False,
        }
        | capabilities,
    }


def scene(name, ground=True, triangles=None):
    return {
        "editor_schema": 2,
        "name": name,
        "ground_mode": ground,
        "voxel_size": 0.5,
        "triangles": triangles if triangles is not None else plane(-24, -24, 24, 24),
        "objects": [],
        "actors": [],
        "bounds": [[-26, -26, -3], [26, 26, 32]],
        "ground": {
            "cellSize": 0.25,
            "cellHeight": 0.1,
            "agentRadius": 0.3,
            "agentHeight": 1.8,
            "minimumRegionSize": 2,
            "maximumClimb": 0.4,
            "maximumStraightPathPoints": 4096,
            "maximumGeneratedLinks": 0,
            "maximumJumpDistance": 4,
            "maximumJumpRise": 2,
            "maximumFallDistance": 4,
        },
        "selected_actor_only": True,
    }


def maps():
    result = []

    def add(key, data, tags):
        result.append({"id": key, "scene": data, "tags": tags})

    d = scene("Entrepot - allees en chicane")
    for y in (-14, -6, 2, 10):
        for x in (-15, -5, 5, 15):
            if (x + y) % 3:
                d["objects"].append(block("Rayonnage", (x, y, 0), (4, 5, 4)))
    d["actors"] = [actor([-20, -20, 0], [20, 20, 0])]
    add("warehouse-chicanes", d, ["ground", "narrow", "obstacles"])

    d = scene(
        "Canyon - corniche au-dessus du vide",
        triangles=plane(-22, -22, -12, 8)
        + plane(-22, 4, 18, 12)
        + plane(12, 4, 22, 22),
    )
    d["objects"] = [
        block("Rocher", (-18, -4, 0), (3, 3, 4), 6),
        block("Rocher", (3, 9, 0), (4, 2, 3), 6),
    ]
    d["actors"] = [actor([-17, -18, 0], [17, 18, 0])]
    add("canyon-ledge", d, ["ground", "void", "corners"])

    d = scene("Ville - carrefours et places")
    for x, y, sx, sy in [
        (-14, -12, 10, 12),
        (2, -14, 8, 9),
        (15, -11, 7, 14),
        (-12, 6, 14, 10),
        (7, 7, 12, 12),
        (18, 18, 5, 6),
    ]:
        d["objects"].append(block("Immeuble", (x, y, 0), (sx, sy, 8)))
    d["actors"] = [actor([-22, -22, 0], [20, 22, 0])]
    add("city-blocks", d, ["ground", "maze"])

    d = scene("Serpentin - cinq murs alternes")
    for i, x in enumerate((-16, -8, 0, 8, 16)):
        d["objects"].append(
            block("Mur alterne", (x, (-1 if i % 2 else 1) * 5, 0), (1, 32, 4))
        )
    d["actors"] = [actor([-22, -20, 0], [22, 20, 0])]
    add("serpentine-walls", d, ["ground", "long", "turns"])

    d = scene("Slalom - portes et piliers")
    for i, y in enumerate((-16, -8, 0, 8, 16)):
        gap = (-1 if i % 2 else 1) * 6
        for x0, x1 in [(-24, gap - 1.1), (gap + 1.1, 24)]:
            d["objects"].append(block("Porte", ((x0 + x1) / 2, y, 0), (x1 - x0, 1, 4)))
    d["actors"] = [actor([6, -21, 0], [6, 21, 0])]
    add("slalom-gates", d, ["ground", "narrow", "turns"])

    d = scene("Viaduc - passage sous le tablier")
    d["objects"] = [
        block("Tablier", (0, 0, 3.3), (38, 8, 1)),
        block("Pile", (-13, 0, 0), (3, 5, 3.3)),
        block("Pile", (13, 0, 0), (3, 5, 3.3)),
        block("Ilot", (0, -9, 0), (5, 4, 3)),
    ]
    d["actors"] = [actor([-5, -20, 0], [8, 20, 0])]
    add("under-viaduct", d, ["ground", "headroom", "layers"])

    d = scene("Escaliers - terrasse superieure")
    d["objects"] = [
        block("Escalier", (0, -6, 0), (6, 18, 3.6), 4),
        block("Terrasse", (0, 9, 0), (14, 12, 3.6)),
        block("Abri", (-5, 11, 3.6), (3, 4, 3)),
    ]
    d["actors"] = [actor([0, -19, 0], [3, 12, 3.6])]
    add("stair-terrace", d, ["ground", "steps", "elevation"])

    d = scene("Rampe - passerelle surelevee")
    d["objects"] = [
        block("Rampe", (0, -8, 0), (6, 18, 4), 3),
        block("Passerelle", (0, 9, 3.4), (6, 16, 0.6), 7),
        block("Tour", (4, 5, 0), (3, 3, 8), 6),
    ]
    d["actors"] = [actor([0, -21, 0], [0, 14, 4])]
    add("ramp-catwalk", d, ["ground", "ramp", "void"])

    for key, name, ranges, tags in [
        (
            "jump-ravine",
            "Ravin - saut entre deux rives",
            [(-22, -1, 0), (1, 22, 0)],
            ["jump", "void"],
        ),
        (
            "parkour-islands",
            "Parkour - quatre plateformes",
            [(-22, -12, 0), (-10, -2, 0.5), (0, 8, 1), (10, 22, 0.5)],
            ["jump", "parkour", "void"],
        ),
        (
            "jump-drop-sequence",
            "Parkour - monter puis descendre",
            [(-22, -10, 0), (-8, 0, 1), (2, 10, 0), (12, 22, 1)],
            ["jump", "drop", "parkour"],
        ),
        (
            "fall-terraces",
            "Falaises - terrasses descendantes",
            [(-22, -9, 3), (-7, 6, 1.5), (8, 22, 0)],
            ["drop", "void"],
        ),
    ]:
        geometry = []
        for x0, x1, z in ranges:
            geometry += plane(x0, -6, x1, 6, z)
        d = scene(name, triangles=geometry)
        d["ground"]["maximumGeneratedLinks"] = 256
        d["actors"] = [
            actor(
                [-19, 0, ranges[0][2]],
                [19, 0, ranges[-1][2]],
                jump=key != "fall-terraces",
                drop=True,
            )
        ]
        if key == "fall-terraces":
            d["actors"][0]["capabilities"]["jumpSpeed"] = 8
        for x0, x1, z in ranges:
            d["objects"].append(block("Repere", (x0 + 2, 4, z), (1, 1, 2), 6))
        add(key, d, ["ground"] + tags)

    for kind, key, name in [
        (2, "ladder-loading-dock", "Dock - echelle et plateforme"),
        (1, "climb-lookout", "Belvedere - escalade"),
    ]:
        d = scene(name)
        d["objects"] = [
            block("Plateforme", (0, 3, 0), (8, 5, 4)),
            block(
                "Acces",
                (0, 0.35, 0),
                (1, 0.3, 4),
                5,
                traversal=kind,
                entry=[0, -4, 0],
                exit=[0, 4, 1],
            ),
            block("Conteneur", (-8, -8, 0), (5, 7, 4)),
            block("Auvent", (3, 4, 6.5), (2, 2, 0.3)),
        ]
        d["actors"] = [
            actor(
                [0, -10, 0],
                [0, 4, 4],
                ladder=kind == 2,
                climb=kind == 1,
                climbHeight=4.5,
            )
        ]
        add(key, d, ["ground", "ladder" if kind == 2 else "climb", "elevation"])

    d = scene("Place - croisements multiples")
    d["objects"] = [
        block("Ilot", (-15, -15, 0), (5, 5, 3)),
        block("Ilot", (15, 15, 0), (5, 5, 3)),
    ]
    d["actors"] = [
        actor([-18, -3, 0], [18, 2, 0], "Est"),
        actor([18, 5, 0], [-18, -1, 0], "Ouest"),
        actor([2, -18, 0], [-3, 18, 0], "Nord"),
        actor([-6, 18, 0], [4, -18, 0], "Sud"),
    ]
    add("avoidance-crossroads", d, ["ground", "avoidance", "crossing"])

    d = scene("Convoi - passage unique")
    d["objects"] = [
        block("Mur gauche", (-13, 0, 0), (22, 2, 5)),
        block("Mur droit", (13, 0, 0), (22, 2, 5)),
    ]
    d["actors"] = [
        actor(
            [(-1) ** i * 0.5, -20 + 3 * i, 0],
            [(-1) ** i * 2, 16 + 2 * i, 0],
            f"Convoi {i + 1}",
        )
        for i in range(4)
    ]
    add("avoidance-convoy", d, ["ground", "avoidance", "bottleneck"])

    d = scene("Hall - flux opposes decales")
    d["objects"] = [
        block("Mur", (-7, 0, 0), (1, 42, 4)),
        block("Mur", (7, 0, 0), (1, 42, 4)),
        block("Colonne", (1, 2, 0), (2, 2, 4), 6),
    ]
    d["actors"] = [
        actor([-3, -19, 0], [-2, 19, 0], "Aller"),
        actor([3, 17, 0], [2, -17, 0], "Retour"),
        actor([-3, -12, 0], [-2, 22, 0], "Suiveur"),
    ]
    add("avoidance-opposed-hall", d, ["ground", "avoidance", "opposed"])

    d = scene("Patrouilles - deux boucles croisees")
    d["objects"] = [
        block("Jardin", (0, 0, 0), (6, 6, 1)),
        block("Kiosque", (12, 12, 0), (4, 4, 4)),
    ]
    d["actors"] = [
        actor([-12, -10, 0], [12, 8, 0], "Patrouille A"),
        actor([14, -8, 0], [-12, 12, 0], "Patrouille B"),
    ]
    for a, points in zip(
        d["actors"],
        [
            [[-12, 10, 0], [10, 10, 0], [10, -10, 0]],
            [[14, 14, 0], [-14, 14, 0], [-14, -8, 0]],
        ],
    ):
        a["behavior"] = {
            "kind": 3,
            "points": points,
            "center": [0, 0, 0],
            "radius": 5,
            "pause_seconds": 0,
            "samples": 12,
            "cycles": 1,
            "clockwise": False,
        }
    add("avoidance-patrols", d, ["ground", "avoidance", "loops"])

    d = scene("Espace - champ d'asteroides", False)
    for i in range(28):
        d["objects"].append(
            block(
                "Asteroide",
                (-19 + (i * 13) % 38, -18 + (i * 17) % 37, 2 + (i * 7) % 22),
                (2 + i % 3, 2 + i % 4, 2 + i % 5),
                6,
                yaw=i * 0.37,
            )
        )
    d["actors"] = [actor([-22, -22, 4], [22, 22, 26], flying=True)]
    add("flight-asteroids", d, ["flight", "space", "obstacles"])

    d = scene("Vol - trois anneaux decales", False)
    for y, cx, cz in [(-12, -5, 8), (0, 6, 16), (12, -4, 23)]:
        for x0, z0, sx, sz in [
            (cx - 7, cz - 5, 2, 12),
            (cx + 7, cz - 5, 2, 12),
            (cx, cz - 5, 12, 2),
            (cx, cz + 5, 12, 2),
        ]:
            d["objects"].append(block("Anneau", (x0, y, z0), (sx, 2, sz)))
    d["actors"] = [actor([-5, -22, 8], [-4, 22, 25], flying=True)]
    add("flight-offset-rings", d, ["flight", "narrow", "elevation"])

    d = scene("Vol - puits et sortie laterale", False)
    for x, y, sx, sy in [(-5, 0, 2, 14), (5, 0, 2, 14), (0, -6, 8, 2), (0, 6, 8, 2)]:
        d["objects"].append(block("Paroi", (x, y, 0), (sx, sy, 20)))
    d["objects"].append(block("Deflecteur", (0, 0, 12), (3, 3, 2)))
    d["actors"] = [actor([0, 0, 3], [18, 15, 25], flying=True)]
    add("flight-shaft", d, ["flight", "vertical", "turns"])

    d = scene("Station - trois ponts et ouvertures", False)
    for z, gap in [(7, -12), (15, 12), (23, -8)]:
        for x0, x1 in [(-24, gap - 3), (gap + 3, 24)]:
            d["objects"].append(block("Pont", ((x0 + x1) / 2, 0, z), (x1 - x0, 44, 1)))
    d["actors"] = [actor([0, -15, 3], [0, 15, 28], flying=True)]
    add("flight-station-decks", d, ["flight", "layers", "openings"])

    d = scene("Espace - essaim en croisement 3D", False)
    d["objects"] = [
        block("Satellite", (0, 0, 10), (4, 6, 8)),
        block("Antenne", (0, 0, 18), (1, 1, 8), 6),
    ]
    d["actors"] = [
        actor(
            [-20, -14 + i * 5, 4 + i * 3],
            [20, 14 - i * 4, 25 - i * 2],
            f"Drone {i + 1}",
            flying=True,
        )
        for i in range(6)
    ]
    d["actors"] += [
        actor(
            [20, -10 + i * 7, 8 + i * 5],
            [-20, 10 - i * 6, 20 - i * 4],
            f"Retour {i + 1}",
            flying=True,
        )
        for i in range(3)
    ]
    add("flight-swarm", d, ["flight", "avoidance", "space"])

    d = scene("Vol - spirale autour du reacteur", False)
    d["objects"] = [
        block("Reacteur", (0, 0, 0), (6, 6, 26), 6),
        block("Passerelle", (0, 0, 13), (22, 2, 1)),
    ]
    a = actor([12, 0, 4], [12, 0, 26], flying=True)
    points = [
        [12 * math.cos(i * math.pi / 3), 12 * math.sin(i * math.pi / 3), 4 + 1.8 * i]
        for i in range(1, 13)
    ]
    a["behavior"] = {
        "kind": 2,
        "points": points,
        "center": [0, 0, 0],
        "radius": 12,
        "pause_seconds": 0,
        "samples": 12,
        "cycles": 1,
        "clockwise": False,
    }
    d["actors"] = [a]
    add("flight-reactor-spiral", d, ["flight", "patrol", "vertical"])
    assert len(result) == 24 and len({item["id"] for item in result}) == 24
    return result


def native_values(value):
    # Scene geometry and movement policies are native float32 values. Canonicalize
    # authoring data at that boundary so host libm's last double bit cannot change
    # the manifest of an otherwise identical scene. Never round observed reports.
    if isinstance(value, float):
        return struct.unpack("<f", struct.pack("<f", value))[0]
    if isinstance(value, list):
        return [native_values(item) for item in value]
    if isinstance(value, dict):
        return {key: native_values(item) for key, item in value.items()}
    return value


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "examples" / "campaign",
    )
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    manifest = []
    for item in maps():
        payload = (
            json.dumps(native_values(item["scene"]), indent=2, ensure_ascii=False)
            + "\n"
        ).encode()
        path = args.output / (item["id"] + ".json")
        path.write_bytes(payload)
        manifest.append(
            {
                "id": item["id"],
                "file": path.name,
                "sha256": hashlib.sha256(payload).hexdigest(),
                "tags": item["tags"],
                "expected": "succeeded",
                "maximum_steps": 18000,
            }
        )
    (args.output / "manifest.json").write_text(
        json.dumps({"schema": 1, "maps": manifest}, indent=2) + "\n"
    )
    print(f"{len(manifest)} editable scenes: {args.output}")


if __name__ == "__main__":
    main()

# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Run the pinned player probe in a disposable Linux Xvfb display and loopback world."""
import argparse
from collections import deque
from contextlib import contextmanager, suppress
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import signal
import socket
import subprocess
from tempfile import TemporaryDirectory
from threading import Event, Thread
import time
from uuid import UUID

from client_runtime import BlobCache, CLIENT_MAIN, client_runtime
from run import (BUILD, CLIENT_BUILD, FABRIC_API, PAPER_BYTES, PAPER_NAME, PAPER_SHA256, PROPERTIES,
                 SOURCE, artifact_paths, build_connected_client, compile_probe, digest,
                 fabric_artifact, fixture_lock, java_environment, runtime_manifest, verify_runtime)


PREFIX = re.compile(r"\[\d{2}:\d{2}:\d{2} (INFO|WARN|ERROR)\]: \[RGNGroundProbe\] (RGN_PLAYER_.*)")
PASS = re.compile(r"RGN_PLAYER_PASS (FORWARD|LATERAL|DIAGONAL|STOP|REVOKE) samples=\d+ dx=\S+ dz=\S+"
                  r" Kinematics\[pairs=\d+, samePaperTick=\d+, movingWithinTick=\d+, groundDisagreements=\d+,"
                  r" peakPaperError=\S+, peakClientError=\S+, peakTickEndShift=\S+, estimates=\d+,"
                  r" ambiguousEstimates=\d+, outsideEstimateBound=0, peakEstimateError=\S+, peakEstimateBound=\S+\]")
READY = re.compile(r'\[\d{2}:\d{2}:\d{2} INFO\]: Done \([^()]+\)! For help, type "help"')
EXPECTED = ("FORWARD", "LATERAL", "DIAGONAL", "STOP", "REVOKE", "DONE")
NATIVE_EXPECTED = ("NATIVE_PHASE", "DONE")
NATIVE_PASS = re.compile(r"RGN_PLAYER_NATIVE_PHASE work=\d+ dx=\S+ vx=\S+ brakeDx=\S+ quiet=\d+")
BLOCKED_PASS = re.compile(r"RGN_PLAYER_NATIVE_BLOCKED clientTicks=\d+ serverTicks=\d+")
LOST_PASS = re.compile(r"RGN_PLAYER_NATIVE_LOST sequence=\d+ dx=\S+ quiet=\d+")
JUMP_PASS = re.compile(r"RGN_PLAYER_JUMP lookTicks=\d+ airTicks=\d+ rise=\S+ dx=\S+ quiet=\d+"
                       r" predictedTicks=\d+ positionError=\S+ velocityError=\S+")
NATIVE_JUMP_PASS = re.compile(JUMP_PASS.pattern.replace("PLAYER_JUMP", "PLAYER_NATIVE_JUMP")
                              + r" deferredTicks=\d+ work=\d+")
JUMP_BLOCKED_PASS = re.compile(r"RGN_PLAYER_NATIVE_JUMP_BLOCKED clientTicks=\d+ serverTicks=\d+")
GAP_PASS = re.compile(NATIVE_JUMP_PASS.pattern.replace("NATIVE_JUMP", "NATIVE_GAP")
                      + r" departure=([1-9]\d*) reception=([1-9]\d*)")
GAP_BLOCKED_PASS = re.compile(r"RGN_PLAYER_NATIVE_GAP_BLOCKED reason=(collision|unreachable)"
                              r" clientTicks=\d+ serverTicks=\d+")
HEIGHT_PASS = re.compile(GAP_PASS.pattern.replace("NATIVE_GAP", "NATIVE_HEIGHT") + r" dy=(-?1\.0)")
HEIGHT_BLOCKED_PASS = re.compile(r"RGN_PLAYER_NATIVE_HEIGHT_BLOCKED clientTicks=\d+ serverTicks=\d+")
FLIGHT_PASS = re.compile(r"RGN_PLAYER_FLIGHT_(ASCEND|DESCEND|COMPOSE|NEUTRAL|REVOKE) samples=\d+"
                         r" clientTicks=\d+ serverTicks=\d+"
                         r" dx=\S+ dy=\S+ dz=\S+ FlightKinematics\[paired=\d+, moving=\d+, coalesced=\d+,"
                         r" unmatched=\d+, peakPositionError=\S+, peakStep=\S+, peakVerticalStep=\S+, peakStepChange=\S+,"
                         r" peakClientSpeed=\S+, peakPaperSpeed=\S+, peakClientVelocityChange=[^\s\]]+\]"
                         r"( quiet=\d+)?")
FLIGHT_REFUSED = re.compile(r"RGN_PLAYER_FLIGHT_REFUSED reason=(mode|stale|collision|missing|sealed|slab)"
                            r" clientTicks=\d+ serverTicks=\d+")
NATIVE_FLIGHT_PASS = re.compile(r"RGN_PLAYER_NATIVE_FLIGHT ticks=\d+ dx=\S+ dy=\S+"
                                r" positionError=\S+ velocityError=\S+ deferredTicks=\d+ work=\d+ quiet=\d+")
NATIVE_FLIGHT_LOST = re.compile(r"RGN_PLAYER_NATIVE_FLIGHT_LOST sequence=\d+ compared=\d+ quiet=\d+")
NATIVE_ROUTE_PASS = re.compile(NATIVE_FLIGHT_PASS.pattern.replace("NATIVE_FLIGHT",
                               r"NATIVE_ROUTE phases=(1|3) rise=\S+"))
NATIVE_ROUTE_LOST = re.compile(NATIVE_FLIGHT_LOST.pattern.replace("NATIVE_FLIGHT", "NATIVE_ROUTE"))
SLAB_FLIGHT_PASS = re.compile(NATIVE_FLIGHT_PASS.pattern.replace("NATIVE_FLIGHT", "SLAB_FLIGHT"))
STEP_PASS = re.compile(r"RGN_PLAYER_NATIVE_STEP surface=(SLAB|STAIR) rise=(\d+\.\d+) limit=(\d+\.\d+)"
                       r" compared=([1-9]\d*) deferred=\d+ quiet=([1-9]\d*) work=([1-9]\d*)")
STEP_REFUSED = re.compile(r"RGN_PLAYER_NATIVE_STEP_BLOCKED status=(COLLISION|REFUSED)"
                          r" clientTicks=[1-9]\d* serverTicks=[1-9]\d*")
STEP_CASES = {"step-slab": ("STEP_SLAB", "DONE"), "step-stair": ("STEP_STAIR", "DONE"),
              "step-ceiling": ("STEP_COLLISION", "DONE"), "step-limited": ("STEP_REFUSED", "DONE"),
              "step-profile-low": ("STEP_PROFILE_READY", "DONE"),
              "step-profile-tall": ("STEP_PROFILE_COLLISION", "DONE"),
              "step-profile-changed": ("STEP_PROFILE_BODY_CHANGED", "DONE")}
STEP_PROFILE = r" width=(\d+\.\d+) height=(\d+\.\d+) clearance=([1-9]\d*)"
STEP_PROFILE_READY = re.compile(r"RGN_PLAYER_STEP_PROFILE_READY" + STEP_PROFILE
                                + r" rise=(\d+\.\d+) limit=(\d+\.\d+) compared=[1-9]\d*"
                                  r" deferred=\d+ quiet=[1-9]\d* work=[1-9]\d*")
STEP_PROFILE_BLOCKED = re.compile(r"RGN_PLAYER_STEP_PROFILE_BLOCKED reason=(COLLISION|BODY_CHANGED)" + STEP_PROFILE
                                  + r"(?: preparedHeight=(\d+\.\d+))? clientTicks=[1-9]\d* serverTicks=[1-9]\d*")
MODE_ROUND_TRIP = re.compile(r"RGN_PLAYER_MODE_ROUND_TRIP takeoffTicks=[1-9]\d* rise=(\d+\.\d+)"
                             r" cruise=(\d+\.\d+) landingTicks=[1-9]\d* work=[1-9]\d* quiet=[1-9]\d*")
MODE_BLOCKED = re.compile(r"RGN_PLAYER_MODE_BLOCKED reason=(COLLISION|NO_CAPABILITY)"
                          r" clientTicks=[1-9]\d* serverTicks=[1-9]\d*")
MODE_LOST = re.compile(r"RGN_PLAYER_MODE_LOST sequence=[1-9]\d* quiet=[1-9]\d*")
MODE_CASES = {"mode-round-trip": ("MODE_ROUND_TRIP", "DONE"), "mode-ceiling": ("MODE_COLLISION", "DONE"),
              "mode-no-capability": ("MODE_NO_CAPABILITY", "DONE"), "mode-lost": ("MODE_LOST", "DONE")}
NATIVE_FLIGHT_CASES = {"flight-native": "native", "flight-blocked": "blocked",
                       "flight-missing": "missing", "flight-lost": "lost",
                       "slab-pass": "slab-pass", "slab-hit": "slab-hit"}
FLIGHT_ROUTE_CASES = {"route-direct": "direct-route", "route-detour": "detour", "route-sealed": "sealed-route",
                      "route-missing": "missing-route", "route-lost": "lost-route"}
HEIGHT_CASES = ("higher", "lower", "higher-blocked")
SCENARIOS = {"transport": EXPECTED, "phase": NATIVE_EXPECTED,
             "blocked": ("NATIVE_BLOCKED", "DONE"), "lost": ("NATIVE_LOST", "DONE"),
             "jump": ("JUMP", "DONE"), "jump-native": ("NATIVE_JUMP", "DONE"),
             "jump-blocked": ("NATIVE_JUMP_BLOCKED", "DONE"),
             "gap": ("NATIVE_GAP", "DONE"), "gap-blocked": ("GAP_COLLISION", "DONE"),
             "gap-unreachable": ("GAP_UNREACHABLE", "DONE"),
             "higher": ("HIGHER", "DONE"), "lower": ("LOWER", "DONE"),
             "higher-blocked": ("HEIGHT_BLOCKED", "DONE"),
             "flight": ("FLIGHT_ASCEND", "FLIGHT_DESCEND", "FLIGHT_COMPOSE", "FLIGHT_NEUTRAL",
                        "FLIGHT_REVOKE", "FLIGHT_STALE", "DONE"),
             "flight-mode": ("FLIGHT_MODE", "DONE"),
             "flight-native": ("NATIVE_FLIGHT", "DONE"),
             "flight-blocked": ("FLIGHT_COLLISION", "DONE"),
             "flight-missing": ("FLIGHT_MISSING", "DONE"),
             "flight-lost": ("NATIVE_FLIGHT_LOST", "DONE"),
             "route-direct": ("ROUTE_1", "DONE"), "route-detour": ("ROUTE_3", "DONE"),
             "route-sealed": ("FLIGHT_SEALED", "DONE"), "route-missing": ("FLIGHT_MISSING", "DONE"),
             "route-lost": ("NATIVE_ROUTE_LOST", "DONE"),
             "slab-pass": ("SLAB_FLIGHT", "DONE"), "slab-hit": ("FLIGHT_SLAB", "DONE"),
             **MODE_CASES, **STEP_CASES}
TAIL_LINES = 70


class Output:
    def __init__(self, process, paper):
        self.tail = deque(maxlen=TAIL_LINES)
        self.events = deque(maxlen=max(map(len, SCENARIOS.values())) + 1)
        self.ready = Event()
        self.channels = False
        self.reader = Thread(target=self.read, args=(process.stdout, paper), daemon=True)
        self.reader.start()

    def read(self, pipe, paper):
        for line in pipe:
            line = line.rstrip()
            self.tail.append(line[-2048:])
            if not paper:
                continue
            if self.channels and READY.fullmatch(line):
                self.ready.set()
            entry = PREFIX.fullmatch(line)
            if not entry:
                continue
            level, message = entry.groups()
            if level == "INFO" and message == "RGN_PLAYER_CHANNELS_READY":
                self.channels = True
                continue
            if level == "INFO" and message == "RGN_PLAYER_DONE":
                self.events.append("DONE")
            elif level == "INFO" and NATIVE_PASS.fullmatch(message):
                self.events.append("NATIVE_PHASE")
            elif level == "INFO" and BLOCKED_PASS.fullmatch(message):
                self.events.append("NATIVE_BLOCKED")
            elif level == "INFO" and LOST_PASS.fullmatch(message):
                self.events.append("NATIVE_LOST")
            elif level == "INFO" and JUMP_PASS.fullmatch(message):
                self.events.append("JUMP")
            elif level == "INFO" and NATIVE_JUMP_PASS.fullmatch(message):
                self.events.append("NATIVE_JUMP")
            elif level == "INFO" and JUMP_BLOCKED_PASS.fullmatch(message):
                self.events.append("NATIVE_JUMP_BLOCKED")
            elif level == "INFO" and (gap := GAP_PASS.fullmatch(message)) and gap[1] != gap[2]:
                self.events.append("NATIVE_GAP")
            elif level == "INFO" and (refusal := GAP_BLOCKED_PASS.fullmatch(message)):
                self.events.append("GAP_" + refusal[1].upper())
            elif level == "INFO" and (height := HEIGHT_PASS.fullmatch(message)) and height[1] != height[2]:
                self.events.append("LOWER" if height[3].startswith("-") else "HIGHER")
            elif level == "INFO" and HEIGHT_BLOCKED_PASS.fullmatch(message):
                self.events.append("HEIGHT_BLOCKED")
            elif level == "INFO" and (flight := FLIGHT_PASS.fullmatch(message)) and (
                    (flight[1] == "REVOKE") == (flight[2] is not None)):
                self.events.append("FLIGHT_" + flight[1])
            elif level == "INFO" and (refusal := FLIGHT_REFUSED.fullmatch(message)):
                self.events.append("FLIGHT_" + refusal[1].upper())
            elif level == "INFO" and NATIVE_FLIGHT_PASS.fullmatch(message):
                self.events.append("NATIVE_FLIGHT")
            elif level == "INFO" and NATIVE_FLIGHT_LOST.fullmatch(message):
                self.events.append("NATIVE_FLIGHT_LOST")
            elif level == "INFO" and (route := NATIVE_ROUTE_PASS.fullmatch(message)):
                self.events.append("ROUTE_" + route[1])
            elif level == "INFO" and NATIVE_ROUTE_LOST.fullmatch(message):
                self.events.append("NATIVE_ROUTE_LOST")
            elif level == "INFO" and SLAB_FLIGHT_PASS.fullmatch(message):
                self.events.append("SLAB_FLIGHT")
            elif level == "INFO" and (step := STEP_PASS.fullmatch(message)) and 0 < float(step[2]) <= float(step[3]):
                self.events.append("STEP_" + step[1])
            elif level == "INFO" and (step := STEP_REFUSED.fullmatch(message)):
                self.events.append("STEP_" + step[1])
            elif level == "INFO" and (profile := STEP_PROFILE_READY.fullmatch(message)) and (
                    float(profile[1]) > 0 and 0 < float(profile[4]) <= float(profile[5])
                    and 0 < float(profile[2]) <= int(profile[3]) - float(profile[4])):
                self.events.append("STEP_PROFILE_READY")
            elif level == "INFO" and (profile := STEP_PROFILE_BLOCKED.fullmatch(message)) and (
                    float(profile[2]) > 0 and 0 < float(profile[3]) < int(profile[4])
                    and (profile[5] is None if profile[1] == "COLLISION"
                         else profile[5] is not None and 0 < float(profile[5]) < float(profile[3]))):
                self.events.append("STEP_PROFILE_" + profile[1])
            elif level == "INFO" and (mode := MODE_ROUND_TRIP.fullmatch(message)) and (
                    float(mode[1]) > 0 and float(mode[2]) > 0):
                self.events.append("MODE_ROUND_TRIP")
            elif level == "INFO" and (blocked := MODE_BLOCKED.fullmatch(message)):
                self.events.append("MODE_" + blocked[1])
            elif level == "INFO" and MODE_LOST.fullmatch(message):
                self.events.append("MODE_LOST")
            elif level == "INFO" and (passed := PASS.fullmatch(message)):
                self.events.append(passed[1])
            else:
                self.events.append("UNRESOLVED")
            print(line, flush=True)


@contextmanager
def started(command, cwd, *, paper=False):
    environment = java_environment()
    environment["TMPDIR"] = str(cwd)
    if not paper:
        environment["LIBGL_ALWAYS_SOFTWARE"] = "1"
    with subprocess.Popen(command, cwd=cwd, env=environment, stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                          encoding="utf-8", errors="replace", start_new_session=True) as process:
        output = Output(process, paper)
        try:
            yield process, output
        finally:
            if process.poll() is None:
                with suppress(ProcessLookupError):
                    os.killpg(process.pid, signal.SIGTERM)
                try:
                    process.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    with suppress(ProcessLookupError):
                        os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
            output.reader.join(timeout=5)


def listening_port():
    with socket.socket() as candidate:
        candidate.bind(("127.0.0.1", 0))
        return candidate.getsockname()[1]


def check_scratch(root, limit):
    used = 0
    for parent, _, files in os.walk(root):
        for file in files:
            path = Path(parent) / file
            try:
                if not path.is_symlink():
                    used += path.stat().st_size
            except FileNotFoundError:
                continue  # The game may rotate or replace an output while we inspect it.
            if used > limit:
                raise RuntimeError("Connected probe exceeded its temporary disk limit")
    if shutil.disk_usage(root).free < 16 * 1024 * 1024:
        raise RuntimeError("Insufficient free space for the connected probe")


def server_command(java, paper, runtime, server, plugin, native, port, settings, scenario):
    eula = BUILD / "server/eula.txt"
    if eula.resolve() != eula or not eula.is_file() or "eula=true" not in eula.read_text().splitlines():
        raise RuntimeError(f"Explicit acceptance required in {eula}")
    server.mkdir()
    (server / "eula.txt").write_bytes(eula.read_bytes())
    properties = PROPERTIES.replace("server-port=0", f"server-port={port}")
    properties += "online-mode=false\nmax-players=1\nallow-nether=false\ndifficulty=peaceful\n"
    (server / "server.properties").write_text(properties, encoding="ascii")
    plugins = server / "plugins"
    plugins.mkdir()
    shutil.copyfile(plugin, plugins / plugin.name)
    native_args = ["--enable-native-access=ALL-UNNAMED", f"-Drgn.minecraft.native={native}",
                   *(f"-Drgn.minecraft.player.{key}={value}" for key, value in settings["nativePhase"].items())]
    jump_args = ["-Drgn.minecraft.player.jump=true",
                 *(f"-Drgn.minecraft.player.{key}={value}" for key, value in settings["jump"].items())]
    if scenario == "transport":
        case_args = ()
    elif scenario in ("flight", "flight-mode"):
        mode = "normal" if scenario == "flight" else "wrong-mode"
        case_args = [f"-Drgn.minecraft.player.flight={mode}",
                     *(f"-Drgn.minecraft.player.{key}={value}" for key, value in settings["flight"].items())]
    elif scenario in NATIVE_FLIGHT_CASES or scenario in FLIGHT_ROUTE_CASES:
        mode = (NATIVE_FLIGHT_CASES | FLIGHT_ROUTE_CASES)[scenario]
        flight_settings = settings["flight"] | settings["nativeFlight"]
        if scenario in FLIGHT_ROUTE_CASES:
            flight_settings |= settings["nativeFlightRoute"]
        case_args = [*native_args, f"-Drgn.minecraft.player.flight={mode}",
                     *(f"-Drgn.minecraft.player.{key}={value}" for key, value in flight_settings.items())]
    elif scenario == "jump":
        case_args = jump_args
    elif scenario in STEP_CASES:
        step = scenario.removeprefix("step-").replace("-", "_").upper()
        step_settings = settings["sampledGround"] | settings["nativeStep"]
        if scenario.startswith("step-profile-"):
            step_settings |= settings["stepProfile"]
        case_args = [*native_args, f"-Drgn.minecraft.player.native-step={step}",
                     *(f"-Drgn.minecraft.player.{key}={value}" for key, value in step_settings.items())]
    elif scenario in MODE_CASES:
        mode = scenario.removeprefix("mode-").replace("-", "_").upper()
        case_args = [*native_args, f"-Drgn.minecraft.player.mode-probe={mode}",
                     *(f"-Drgn.minecraft.player.{key}={value}"
                       for key, value in (settings["jump"] | settings["flight"] | settings["modeProbe"]).items())]
    elif scenario in ("jump-native", "jump-blocked", "gap", "gap-blocked", "gap-unreachable", *HEIGHT_CASES):
        case_args = [*jump_args, *native_args, "-Drgn.minecraft.player.native-jump=true",
                     *(f"-Drgn.minecraft.player.{key}={value}" for key, value in settings["sampledGround"].items())]
        if scenario in ("jump-blocked", "gap-blocked", "higher-blocked"):
            case_args.append("-Drgn.minecraft.player.obstructed-jump=true")
        if scenario.startswith("gap") or scenario in HEIGHT_CASES:
            gap = settings["jumpGap"]
            columns = gap["unreachableColumns"] if scenario == "gap-unreachable" else gap["columns"]
            case_args.extend((f"-Drgn.minecraft.player.jump-gap-offset={gap['offset']}",
                              f"-Drgn.minecraft.player.jump-gap-columns={columns}"))
        if scenario == "gap-unreachable":
            case_args.append("-Drgn.minecraft.player.unreachable-jump=true")
        if scenario in HEIGHT_CASES:
            heights = settings["jumpHeight"]
            height = heights["lower"] if scenario == "lower" else heights["higher"]
            case_args.extend((f"-Drgn.minecraft.player.jump-reception-height={height}",
                              f"-Drgn.minecraft.player.jump-forward-margin={heights['forwardMargin']}"))
    else:
        case_args = [*native_args, f"-Drgn.minecraft.player.native-case={scenario.upper()}"]
    drive_args = (f"-Drgn.minecraft.player.{key}={value}" for key, value in settings["groundDrive"].items())
    return [java, *case_args, *drive_args, "-Xms256m", "-Xmx1g", "-Dterminal.ansi=false", f"-Duser.home={server}",
            f"-DbundlerRepoDir={runtime}", "-Drgn.minecraft.probe=true", "-Drgn.minecraft.player.probe=true",
            f"-Drgn.minecraft.player.name={settings['player']}",
            f"-Drgn.minecraft.player.startup={settings['startupTicks']}",
            f"-Drgn.minecraft.player.timeout={settings['orderTimeoutTicks']}",
            f"-Drgn.minecraft.player.movement={settings['movementSteps']}",
            f"-Drgn.minecraft.player.stop={settings['stopSteps']}",
            f"-Drgn.minecraft.player.revoke={settings['revocationMovementSteps']}",
            f"-Drgn.minecraft.player.distance={settings['minimumDistance']}",
            f"-Drgn.minecraft.player.rest={settings['restTolerance']}",
            f"-Drgn.minecraft.player.drag={settings['postTravelHorizontalDrag']}",
            f"-Drgn.minecraft.player.packet-distance={settings['positionPacketDistance']}",
            f"-Drgn.minecraft.player.maximum-step={settings['maximumGroundStep']}",
            f"-Drgn.minecraft.player.numeric-tolerance={settings['groundMotionNumericTolerance']}",
            f"-Drgn.minecraft.player.surface-cells={settings['maximumGroundSurfaceCells']}",
            "-jar", paper, "nogui", "--noconsole"]


def client_command(java, client, assets, asset_index, libraries, mod, native, port, settings, scenario):
    client.mkdir()
    # The first-run accessibility screen precedes Quick Play in Minecraft 26.1.2.
    (client / "options.txt").write_text("version:4790\nonboardAccessibility:false\n", encoding="ascii")
    mods = client / "mods"
    mods.mkdir()
    for source in (mod, fabric_artifact(FABRIC_API)):
        shutil.copyfile(source, mods / source.name)
    natives = client / "natives"
    natives.mkdir()
    name = settings["player"]
    identity = UUID(bytes=hashlib.md5(("OfflinePlayer:" + name).encode()).digest(), version=3)
    return ["xvfb-run", "-a", "-s", "-screen 0 1024x768x24", java, "-Xms512m", "-Xmx2g",
            "--enable-native-access=ALL-UNNAMED", "--sun-misc-unsafe-memory-access=allow",
            f"-Duser.home={client}", f"-Djava.io.tmpdir={natives}", f"-Djava.library.path={natives}",
            f"-Djna.tmpdir={natives}", f"-Dorg.lwjgl.system.SharedLibraryExtractPath={natives}",
            f"-Dio.netty.native.workdir={natives}", "-Dminecraft.launcher.brand=RGN",
            "-Dminecraft.launcher.version=1", "-DFabricMcEmu= net.minecraft.client.main.Main ",
            f"-Drgn.minecraft.player.native={native}", f"-Drgn.minecraft.player.server-port={port}",
            *(('-Drgn.minecraft.player.drop-advance=true',)
              if scenario in ("lost", "flight-lost", "route-lost", "mode-lost") else ()),
            f"-Drgn.minecraft.player.planar={settings['minimumPlanarFraction']}",
            f"-Drgn.minecraft.player.tie={settings['tieTolerance']}",
            "-cp", os.pathsep.join(map(str, libraries)), CLIENT_MAIN,
            "--username", name, "--uuid", str(identity), "--accessToken", "0",
            "--clientId", "", "--xuid", "", "--version", "26.1.2", "--versionType", "release",
            "--gameDir", client, "--assetsDir", assets, "--assetIndex", asset_index,
            "--width", "640", "--height", "480", "--quickPlayMultiplayer", f"127.0.0.1:{port}"]


def qualify(java, paper, runtime, scratch, plugin, mod, native, libraries, assets, index, settings, scenario):
    port = listening_port()
    server, client = scratch / "server", scratch / "client"
    paper_command = server_command(java, paper, runtime, server, plugin, native, port, settings, scenario)
    minecraft_command = client_command(java, client, assets, index, libraries, mod, native, port, settings, scenario)
    with started(paper_command, server, paper=True) as (server_process, server_output):
        startup = time.monotonic() + settings["serverStartupSeconds"]
        while not server_output.ready.wait(1):
            if server_process.poll() is not None or time.monotonic() > startup:
                raise RuntimeError("Paper player probe did not start\n" + "\n".join(server_output.tail))
            check_scratch(scratch, settings["scratchBytes"])
        with started(minecraft_command, client) as (client_process, client_output):
            deadline = time.monotonic() + settings["clientRunSeconds"]
            while server_process.poll() is None and client_process.poll() is None and time.monotonic() < deadline:
                check_scratch(scratch, settings["scratchBytes"])
                time.sleep(1)
            server_output.reader.join(timeout=2)
            expected = SCENARIOS[scenario]
            if server_process.poll() != 0 or tuple(server_output.events) != expected:
                raise RuntimeError("Connected player probe did not produce the expected observations\nPaper:\n"
                                   + "\n".join(server_output.tail) + "\nClient:\n" + "\n".join(client_output.tail))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jdk", type=Path, required=True)
    parser.add_argument("--library-root", type=Path, action="append", default=[])
    parser.add_argument("--asset-root", type=Path, action="append", default=[])
    parser.add_argument("--fetch", action="store_true", help="fetch verified missing artifacts into the bounded cache")
    scope = parser.add_mutually_exclusive_group()
    scope.add_argument("--native-phase", action="store_true", help="exercise a native move and interrupt")
    scope.add_argument("--native-faults", action="store_true", help="exercise native obstruction and missing receipt")
    scope.add_argument("--jump", action="store_true", help="observe a camera cue, takeoff and landing on Paper")
    scope.add_argument("--native-jump", action="store_true", help="exercise the admitted jump and obstructed reception")
    scope.add_argument("--native-gap", action="store_true", help="exercise the admitted crossing and two refusals")
    scope.add_argument("--native-height", action="store_true", help="exercise higher and lower landings and a wall")
    scope.add_argument("--flight", action="store_true", help="calibrate connected flight and refuse an incompatible mode")
    scope.add_argument("--case", action="append", choices=SCENARIOS, help="repeat to reuse one verified runtime")
    args = parser.parse_args()
    if platform.system() != "Linux" or platform.machine() not in ("x86_64", "AMD64") or not shutil.which("xvfb-run"):
        parser.error("The graphical probe requires Linux x64 and Xvfb")
    if CLIENT_BUILD.resolve() != CLIENT_BUILD or not CLIENT_BUILD.is_dir():
        parser.error("The client fixture directory must already exist")
    tools = args.jdk.resolve(strict=True) / "bin"
    java, javac = tools / "java", tools / "javac"
    rgn, native = artifact_paths()
    paper = BUILD / PAPER_NAME
    if paper.resolve() != paper or paper.stat().st_size != PAPER_BYTES or digest(paper) != PAPER_SHA256:
        parser.error("Verified Paper bundle required")
    if not rgn.is_file() or not native.is_file():
        parser.error("The platform RGN JAR and native library must be built first")
    settings = json.loads((SOURCE / "connected_fixture.json").read_text())
    runtime, entries = runtime_manifest(paper)
    library_roots = (*args.library_root, runtime / "libraries")
    with fixture_lock(CLIENT_BUILD / ".rgn-player.lock"), fixture_lock(runtime / ".rgn-paperclip.lock"):
        verify_runtime(entries)
        plugin, _ = compile_probe(javac, paper, rgn)
        mod = build_connected_client(javac, paper, rgn)
        cache = BlobCache(CLIENT_BUILD / "artifacts", settings["cacheBytes"], args.fetch)
        with TemporaryDirectory(prefix="rgn-player-", dir="/tmp") as directory:
            scratch = Path(directory).resolve()
            if scratch.parent != Path("/tmp"):
                raise RuntimeError("Unexpected temporary client directory")
            libraries, assets, index = client_runtime(scratch, cache, library_roots, args.asset_root)
            check_scratch(scratch, settings["scratchBytes"])
            print(f"Client runtime verified with {len(libraries)} JARs and {cache.used} cached bytes", flush=True)
            if args.native_faults:
                scenarios = ("blocked", "lost")
            elif args.native_phase:
                scenarios = ("phase",)
            elif args.native_jump:
                scenarios = ("jump-native", "jump-blocked")
            elif args.native_gap:
                scenarios = ("gap", "gap-blocked", "gap-unreachable", "jump-native")
            elif args.native_height:
                scenarios = (*HEIGHT_CASES, "gap")
            elif args.flight:
                scenarios = ("flight", "flight-mode")
            elif args.case:
                scenarios = tuple(dict.fromkeys(args.case))
            else:
                scenarios = ("jump",) if args.jump else ("transport",)
            for scenario in scenarios:
                with TemporaryDirectory(prefix="case-", dir=scratch) as case:
                    qualify(java, paper, runtime, Path(case), plugin, mod, native, libraries, assets, index,
                            settings, scenario)


if __name__ == "__main__":
    main()

# Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
"""Offline checks of the Paper fixture's console protocol."""
from collections import deque
from contextlib import redirect_stdout
from io import StringIO
import unittest

from run import GROUP_EVENTS, MIXED_EVENTS, SERVER_EVENTS, VOLUME_EVENTS, consume_server_output


def line(message, *, logger="RGNGroundProbe", level="INFO"):
    return f"[12:00:01 {level}]: [{logger}] RGN_MINECRAFT_{message}\n"


MESSAGES = (
    "PASS ARRIVAL tick=240.0 position=Vec3[x=10.5, y=80.0, z=8.5]",
    "PASS BLOCKED tick=0.0 position=Vec3[x=4.5, y=80.0, z=8.5]",
    "PASS STOP tick=33.0 position=Vec3[x=5.0, y=80.0, z=8.5]",
    "PASS REPAIRED tick=240.0 position=Vec3[x=10.5, y=80.0, z=8.5]",
    "PASS CLOSED_IN_MOTION tick=33.0 position=Vec3[x=5.0, y=80.0, z=8.5]",
    "PASS RESUMED tick=393.0 position=Vec3[x=10.5, y=80.0, z=8.5]",
    "DONE",
)


class ConsoleContract(unittest.TestCase):
    def events(self, lines, expected=SERVER_EVENTS):
        observed = deque(maxlen=len(expected) + 1)
        with redirect_stdout(StringIO()):
            consume_server_output(lines, observed, deque(maxlen=80))
        return tuple(observed)

    def test_complete_ordered_stream(self):
        ordinary = "[12:00:00 INFO]: Starting minecraft server\n"
        self.assertEqual(self.events([ordinary, *map(line, MESSAGES)]), SERVER_EVENTS)

    def test_group_stream_is_ordered_and_distinct(self):
        messages = tuple(f"PASS {event} tick=0.0 position=Vec3[x=4.5, y=80.0, z=5.5]"
                         for event in GROUP_EVENTS[:-1]) + ("DONE",)
        self.assertEqual(self.events(map(line, messages), GROUP_EVENTS), GROUP_EVENTS)
        self.assertNotEqual(self.events(map(line, messages), SERVER_EVENTS), SERVER_EVENTS)
        duplicate = (messages[0], *messages)
        self.assertNotEqual(self.events(map(line, duplicate), GROUP_EVENTS), GROUP_EVENTS)
        for event in ("GROUP_EXTERNAL_MOVING", "GROUP_EXTERNAL_CONFLICT", "GROUP_EXTERNAL_UNBOUNDED"):
            with self.subTest(missing=event):
                incomplete = (message for message in messages if not message.startswith(f"PASS {event} "))
                self.assertNotEqual(self.events(map(line, incomplete), GROUP_EVENTS), GROUP_EVENTS)

    def test_missing_or_misordered_event(self):
        for messages in (MESSAGES[:-1], (*MESSAGES[:3], *MESSAGES[4:]), (*MESSAGES[:-2], MESSAGES[-1]),
                         (MESSAGES[1], MESSAGES[0], *MESSAGES[2:])):
            with self.subTest(messages=messages):
                self.assertNotEqual(self.events(map(line, messages)), SERVER_EVENTS)

    def test_volume_stream_requires_calibration_and_journey(self):
        messages = tuple(f"PASS {event} tick=1 position=Vec3[x=2.0, y=84.0, z=8.0]"
                         for event in VOLUME_EVENTS[:-1]) + ("DONE",)
        self.assertEqual(self.events(map(line, messages), VOLUME_EVENTS), VOLUME_EVENTS)
        self.assertNotEqual(self.events(map(line, messages[:3] + messages[-1:]), VOLUME_EVENTS), VOLUME_EVENTS)
        self.assertNotEqual(self.events(map(line, messages[3:]), VOLUME_EVENTS), VOLUME_EVENTS)

    def test_mixed_stream_requires_both_port_refusals(self):
        messages = tuple(f"PASS {event} tick=1 position=Vec3[x=3.5, y=80.0, z=8.5]"
                         for event in MIXED_EVENTS[:-1]) + ("DONE",)
        self.assertEqual(self.events(map(line, messages), MIXED_EVENTS), MIXED_EVENTS)
        self.assertNotEqual(self.events(map(line, messages[:-3] + messages[-1:]), MIXED_EVENTS), MIXED_EVENTS)

    def test_duplicate_events_cannot_be_hidden_by_retention(self):
        spam = (MESSAGES[0],) * 16
        self.assertNotEqual(self.events(map(line, (*spam, *MESSAGES))), SERVER_EVENTS)

    def test_unrelated_loggers_and_embedded_markers_are_ignored(self):
        self.assertEqual(self.events(line(message, logger="Other") for message in MESSAGES), ())
        self.assertEqual(self.events([line("DONE").replace("]: [", "]: text [")]), ())

    def test_error_and_malformed_payload_refuse(self):
        valid = list(map(line, MESSAGES))
        for invalid in (line("FAIL", level="ERROR"), line("DONE!"),
                        line("PASS STOP tick=33.0"), line("DONE", level="WARN")):
            with self.subTest(invalid=invalid):
                self.assertNotEqual(self.events([*valid, invalid]), SERVER_EVENTS)

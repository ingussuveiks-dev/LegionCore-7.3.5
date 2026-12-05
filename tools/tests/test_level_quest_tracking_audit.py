from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))

from audit_level_quests import Audit, QUEST_FLAGS_TRACKING


class VignetteTrackingAuditTest(unittest.TestCase):
    def setUp(self):
        self.audit = Audit.__new__(Audit)
        self.audit.scope = {41, 42, 43}
        self.audit.disabled = {43}
        self.audit.quests = {41: {"Flags": 0}, 42: {"Flags": QUEST_FLAGS_TRACKING},
                             43: {"Flags": QUEST_FLAGS_TRACKING}}
        self.audit.creatures = {10: {"unit_flags": 0, "FlagQuest": 41}}
        self.spawn = {"guid": 20, "spawnMask": 1, "unit_flags": 0}
        self.audit.spawns = {"npc": {10: [self.spawn]}}
        self.bindings = [{"entry": 10, "VignetteID": 30}]

    def test_only_a_native_active_tracking_link_counts(self):
        self.assertEqual(self.audit.vignette_kills(self.bindings, {30: 42}),
                         {42: [{"entry": 10, "vignette": 30, "spawns": [20]}]})
        for links in ({}, {30: 41}, {30: 43}, {30: 44}):
            with self.subTest(links=links):
                self.assertEqual(self.audit.vignette_kills(self.bindings, links), {})

    def test_only_a_placed_attackable_creature_counts(self):
        for row, key, value in ((self.spawn, "spawnMask", 0), (self.spawn, "unit_flags", 0x2),
                                (self.audit.creatures[10], "unit_flags", 0x100)):
            with self.subTest(key=key, value=value):
                original = row[key]
                row[key] = value
                self.assertEqual(self.audit.vignette_kills(self.bindings, {30: 42}), {})
                row[key] = original


if __name__ == "__main__":
    unittest.main()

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


class SmartTrackingAuditTest(unittest.TestCase):
    def setUp(self):
        self.audit = Audit.__new__(Audit)
        self.audit.scope = {21, 22}
        self.audit.disabled = {}
        self.audit.quests = {21: {"Flags": 0}, 22: {"Flags": QUEST_FLAGS_TRACKING}}
        self.audit.relations = {21: [{"kind": "npc_end", "id": 10}]}
        self.audit.creatures = {10: {"AIName": "SmartAI"}}
        self.audit.spawns = {"npc": {10: [{"guid": 20, "spawnMask": 1}]}}
        self.row = {"id": 0, "event_type": 20, "action_type": 85, "target_type": 7, "event_chance": 100,
                    "event_param1": 21, "action_param1": 30}
        self.audit.smart = {(0, 10): [self.row]}
        self.audit.spells = {30: True}
        self.effect = [30, 16, 1, 0, 0, 0, 22, 0, 1, 0]
        self.audit.effects = {30: [self.effect]}
        self.audit.conditions = {}
        self.audit.spell_conditions = {}
        self.audit.spell_checks = {}
        self.audit.spell_scripts = {}

    def test_self_spell_on_actual_quest_reward_completes_hidden_flag(self):
        self.assertEqual(self.audit.smart_tracking_turnins(), {
            22: [{"entry": 10, "spawns": [20], "prerequisite_turn_in": 21, "event": 0, "spell": 30, "effect": 1}]})

    def test_conditional_and_unrelated_paths_remain_untraced(self):
        self.audit.conditions[(22, 1, 10, 0)] = [True]
        self.assertEqual(self.audit.smart_tracking_turnins(), {})
        self.audit.conditions.clear()
        for field, value in (("event_type", 10), ("target_type", 1), ("event_flags", 1), ("event_param1", 22)):
            with self.subTest(field=field):
                original = self.row.get(field, 0)
                self.row[field] = value
                self.assertEqual(self.audit.smart_tracking_turnins(), {})
                self.row[field] = original
        self.effect[8] = 2
        self.assertEqual(self.audit.smart_tracking_turnins(), {})
        self.effect[8] = 1
        self.audit.disabled = {22: True}
        self.assertEqual(self.audit.smart_tracking_turnins(), {})


if __name__ == "__main__":
    unittest.main()

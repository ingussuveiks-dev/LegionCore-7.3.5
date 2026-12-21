from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))

from audit_level_quests import Audit, Evidence, LOST_ISLES_GATHERING_RULES


class QuestItemAuditTest(unittest.TestCase):
    def setUp(self):
        self.audit = Audit.__new__(Audit)
        self.audit.items = {42: {"entry": 42}}
        self.audit.item_basics = {42: 12}
        self.audit.loot_routes = lambda item: []
        for attr in ("vendors", "rewards", "item_makers", "smart_items", "go_quest_items", "mission_quest_items", "spell_scripts",
                     "spell_checks", "spell_conditions", "casting_requirements", "effects", "spell_area_by_spell"):
            setattr(self.audit, attr, {})
        self.audit.spells = {500: True}

    def test_on_obtain_spell_does_not_create_an_on_use_finding(self):
        self.audit.item_effects = {42: [(42, 501, 5, 0)]}
        findings = set()
        result = self.audit.item(42, 30, "reward", 1, findings)
        self.assertNotIn("uses", result)
        self.assertEqual([effect["spell"] for effect in result["on_obtain"]], [501])
        self.assertEqual(findings, {"item_obtain_spell_missing"})

    def test_on_use_and_on_obtain_preserve_separate_spell_data(self):
        self.audit.item_effects = {42: [(42, 501, 0, 3), (42, 500, 5, 0)]}
        findings = set()
        result = self.audit.item(42, 30, "reward", 1, findings)
        self.assertEqual([(effect["spell"], effect["charges"]) for effect in result["uses"]], [(501, 3)])
        self.assertTrue(result["on_obtain"][0]["spell_present"])
        self.assertEqual(findings, {"item_use_spell_missing", "item_use_target_gate_requires_manual_review"})

    def test_retired_goren_starter_requires_the_placed_released_questgiver(self):
        self.audit.items[111478] = {"entry": 111478}
        self.audit.item_basics[111478] = 12
        self.audit.item_effects = {}
        self.audit.quests = {33544: {}}
        self.audit.relations = {33544: [{"kind": "npc_start", "id": "84176"}]}
        self.audit.actor = lambda kind, entry: {"spawn_count": 1, "npc_flags": 2}
        findings = set()
        item = self.audit.item(111478, 33544, "starter", 1, findings)
        self.assertEqual(item["retired_starter_with_released_npc"], 84176)
        self.assertFalse(findings)

        self.audit.actor = lambda kind, entry: {"spawn_count": 0, "npc_flags": 2}
        item = self.audit.item(111478, 33544, "starter", 1, findings)
        self.assertNotIn("retired_starter_with_released_npc", item)
        self.assertEqual(findings, {"item_acquisition_untraced"})

    def test_unused_cage_requires_the_actual_released_foot_locker(self):
        self.audit.items[133328] = ["[UNUSED]Jailer's Soul Cage", 40794, 98]
        self.audit.item_basics[133328] = 12
        self.audit.item_effects = {}
        self.audit.quests = {40794: {}}
        self.audit.relations = {40794: [{"kind": "go_start", "id": "239328"}]}
        self.audit.actor = lambda kind, entry: {"spawn_count": 1}
        findings = set()
        item = self.audit.item(133328, 40794, "starter", 1, findings)
        self.assertEqual(item["retired_starter_with_released_go"], 239328)
        self.assertFalse(findings)
        self.audit.relations[40794][0]["id"] = "239329"
        item = self.audit.item(133328, 40794, "starter", 1, findings)
        self.assertNotIn("retired_starter_with_released_go", item)
        self.assertEqual(findings, {"item_acquisition_untraced"})

    def test_mission_reward_is_scoped_to_its_objective_and_quantity(self):
        self.audit.items[128693] = ["Draenic Sea Chart", 0, 100]
        self.audit.item_basics[128693] = 12
        self.audit.item_effects = {}
        self.audit.quests = {39697: {}, 39057: {}}
        self.audit.mission_quest_items[39697, 128693] = {"mission": 752, "item_amount": 1}
        findings = set()
        item = self.audit.item(128693, 39697, "objective", 1, findings)
        self.assertEqual(item["mission_reward"]["mission"], 752)
        self.assertFalse(findings)
        for quest, count in ((39697, 2), (39057, 1)):
            findings = set()
            item = self.audit.item(128693, quest, "objective", count, findings)
            self.assertNotIn("mission_reward", item)
            self.assertIn("item_acquisition_untraced", findings)

    def test_linked_gathering_rules_require_the_matching_release_and_rule_bytes(self):
        evidence = Evidence.__new__(Evidence)
        with TemporaryDirectory() as work:
            evidence.binary = Path(work) / "worldserver.exe"
            pe = bytearray(128)
            struct.pack_into("<I", pe, 0x3c, 64)
            struct.pack_into("<I", pe, 72, 0x1234)
            pe.extend(struct.pack("<9I", *LOST_ISLES_GATHERING_RULES[0]))
            evidence.binary.write_bytes(pe)
            mapping = evidence.binary.with_suffix(".map")
            for name in ("Player.obj", "game:Player.obj"):
                with self.subTest(name=name):
                    mapping.write_text(f"Timestamp is 00001234\n 0001:00000000 ?TakeQuestSourceItem@Player@@ 0000000140000000 f {name}\n")
                    self.assertEqual(evidence.linked_lost_isles_gathering_rules(), {14014: {46828: 8}})
            mapping.write_text("Timestamp is 00009999\n 0001:00000000 ?TakeQuestSourceItem@Player@@ 0000000140000000 f Player.obj\n")
            self.assertEqual(evidence.linked_lost_isles_gathering_rules(), {})

    def test_gathering_rule_checks_quantity_ownership_and_source_retention(self):
        self.audit.item_objective_quests = {46828: {14014}, 50239: {24741, 54}}
        self.audit.lost_isles_gathering_rules = {14014: {46828: 8}, 24741: {50239: 5}}
        self.assertEqual(self.audit.gathering_abandonment_rule(14014, 46828, 8, 0)["maximum_removed"], 8)
        for args in ((14014, 46828, 7, 0), (14014, 46828, 8, 16), (24741, 50239, 5, 0)):
            with self.subTest(args=args):
                self.assertIsNone(self.audit.gathering_abandonment_rule(*args))

    def test_gathering_rule_reports_removal_of_all_prior_copies(self):
        self.audit.item_objective_quests = {52483: {25110}}
        self.audit.lost_isles_gathering_rules = {25110: {52483: 0}}
        self.assertEqual(self.audit.gathering_abandonment_rule(25110, 52483, 1, 0)["maximum_removed"], "all")

    def test_soulstone_credit_follows_the_bound_cast_and_corpse(self):
        audit = self.audit
        key = (25123, 266993, 39276, 1)
        spell, item, boss = 73702, 52481, 39194
        audit.spells[spell] = True
        audit.item_effects = {item: [[item, spell, 0, -1]]}
        audit.effects[spell] = [[spell, 3, 0, 0, 0, 0, 0, 0, 25, 0]]
        audit.spell_scripts[spell] = [{"spell_id": str(spell), "ScriptName": "spell_lost_isles_destroy_soulstone"}]
        audit.conditions = {(13, 1, spell, 0): [{"ElseGroup": "0", "ConditionTypeOrReference": "31",
            "ConditionTarget": "0", "ConditionValue1": "3", "ConditionValue2": str(boss),
            "ConditionValue3": "0", "NegativeCondition": "0"}]}
        audit.spawns = {"npc": {boss: [{"map": "648", "zoneId": "4720", "spawnMask": "1", "guid": "242123"}]}}
        audit.loot_routes = lambda entry: [["creature", boss, [boss], [], 9, 1]] if entry == item else []
        audit.e = SimpleNamespace(linked_object_symbols=lambda handlers:
            {handler for handler, _ in handlers} ==
            {"?CheckTarget@spell_lost_isles_destroy_soulstone@@", "?DestroySoulstone@spell_lost_isles_destroy_soulstone@@"}
            and all("lost_isles.obj" in names for _, names in handlers))
        audit.record_script = lambda name: name

        evidence = audit.lost_isles_soulstone_credit(*key)
        self.assertEqual(evidence["corpse_placements"], [242123])
        self.assertEqual((evidence["corpse_entry"], evidence["item"], evidence["spell"]), (boss, item, spell))
        self.assertIsNone(audit.lost_isles_soulstone_credit(25123, 266993, 39276, 2))
        for mapping, slot, replacement in (
                (audit.item_effects, item, [[item, spell, 5, -1]]),
                (audit.effects, spell, [[spell, 3, 1, 0, 0, 0, 0, 0, 25, 0]]),
                (audit.spell_scripts, spell, [{"spell_id": str(spell), "ScriptName": "another_script"}]),
                (audit.conditions, (13, 1, spell, 0), []),
                (audit.spawns["npc"], boss, [{"map": "1", "zoneId": "4720", "spawnMask": "1"}])):
            with self.subTest(mapping=mapping, slot=slot):
                original = mapping[slot]
                mapping[slot] = replacement
                self.assertIsNone(audit.lost_isles_soulstone_credit(*key))
                mapping[slot] = original

        audit.e.linked_object_symbols = lambda handlers: False
        self.assertIsNone(audit.lost_isles_soulstone_credit(*key))


if __name__ == "__main__":
    unittest.main()

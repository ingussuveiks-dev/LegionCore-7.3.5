from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))

from audit_level_quests import Audit


class QuestItemAuditTest(unittest.TestCase):
    def setUp(self):
        self.audit = Audit.__new__(Audit)
        self.audit.items = {42: {"entry": 42}}
        self.audit.item_basics = {42: 12}
        self.audit.loot_routes = lambda item: []
        for attr in ("vendors", "rewards", "item_makers", "smart_items", "go_quest_items", "spell_scripts",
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


if __name__ == "__main__":
    unittest.main()

import sys
import unittest
from pathlib import Path
from unittest.mock import Mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))

from audit_level_quests import Audit


class ScriptedCreditAuditTest(unittest.TestCase):
    def setUp(self):
        self.audit = Audit.__new__(Audit)
        self.audit.e = Mock()
        self.audit.e.linked_object_symbols.return_value = True
        self.audit.area_triggers = {10126: True, 10193: True}
        self.audit.area_scripts = {
            entry: [{"ScriptName": "at_talador_cooking_the_books"}] for entry in self.audit.area_triggers
        }
        self.audit.creatures = {
            94054: {"ScriptName": "npc_talador_cordana_library"},
            94156: {"ScriptName": "npc_talador_library_tome"},
            46100: {"ScriptName": "npc_mo_better_shredder"},
            46112: {}, 45189: {}, 46098: {},
        }
        self.audit.spell_scripts = {
            186481: [{"ScriptName": "spell_talador_cordana_felblind"}],
            85897: [{"ScriptName": "spell_mo_better_shredder_signal"}],
        }
        self.audit.effects = {
            186481: [[186481, 90, 1, 0, 0, 0, 94054, 0, 22, 7]],
            85897: [[85897, 28, 0, 0, 0, 0, 46112, 61, 49, 0],
                    [85897, 134, 1, 0, 0, 0, 46108, 0, 1, 0]],
        }
        self.audit.spell_click = {46100: [{"spell_id": 85897, "cast_flags": 1, "user_type": 0}]}
        self.audit.conditions = {
            (18, 46100, 85897, 0): [{
                "ElseGroup": 0, "ConditionTypeOrReference": 9, "ConditionTarget": 0,
                "ConditionValue1": 27622, "ConditionValue2": 0, "ConditionValue3": 0, "NegativeCondition": 0,
            }],
        }
        self.audit.spawns = {"npc": {46100: [{"guid": 153912, "map": 0, "zoneId": 4922, "spawnMask": 1}]}}

    def test_cooking_the_books_traces_all_three_receipts(self):
        evidence = self.audit.cooking_the_books_credit(39003)
        self.assertEqual(set(evidence), {(278780, 94052, 1), (278781, 94053, 1), (278782, 94054, 1)})
        self.assertEqual(evidence[(278782, 94054, 1)]["spell"], 186481)
        self.assertEqual(self.audit.cooking_the_books_credit(39004), {})

    def test_missing_tower_binding_or_changed_credit_does_not_close_the_case(self):
        script = self.audit.area_scripts.pop(10193)
        self.assertEqual(self.audit.cooking_the_books_credit(39003), {})
        self.audit.area_scripts[10193] = script
        self.audit.effects[186481][0][1] = 134
        self.assertEqual(self.audit.cooking_the_books_credit(39003), {})

    def test_shredder_traces_signal_and_defense(self):
        evidence = self.audit.mo_better_shredder_credit(27622)
        self.assertEqual(set(evidence), {(264806, 46108, 1), (264807, 46109, 1)})
        self.assertEqual(evidence[(264807, 46109, 1)]["placements"], [153912])
        self.assertEqual(self.audit.mo_better_shredder_credit(27611), {})

    def test_shredder_requires_live_spawn_and_quest_condition(self):
        spawn = self.audit.spawns["npc"][46100][0]
        spawn["spawnMask"] = 0
        self.assertEqual(self.audit.mo_better_shredder_credit(27622), {})
        spawn["spawnMask"] = 1
        self.audit.conditions.clear()
        self.assertEqual(self.audit.mo_better_shredder_credit(27622), {})

    def test_missing_linked_handlers_leave_both_cases_open(self):
        self.audit.e.linked_object_symbols.return_value = False
        self.assertEqual(self.audit.cooking_the_books_credit(39003), {})
        self.assertEqual(self.audit.mo_better_shredder_credit(27622), {})

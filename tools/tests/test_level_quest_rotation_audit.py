from collections import defaultdict
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))

from audit_level_quests import (
    Audit, QUEST_FLAGS_AUTO_COMPLETE, QUEST_FLAGS_TRACKING, classify_retired_route, trace_self_turnin_offers,
)


class RotationAuditTest(unittest.TestCase):
    def setUp(self):
        self.audit = Audit.__new__(Audit)
        self.quest = {"QuestType": 3, "QuestInfoID": 109, "QuestSortID": 7334, "AreaGroupID": 0}
        self.template = {"ZoneID": 7334, "PrimaryID": 0, "Min": 1, "Max": 3}
        self.rotation = {"Timer": 3600, "EventID": 0, "AreaID": "7501"}
        self.audit.world_quest_rotation_templates = {109: [self.template]}
        self.audit.world_quest_rotations = {42: [self.rotation]}
        self.audit.legion_assault_zones = set()
        self.audit.world_quest_alliance_analogs = set()
        self.audit.area_groups = defaultdict(set, {1: {7502}, 2: {9999}})
        self.audit.areas = {7501: "", 7502: "", 7503: ""}
        self.audit.objectives = {42: [{"Type": 0, "ObjectID": 101}]}
        self.audit.spawns = {"npc": {101: [{"zoneId": 7334, "areaId": 7503}, {"zoneId": 7558, "areaId": 7502}]}}

    def test_explicit_and_group_area_precedence(self):
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [7501])
        self.quest["AreaGroupID"] = 1
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [7502])
        self.quest["AreaGroupID"] = 2
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [])

    def test_only_local_objectives_supply_the_fallback_area(self):
        self.rotation["AreaID"] = ""
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [7503])
        self.rotation["AreaID"] = "9999"
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [])

    def test_requires_independent_scope_and_a_direct_rotation(self):
        for record, field, invalid in ((self.quest, "QuestType", 2),
                                       (self.quest, "QuestInfoID", 128),
                                       (self.template, "PrimaryID", 137),
                                       (self.template, "ZoneID", 7558),
                                       (self.rotation, "EventID", 1),
                                       (self.rotation, "Timer", 0)):
            with self.subTest(field=field):
                original = record[field]
                record[field] = invalid
                self.assertIsNone(self.audit.rotation_start(42, self.quest))
                record[field] = original
        self.audit.world_quest_alliance_analogs.add(42)
        self.assertIsNone(self.audit.rotation_start(42, self.quest))

    def test_multiple_rotations_require_a_common_location(self):
        second = {**self.rotation, "AreaID": "7501 "}
        self.audit.world_quest_rotations[42].append(second)
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [7501])
        second["AreaID"] = "7502"
        self.assertIsNone(self.audit.rotation_start(42, self.quest))
        second["AreaID"] = ""
        self.assertIsNone(self.audit.rotation_start(42, self.quest))
        self.quest["AreaGroupID"] = 1
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [7502])
        second["EventID"] = 1
        self.assertIsNone(self.audit.rotation_start(42, self.quest))

    def test_assault_requires_a_wrapper_in_the_same_zone(self):
        self.template["PrimaryID"] = 146
        self.audit.legion_assault_zones.add(7558)
        self.assertIsNone(self.audit.rotation_start(42, self.quest))
        self.audit.legion_assault_zones.add(7334)
        self.assertEqual(self.audit.rotation_start(42, self.quest),
                         {"zone": 7334, "areas": [7501], "legion_assault": True})
        self.rotation["AreaID"] = "9999"
        self.assertEqual(self.audit.rotation_start(42, self.quest)["areas"], [])

    def test_native_area_groups_start_ordinary_tasks_without_a_rotation(self):
        self.quest.update(QuestInfoID=0, AreaGroupID=1)
        self.audit.world_quest_rotations.clear()
        self.assertEqual(self.audit.area_task_start(self.quest), [7502])
        for info in (109, 128, 149, 151):
            with self.subTest(world_info=info):
                self.assertEqual(self.audit.area_task_start({**self.quest, "QuestInfoID": info}), [])
        self.assertEqual(self.audit.area_task_start({**self.quest, "QuestType": 2}), [])
        self.assertEqual(self.audit.area_task_start({**self.quest, "AreaGroupID": 0}), [])
        self.assertEqual(self.audit.area_task_start({**self.quest, "AreaGroupID": 2}), [])

    def test_retired_salmon_variant_preserves_live_offers_and_remaining_evidence(self):
        candidate = {"id": 41608, "quest_info": 130, "disabled": False, "offer_reference": False,
                     "findings": ["quest_start_route_untraced", "item_acquisition_untraced"]}
        retired = candidate.copy()
        classify_retired_route(retired)
        self.assertIn("retired_route", retired)
        self.assertEqual(retired["findings"], ["item_acquisition_untraced"])
        for variant in (dict(candidate, id=41243), dict(candidate, id=41609), dict(candidate, offer_reference=True)):
            classify_retired_route(variant)
            self.assertNotIn("retired_route", variant)
            self.assertEqual(variant["findings"], candidate["findings"])


class SelfTurnInOfferAuditTest(unittest.TestCase):
    @staticmethod
    def record(quest, offer=False, disabled=False):
        return {"id": quest, "offer_reference": offer, "disabled": disabled,
                "findings": [] if offer else ["quest_start_route_untraced"]}

    def test_self_turnin_chain_requires_an_entry_and_preserves_existing_offers(self):
        records = [self.record(1, True), self.record(2), self.record(3, True), self.record(4), self.record(5)]
        quests = {1: {"Flags": QUEST_FLAGS_AUTO_COMPLETE, "RewardNextQuest": 2},
                  2: {"Flags": QUEST_FLAGS_AUTO_COMPLETE, "RewardNextQuest": 3},
                  3: {}, 4: {"Flags": QUEST_FLAGS_AUTO_COMPLETE, "RewardNextQuest": 5},
                  5: {"Flags": QUEST_FLAGS_AUTO_COMPLETE, "RewardNextQuest": 4}}
        trace_self_turnin_offers(records, quests)
        self.assertEqual(records[1]["self_turnin_predecessors"], [1])
        self.assertEqual(records[2]["self_turnin_predecessors"], [2])
        self.assertTrue(records[1]["offer_reference"])
        self.assertEqual(records[1]["findings"], [])
        self.assertFalse(records[3]["offer_reference"])
        self.assertFalse(records[4]["offer_reference"])

    def test_only_the_enabled_native_self_turnin_path_can_publish_a_successor(self):
        for extra, disabled in (({"Flags": 0}, False),
                                ({"Flags": QUEST_FLAGS_AUTO_COMPLETE | QUEST_FLAGS_TRACKING}, False),
                                ({"QuestType": 3}, False), ({}, True)):
            with self.subTest(extra=extra, disabled=disabled):
                records = [self.record(1, True, disabled), self.record(2)]
                source = {"RewardNextQuest": 2, "Flags": QUEST_FLAGS_AUTO_COMPLETE, **extra}
                trace_self_turnin_offers(records, {1: source, 2: {}})
                self.assertFalse(records[1]["offer_reference"])


if __name__ == "__main__":
    unittest.main()

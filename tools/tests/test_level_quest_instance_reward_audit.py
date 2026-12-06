from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))

from audit_level_quests import (
    classify_instance_rewards, classify_retired_route, lfg_reward_sources, pvp_reward_sources, scenario_reward_sources,
)


class InstanceRewardAuditTest(unittest.TestCase):
    def test_only_effective_scenario_reward_steps_are_sources(self):
        steps = {
            1: [50, 20, 0, 0, 101],
            2: [50, 21, 1, 0, 102],
            3: [50, 22, 2, 1, 103],
            4: [50, 23, 0, 0, 47415],  # Teeming uses a separate step table.
            5: [824, 24, 0, 0, 101],  # Preserves manual hand-in.
            6: [60, 25, 0, 0, 104],  # Missing criteria tree.
            7: [61, 26, 1, 0, 101],  # Sparse step order.
            8: [62, 27, 0, 0, 101],  # Missing scenario record.
            9: [63, 28, 0, 0, 101],
            10: [63, 29, 0, 0, 101],  # Ambiguous order.
        }
        sources = scenario_reward_sources(steps, {50, 60, 61, 63, 824}, {101, 102, 103, 47415})
        self.assertEqual(sources, {21: [{"scenario": 50, "step": 2, "completion": "main"}],
                                   22: [{"scenario": 50, "step": 3, "completion": "bonus"}]})

    def test_lfg_sources_require_a_loaded_dungeon_and_first_reward(self):
        reward = dict(dungeonId=43, maxLevel=100, firstQuestId=11, otherQuestId=12, bonusQuestId=13)
        dungeons = {43: [2, 90, 110], 44: [4, 90, 110], 540: [2, 90, 110]}
        rows = [reward, {**reward, "dungeonId": 99}, {**reward, "dungeonId": 44},
                {**reward, "dungeonId": 540}, {**reward, "firstQuestId": 14}]
        sources = lfg_reward_sources(rows, dungeons, {11, 12, 13})
        self.assertEqual({quest: [source["reward"] for source in routes] for quest, routes in sources.items()},
                         {11: ["first"], 12: ["repeat"], 13: ["role"]})

    def test_pvp_sources_preserve_bracket_side_and_match_result(self):
        first = dict(Type=0, BracketLevel=110, QuestAFirst=11, QuestAWin=12, QuestHLose=13, QuestAlose=14)
        missing = dict(Type=1, QuestHWin=99)
        unsupported = dict(Type=9, BracketLevel=110, QuestAFirst=15)
        self.assertEqual(pvp_reward_sources([first, missing, unsupported], {11, 12, 13, 14, 15}), {
            11: [{"type": 0, "minimum_bracket": 110, "side": "alliance", "result": "first_win"}],
            12: [{"type": 0, "minimum_bracket": 110, "side": "alliance", "result": "repeat_win"}],
            13: [{"type": 0, "minimum_bracket": 110, "side": "horde", "result": "loss"}],
            14: [{"type": 0, "minimum_bracket": 110, "side": "alliance", "result": "loss"}],
        })

    def test_only_reward_only_records_stop_requiring_an_offer_or_receiver(self):
        original = {
            "disabled": False, "offer_reference": False, "objectives": [], "relations": [],
            "findings": ["quest_start_route_untraced", "quest_turn_in_route_untraced", "other"],
            "lfg_rewards": [{"dungeon": 43}],
        }
        record = original.copy()
        classify_instance_rewards(record)
        self.assertEqual(record["findings"], ["other"])
        self.assertTrue(record["direct_instance_reward"])
        self.assertFalse(record["offer_reference"])
        pvp = {**original, "lfg_rewards": [], "pvp_match_rewards": [{"type": 0}]}
        classify_instance_rewards(pvp)
        self.assertEqual(pvp["findings"], ["other"])
        for field, value in (("offer_reference", True), ("disabled", True), ("objectives", [12]),
                             ("relations", [("npc_end", {})]), ("lfg_rewards", [])):
            with self.subTest(field=field):
                record = {**original, field: value}
                classify_instance_rewards(record)
                self.assertEqual(record["findings"], original["findings"])

    def test_retired_routes_require_matching_historical_record_and_no_offer(self):
        baseline = {"id": 31519, "quest_info": 85, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "quest_turn_in_route_untraced", "other"]}
        record = baseline.copy()
        classify_retired_route(record)
        self.assertEqual(record["retired_route"], "Pandaria Challenge Mode season")
        self.assertEqual(record["findings"], ["other"])
        for field, value in (("offer_reference", True), ("disabled", True), ("id", 1), ("quest_info", 0)):
            with self.subTest(field=field):
                record = {**baseline, field: value}
                classify_retired_route(record)
                self.assertEqual(record["findings"], baseline["findings"])


if __name__ == "__main__":
    unittest.main()

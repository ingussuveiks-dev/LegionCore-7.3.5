from pathlib import Path
import sys
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "research"))

from audit_level_quests import (
    Audit, LEGACY_ZERO_OBJECTIVES, audit_prerequisites, classify_instance_rewards, classify_retired_route,
    lfg_reward_sources, pvp_reward_sources, quest_prerequisites, scenario_reward_sources,
)


class InstanceRewardAuditTest(unittest.TestCase):
    def test_manaforge_credit_requires_the_console_and_both_crystal_gates(self):
        audit = Audit.__new__(Audit)
        console = {"type": 2, "Data3": 8036, "ScriptName": "go_manaforge_control_console"}
        audit.objects = {183770: console}
        audit.creatures = {20209: {"ScriptName": "npc_manaforge_control_console"}}
        placement = {"guid": 9991, "map": 530, "zoneId": 3523, "spawnMask": 1}
        audit.spawns = {"go": {183770: [placement]}}
        option = {"OptionBroadcastTextID": 18119, "ActionMenuID": 0}
        audit.gossip_options = {(8036, 0): option}
        crystal = {"Type": 1, "ObjectID": 29366, "Amount": 1}
        audit.objectives = {10299: [crystal], 10329: [crystal]}
        scryer_crystal = {"ElseGroup": 1, "ConditionTypeOrReference": 2, "ConditionValue1": 29366, "ConditionValue2": 1}
        audit.conditions = {(15, 8036, 0, 0): [
            {"ElseGroup": 0, "ConditionTypeOrReference": 2, "ConditionValue1": 29366, "ConditionValue2": 1},
            {"ElseGroup": 0, "ConditionTypeOrReference": 9, "ConditionValue1": 10299},
            scryer_crystal,
            {"ElseGroup": 1, "ConditionTypeOrReference": 9, "ConditionValue1": 10329},
        ]}
        audit.e = SimpleNamespace(linked_object_symbols=lambda symbols: len(symbols) == 3)
        audit.record_script = lambda name: None
        aldor = (10299, 258235, 20209, 1)
        scryers = (10329, 262308, 20209, 1)
        self.assertEqual(audit.netherstorm_manaforge_credit(*aldor)["console"], [183770, 9991])
        self.assertEqual(audit.netherstorm_manaforge_credit(*scryers)["item"], 29366)
        self.assertIsNone(audit.netherstorm_manaforge_credit(10299, 262308, 20209, 1))
        for row, field, wrong in ((console, "ScriptName", ""), (placement, "guid", 9992),
                                  (option, "ActionMenuID", 8036), (crystal, "ObjectID", 29397),
                                  (scryer_crystal, "ElseGroup", 0)):
            with self.subTest(field=field):
                old = row[field]
                row[field] = wrong
                self.assertIsNone(audit.netherstorm_manaforge_credit(*aldor))
                row[field] = old
        audit.e.linked_object_symbols = lambda symbols: False
        self.assertIsNone(audit.netherstorm_manaforge_credit(*scryers))

    def test_outland_item_cleanup_requires_both_roles_and_the_native_packet_handlers(self):
        audit = Audit.__new__(Audit)
        item = 29513
        audit.items = {item: ["Staff of the Dreghood Elders", 0]}
        audit.item_basics = {item: 12}
        audit.e = SimpleNamespace(linked_object_symbols=lambda symbols: len(symbols) == 4)
        items = [(item, "provided", 1), (item, "objective", 1)]
        objectives = [{"linked_creature_credit": {"item": item}}]
        link = audit.outland_provided_item_cleanup(10369, item, items, objectives, 0, 0)
        self.assertEqual((link["abandonment_quantity"], link["reward_quantity"]), (1, 1))
        for unsupported in ((items[:1], objectives, 0, 0), (items, [], 0, 0), (items, objectives, 1, 0),
                            (items, objectives, 0, 16), (items + [(item, "extra_drop", 2)], objectives, 0, 0)):
            self.assertIsNone(audit.outland_provided_item_cleanup(10369, item, *unsupported))
        audit.e.linked_object_symbols = lambda symbols: False
        self.assertIsNone(audit.outland_provided_item_cleanup(10369, item, items, objectives, 0, 0))

    def test_outland_transform_credit_requires_the_real_target_and_linked_handler(self):
        routes = (
            ((10190, 261207, 19595, 10, 28369), 3523, 19578, 23686, 18879, 21348, [34219, 6, 0, 0, 0, 0, 0, 0, 25, 0]),
            ((10255, 252821, 16992, 1, 23337), 3483, 16991, 13249, 16880, 12277, [34665, 3, 0, 0, 0, 0, 0, 0, 25, 0]),
            ((10369, 261656, 20680, 1, 29513), 3483, 19361, 22790, 19354, 22767, [35460, 6, 1, 0, 0, 35463, 0, 0, 6, 0]),
            ((10426, 253250, 20983, 10, 29818), 3523, 20871, 27207, 20774, 26933, [35772, 3, 0, 0, 0, 0, 0, 0, 25, 38]),
        )
        for key, zone, giver, giver_spawn, original, original_spawn, effect in routes:
            with self.subTest(quest=key[0]):
                quest, _, credit, _, item = key
                spell = effect[0]
                audit = Audit.__new__(Audit)
                audit.creatures = {giver: {}, original: {"ScriptName": "mob_phase_hunter", "AIName": "SmartAI"}, credit: {}}
                audit.spawns = {"npc": {giver: [{"guid": giver_spawn, "map": 530, "zoneId": zone, "spawnMask": 1}],
                                        original: [{"guid": original_spawn, "map": 530, "zoneId": zone, "spawnMask": 1}]}}
                audit.relations = {quest: [{"kind": kind, "id": giver} for kind in ("npc_start", "npc_end")]}
                audit.spells = {spell}
                audit.effects = {spell: [effect]}
                audit.item_effects = {item: [[item, spell, 0, 0]]}
                audit.spell_scripts = {34665: [{"spell_id": 34665, "ScriptName": "spell_q10255_administer_antidote"}]}
                condition = dict(ElseGroup=0, ConditionTypeOrReference=31, ConditionTarget=1,
                                 ConditionValue1=3, ConditionValue2=original, ConditionValue3=0, NegativeCondition=0)
                audit.conditions = {(17, 0, spell, 0): [condition]}
                if quest == 10369:
                    active = dict(condition, ConditionTypeOrReference=9, ConditionTarget=0, ConditionValue1=quest, ConditionValue2=0)
                    audit.conditions[17, 0, spell, 0].append(active)
                if quest in (10369, 10426):
                    preserve_combat = int(quest == 10369)
                    action = dict(id=2, link=0, event_type=8, event_phase_mask=0, event_chance=100, event_flags=0, event_param1=spell,
                                  action_type=36, action_param1=credit, action_param2=preserve_combat, action_param3=preserve_combat,
                                  target_type=1, Difficulties="")
                    audit.smart = {(0, original): [action]}
                linked = []
                audit.e = SimpleNamespace(linked_object_symbols=lambda symbols: linked.extend(symbols) or True)
                audit.record_script = lambda name: None

                evidence = audit.outland_transform_credit(*key)
                self.assertEqual(evidence["giver"], [giver, giver_spawn])
                self.assertEqual(evidence["source_placements"], [original_spawn])
                self.assertEqual(evidence["transformed_actor"], credit)
                self.assertEqual(len(linked), 3 if quest in (10369, 10426) else 2)

                audit.e.linked_object_symbols = lambda symbols: False
                self.assertIsNone(audit.outland_transform_credit(*key))
                audit.e.linked_object_symbols = lambda symbols: True
                condition["ConditionValue2"] = credit
                self.assertIsNone(audit.outland_transform_credit(*key))
                condition["ConditionValue2"] = original
                if quest == 10369:
                    action["action_param3"] = 0
                    self.assertIsNone(audit.outland_transform_credit(*key))
                    action["action_param3"] = 1
                    active["ElseGroup"] = 1
                    self.assertIsNone(audit.outland_transform_credit(*key))
                    active["ElseGroup"] = 0
                if quest == 10426:
                    action["action_param1"] = original
                    self.assertIsNone(audit.outland_transform_credit(*key))
                    action["action_param1"] = credit
                audit.spawns["npc"][original][0]["spawnMask"] = 0
                self.assertIsNone(audit.outland_transform_credit(*key))

    def test_lost_isles_credit_requires_the_linked_handler_and_matching_live_inputs(self):
        examples = (
            ((24671, 266420, 38117, 10, 52712), 38111, 71170, 0,
             "npc_wild_clucker", "?SpellHit@npc_wild_cluckerAI@npc_wild_clucker@@"),
            ((24864, 265690, 38413, 12, 50602), 38412, 71914, 71917,
             "npc_naga_hatchling", "?OnSpellClick@npc_naga_hatchlingAI@npc_naga_hatchling@@"),
        )
        for key, entry, spell, click, script, symbol in examples:
            with self.subTest(quest=key[0]):
                audit = Audit.__new__(Audit)
                audit.e = SimpleNamespace(linked_object_symbols=lambda symbols:
                    symbols == ((symbol, ("scripts:lost_isles.obj", "lost_isles.obj")),))
                audit.cpp_names = set()
                audit.creatures = {entry: {"ScriptName": script}}
                spawn = {"map": "648", "spawnMask": "1"}
                audit.spawns = {"npc": {entry: [spawn]}}
                audit.spells = {spell, click}
                audit.item_effects = {key[4]: [(key[4], spell, 0, 0)]}
                audit.spell_click = {entry: [{"spell_id": str(click)}]} if click else {}
                traced = audit.lost_isles_script_credit(*key)
                self.assertEqual(traced["actors"], [entry])
                self.assertEqual(traced["linked_handler"], symbol)
                self.assertIsNone(audit.lost_isles_script_credit(*key[:3], key[3] + 1, key[4]))
                self.assertIsNone(audit.lost_isles_script_credit(*key[:4], 0))
                if click:
                    saved_click = audit.spell_click.pop(entry)
                    self.assertIsNone(audit.lost_isles_script_credit(*key))
                    audit.spell_click[entry] = saved_click
                spawn["map"] = "1"
                self.assertIsNone(audit.lost_isles_script_credit(*key))
                spawn["map"] = "648"
                audit.creatures[entry]["ScriptName"] = ""
                self.assertIsNone(audit.lost_isles_script_credit(*key))
                audit.creatures[entry]["ScriptName"] = script
                audit.e.linked_object_symbols = lambda symbols: False
                self.assertIsNone(audit.lost_isles_script_credit(*key))

    def test_aquantion_requires_native_lock_cast_altar_and_linked_summon(self):
        audit = Audit.__new__(Audit)
        audit.cpp_names = set()
        audit.creatures = {16292: {}}
        audit.objects = {181157: {"type": "10", "Data0": "1637", "Data1": "9174", "Data2": "0",
                                 "ScriptName": "go_aquantion_altar"}}
        audit.spawns = {"go": {181157: [{"guid": "11750", "map": "530", "zoneId": "3433", "spawnMask": "1"}]}}
        audit.item_effects = {22675: [[22675, 28226, 0, 0]]}
        audit.effects = {28226: [[28226, 33, 0, 0, 0, 0, 1, 0, 23, 0]]}
        audit.spell_scripts = {28226: [{"ScriptName": "spell_aquantion_medallions"}]}
        objects = ("scripts:zone_ghostlands.obj", "zone_ghostlands.obj")
        audit.e = SimpleNamespace(linked_object_symbols=lambda symbols: symbols == (
            ("?CanOpen@go_aquantion_altar@", objects),
            ("?OnOpened@go_aquantion_altar@", objects),
            ("?UpdateAI@go_aquantion_altar@", objects)))
        key = (9174, 259168, 16292, 1, 22675)
        traced = audit.ghostlands_aquantion_credit(*key)
        self.assertEqual(traced["altar"], [181157, 11750])
        self.assertEqual(traced["summoned_actor"], 16292)
        for row, field, invalid in ((audit.objects[181157], "Data0", "0"),
                                    (audit.objects[181157], "Data2", "9980"),
                                    (audit.spawns["go"][181157][0], "guid", "9980"),
                                    (audit.spell_scripts[28226][0], "ScriptName", ""),
                                    (audit.effects[28226][0], 8, 25)):
            saved, row[field] = row[field], invalid
            self.assertIsNone(audit.ghostlands_aquantion_credit(*key))
            row[field] = saved
        audit.e.linked_object_symbols = lambda symbols: False
        self.assertIsNone(audit.ghostlands_aquantion_credit(*key))

    def test_kodo_roundup_requires_real_wild_actors_smeed_and_linked_inspection(self):
        audit = Audit.__new__(Audit)
        audit.cpp_names = set()
        script = "npc_aged_dying_ancient_kodo"
        audit.creatures = {entry: {"ScriptName": script} for entry in (4700, 4701, 4702, 11627)}
        audit.spells = {18153, 18172, 18377, 18362}
        audit.item_effects = {13892: [[13892, 18153, 0, 0]]}
        audit.relations = {5561: [{"kind": "npc_start", "id": "11596"}, {"kind": "npc_end", "id": "11596"}]}
        placement = {"map": "1", "zoneId": "405", "spawnMask": "1"}
        audit.spawns = {"npc": {entry: [dict(placement, guid=str(entry + 100000))] for entry in (4700, 4701, 4702)}}
        audit.spawns["npc"][11596] = [dict(placement, guid="173285")]
        objects = ("scripts:zone_desolace.obj", "zone_desolace.obj")
        audit.e = SimpleNamespace(linked_object_symbols=lambda symbols: symbols == (
            ("?SpellHit@npc_aged_dying_ancient_kodoAI@", objects),
            ("?OnGossipHello@npc_aged_dying_ancient_kodo@@", objects)))
        key = (5561, 258025, 11627, 3, 13892)
        traced = audit.desolace_kodo_roundup_credit(*key)
        self.assertEqual(traced["receiver"], [11596, 173285])
        self.assertEqual(traced["actors"], {4700: [104700], 4701: [104701], 4702: [104702]})
        self.assertIsNone(audit.desolace_kodo_roundup_credit(*key[:3], 2, key[4]))
        for rows, field, invalid in ((audit.item_effects[13892][0], 2, 1),
                                     (audit.spawns["npc"][4701][0], "zoneId", "14"),
                                     (audit.spawns["npc"][11596][0], "guid", "1234"),
                                     (audit.creatures[11627], "ScriptName", "")):
            saved, rows[field] = rows[field], invalid
            self.assertIsNone(audit.desolace_kodo_roundup_credit(*key))
            rows[field] = saved
        audit.e.linked_object_symbols = lambda symbols: False
        self.assertIsNone(audit.desolace_kodo_roundup_credit(*key))

    def test_second_sight_requires_the_matching_aura_phased_actors_and_linked_credit(self):
        audit = Audit.__new__(Audit)
        script = "npc_100874_illidari_enforcer_dh_questline"
        symbol = "?UpdateAI@npc_100874_illidari_enforcer_dh_questlineAI@npc_100874_illidari_enforcer_dh_questline@@"
        audit.e = SimpleNamespace(linked_object_symbols=lambda symbols: symbols == ((symbol, "zone_durotar.obj"),))
        audit.cpp_names = set()
        audit.creatures = {100874: {"ScriptName": script}}
        giver = {"guid": "350938", "map": "1", "zoneId": "14", "areaId": "4982", "spawnMask": "1", "PhaseId": "7531"}
        actor = dict(giver, guid="350939")
        audit.spawns = {"npc": {100873: [giver], 100874: [actor]}}
        audit.relations = {40982: [{"kind": "npc_start", "id": "100873"}, {"kind": "npc_end", "id": "100873"}]}
        audit.phase_defs = {(14, 3): {"phaseId": "7531"}}
        audit.spells = {188501}
        audit.effects = {188501: [[188501, 6, 2, 0, 0, 0, 1173, 0, 1, 0]]}
        key = (40982, 281587, 102563, 1)
        traced = audit.durotar_second_sight_credit(*key)
        self.assertEqual(traced["spell"], 188501)
        self.assertEqual(traced["placements"], {100873: [350938], 100874: [350939]})
        self.assertIsNone(audit.durotar_second_sight_credit(*key[:3], 2))
        actor["PhaseId"] = "0"
        self.assertIsNone(audit.durotar_second_sight_credit(*key))
        actor["PhaseId"] = "7531"
        audit.effects[188501][0][8] = 25
        self.assertIsNone(audit.durotar_second_sight_credit(*key))
        audit.effects[188501][0][8] = 1
        audit.e.linked_object_symbols = lambda symbols: False
        self.assertIsNone(audit.durotar_second_sight_credit(*key))

    def test_wild_mine_cart_credit_requires_live_boarding_and_exit_bindings(self):
        audit = Audit.__new__(Audit)
        audit.cpp_names = set()
        audit.relations = {25184: [{"kind": "npc_start", "id": "39341"}, {"kind": "npc_end", "id": "38124"}]}
        audit.creatures = {39341: {"ScriptName": "npc_lost_isles_mine_cart_offer"},
                           39329: {"ScriptName": "npc_lost_isles_mine_cart"}}
        audit.smart = {}
        audit.spawns = {"npc": {39341: [{"guid": "242666", "map": "648", "spawnMask": "1", "phaseMask": "16384"}],
                                38124: [{"guid": "242693", "map": "648", "spawnMask": "1", "phaseMask": "32768"}]}}
        audit.spell_destinations = {73746: {"target_map": "648"}}
        audit.spell_area_by_spell = {73756: [{"area": "4720", "autocast": "1", "quest_start": "25184",
                                           "quest_start_status": "66", "quest_end": "25265", "quest_end_status": "43"}]}
        audit.spell_scripts = {73746: [{"ScriptName": "spell_lost_isles_summon_mine_cart"}],
                               73755: [{"ScriptName": "spell_lost_isles_mine_cart_exit"}]}
        audit.effects = {73759: [[73759, 140, 0, 0, 0, 73746, 0, 0, 25, 0]],
                         73746: [[73746, 28, 0, 0, 0, 0, 39329, 827, 46, 0]],
                         73755: [[73755, 90, 1, 0, 0, 0, 39335, 0, 92, 0]]}
        audit.e = SimpleNamespace(linked_object_symbols=lambda symbols: len(symbols) == 4)
        key = (25184, 265596, 39335, 1)
        self.assertEqual(audit.lost_isles_mine_cart_credit(*key)["vehicle"], 39329)
        audit.smart[(0, 39341)] = [{"event_type": "19", "event_param1": "25184", "action_type": "62"}]
        self.assertIsNone(audit.lost_isles_mine_cart_credit(*key))
        audit.smart.clear()
        exit_binding = audit.spell_scripts.pop(73755)
        self.assertIsNone(audit.lost_isles_mine_cart_credit(*key))
        audit.spell_scripts[73755] = exit_binding
        audit.effects[73755][0][8] = 1
        self.assertIsNone(audit.lost_isles_mine_cart_credit(*key))
        audit.effects[73755][0][8] = 92
        audit.e.linked_object_symbols = lambda symbols: False
        self.assertIsNone(audit.lost_isles_mine_cart_credit(*key))

    def test_removed_quest_groups_leave_new_offers_and_item_findings_visible(self):
        examples = (
            (9, (6,)), (440, (10, 32, 110, 113, 162)), (357, (4267,)), (1517, (2202,)),
            (-263, (26, 27, 28, 29, 30, 31, 272)),
            (12, (39, 61)), (85, (374, 404, 426)), (14, (809,)),
        )
        for category, quests in examples:
            for quest in quests:
                with self.subTest(quest=quest):
                    original = {
                        "id": quest, "sort": category, "disabled": False, "offer_reference": False,
                        "findings": ["item_acquisition_untraced", "quest_start_route_untraced"],
                    }
                    retired = original.copy()
                    classify_retired_route(retired)
                    self.assertIn("retired_route", retired)
                    self.assertEqual(retired["findings"], ["item_acquisition_untraced"])
                    for active in (dict(original, offer_reference=True), dict(original, sort=0)):
                        classify_retired_route(active)
                        self.assertNotIn("retired_route", active)
                        self.assertEqual(active["findings"], original["findings"])

    def test_retired_item_offers_require_the_original_starters_and_no_live_route(self):
        examples = (
            (361, 85, (2839,)), (460, 130, (3317,)), (830, 14, (4881,)),
            (1148, 400, (5877,)), (1480, 405, (6766, 20310)), (7761, 1583, (18987,)),
        )
        for quest, category, entries in examples:
            with self.subTest(quest=quest):
                starters = [{"entry": entry, "role": "starter"} for entry in entries]
                original = {"id": quest, "sort": category, "disabled": False, "offer_reference": True,
                            "items": starters, "findings": ["item_acquisition_untraced", "quest_turn_in_route_untraced"]}
                retired = original.copy()
                classify_retired_route(retired)
                self.assertIn("retired_route", retired)
                self.assertTrue(retired["offer_reference"])
                self.assertEqual(retired["findings"], ["item_acquisition_untraced"])
                for alternate in (
                    {"sort": 0}, {"items": [{"entry": 1, "role": "starter"}]},
                    {"relations": [("npc_start", {"entry": 1})]},
                    {"self_turnin_predecessors": [quest + 1]},
                    {"quest_spells": [(1, 150)]},
                    *({"items": [{**starters[0], source: [1]}, *starters[1:]]}
                      for source in ("loot_routes", "vendors", "reward_quests", "create_item_effects",
                                     "smart_add_item", "object_markers")),
                ):
                    active = {**original, **alternate}
                    classify_retired_route(active)
                    self.assertNotIn("retired_route", active)
                    self.assertEqual(active["findings"], original["findings"])

    def test_retired_blocked_route_keeps_other_findings_and_requires_exact_disabled_predecessor(self):
        prerequisites = [{"quest": 6543, "status": "status_not_none", "disabled": True}]
        original = {"id": 6546, "sort": 331, "disabled": False, "offer_reference": True,
                    "prerequisites": prerequisites, "findings": ["previous_quest_disabled", "quest_start_route_untraced"]}
        retired = original.copy()
        classify_retired_route(retired)
        self.assertIn("retired_route", retired)
        self.assertEqual(retired["findings"], ["quest_start_route_untraced", "retired_prerequisite_route"])
        for variant in (dict(original, sort=405), dict(original, id=5421),
                        dict(original, prerequisites=[dict(prerequisites[0], disabled=False)]),
                        dict(original, prerequisites=[*prerequisites, {"quest": 6542, "status": "rewarded", "disabled": False}])):
            classify_retired_route(variant)
            self.assertNotIn("retired_route", variant)
            self.assertIn("previous_quest_disabled", variant["findings"])

    def test_retired_branch_requires_all_documented_disabled_predecessors(self):
        prerequisites = [{"quest": quest, "status": "rewarded", "disabled": True} for quest in (203, 204)]
        record = {"id": 574, "sort": 33, "disabled": False, "offer_reference": False,
                  "prerequisites": prerequisites, "findings": ["previous_quest_disabled"]}
        retired = record.copy()
        classify_retired_route(retired)
        self.assertEqual(retired["findings"], ["retired_prerequisite_route"])
        for variant in (prerequisites[:1], [prerequisites[0], dict(prerequisites[1], disabled=False)],
                        [prerequisites[0], dict(prerequisites[1], quest=205)]):
            candidate = dict(record, prerequisites=variant)
            classify_retired_route(candidate)
            self.assertEqual(candidate["findings"], ["previous_quest_disabled"])

    def test_prerequisites_include_direct_and_reverse_links_with_native_status(self):
        quests = {6541: {}, 13612: {}, 28493: {}, 28876: {}, 30000: {"RewardNextQuest": 13612}}
        addons = {
            6541: {"NextQuestID": 13612}, 13612: {"PrevQuestID": 6541},
            28493: {"NextQuestID": 13612}, 28876: {"NextQuestID": -13612},
            30000: {"PrevQuestID": 50000, "NextQuestID": 50000}, 50000: {"NextQuestID": 13612},
        }
        links = quest_prerequisites(quests, addons)
        self.assertEqual(links, {13612: {6541, 28493, -28876}})
        routes, finding = audit_prerequisites(links[13612], {6541})
        self.assertEqual(finding, "previous_quest_disabled_with_alternative")
        self.assertEqual(routes, [
            {"quest": 6541, "status": "rewarded", "disabled": True},
            {"quest": 28493, "status": "rewarded", "disabled": False},
            {"quest": 28876, "status": "status_not_none", "disabled": False},
        ])
        self.assertEqual(audit_prerequisites(links[13612], {6541, 28493, 28876})[1], "previous_quest_disabled")
        self.assertIsNone(audit_prerequisites(links[13612], set())[1])
        self.assertEqual(audit_prerequisites((), {6541}), ([], None))

    def test_retired_alternative_requires_the_archived_prerequisites_and_no_offer(self):
        prerequisites, finding = audit_prerequisites((2783, 2623), {2783})
        original = {"id": 2801, "sort": 4, "disabled": False, "offer_reference": False,
                    "prerequisites": prerequisites,
                    "findings": [finding, "quest_start_route_untraced", "item_acquisition_untraced"]}
        retired = original.copy()
        classify_retired_route(retired)
        self.assertIn("retired_route", retired)
        self.assertEqual(retired["findings"], ["item_acquisition_untraced", "retired_prerequisite_route"])
        for variant in (dict(original, offer_reference=True), dict(original, sort=8), dict(original, id=2802),
                        dict(original, prerequisites=prerequisites[:1]),
                        dict(original, prerequisites=[dict(prerequisites[0], status="status_not_none"), prerequisites[1]]),
                        dict(original, prerequisites=[prerequisites[0], dict(prerequisites[1], disabled=False)])):
            classify_retired_route(variant)
            self.assertNotIn("retired_route", variant)
            self.assertEqual(variant["findings"], original["findings"])

    def test_legacy_zero_objectives_require_exact_quest_row_type_actor_and_amount(self):
        for key, source in (((40373, 286169, 0, 100166, 0), 39687), ((42449, 284257, 1, 137621, 0), 42448)):
            self.assertEqual(LEGACY_ZERO_OBJECTIVES.get(key), source)
            for index in range(len(key)):
                changed = list(key)
                changed[index] += 1
                self.assertNotIn(tuple(changed), LEGACY_ZERO_OBJECTIVES)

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

    def test_retired_golden_lotus_routes_preserve_post_54_dailies(self):
        baseline = {"sort": 5840, "quest_info": 0, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "item_acquisition_untraced"]}
        for quest, kind in ((30639, "reputation storyline"), (30248, "elite dailies")):
            record = {**baseline, "id": quest}
            classify_retired_route(record)
            self.assertEqual(record["retired_route"], f"Golden Lotus {kind} before 5.4")
            self.assertEqual(record["findings"], ["item_acquisition_untraced"])
        for quest, sort in ((30240, 5840), (30261, 5840), (30277, 5840), (30306, 5840), (30639, 0)):
            record = {**baseline, "id": quest, "sort": sort}
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)

    def test_retired_eastern_kingdoms_routes_preserve_current_quest_ids(self):
        findings = ["quest_start_route_untraced", "item_acquisition_untraced"]
        for sort, old, current in (
            (44, (89, 122, 124, 126), 26520), (38, (217,), 26148), (132, (170, 233, 234), 24469),
            (12, (39, 61), 60), (85, (374, 404, 426), 25090), (85, (426,), 25004),
            (85, (356, 360, 366, 369, 371, 372, 405, 408, 409, 410, 411, 431, 445, 492), 24983),
            (85, (24984, 24985, 24986, 24987), 25006),
        ):
            for entry in old:
                record = {"id": entry, "sort": sort, "disabled": False, "offer_reference": False, "findings": findings}
                if_live = {**record, "offer_reference": True}
                classify_retired_route(record)
                classify_retired_route(if_live)
                self.assertIn("retired_route", record)
                self.assertEqual(record["findings"], ["item_acquisition_untraced"])
                self.assertNotIn("retired_route", if_live)
            live = {"id": current, "sort": sort, "disabled": False, "offer_reference": False, "findings": findings}
            classify_retired_route(live)
            self.assertNotIn("retired_route", live)

    def test_retired_ripple_paxton_and_liquid_stone_keep_loot_diagnostics(self):
        baseline = {"disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "loot_entry_has_no_object_template_link"]}
        for quest, sort in ((77, 47), (81, 1637), (345, 1519), (346, 1519), (347, 1519), (715, 3)):
            record = {**baseline, "id": quest, "sort": sort}
            live = {**record, "offer_reference": True}
            wrong_category = {**record, "sort": 0}
            classify_retired_route(record)
            self.assertIn("retired_route", record)
            self.assertEqual(record["findings"], ["loot_entry_has_no_object_template_link"])
            for unchanged in (live, wrong_category):
                classify_retired_route(unchanged)
                self.assertNotIn("retired_route", unchanged)
                self.assertEqual(unchanged["findings"], baseline["findings"])

    def test_retired_dustwallow_routes_preserve_the_released_onyxia_chain(self):
        baseline = {"sort": 15, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "object_template_points_to_different_quest"]}
        for quest in (1170, 1171, 1172, 1173):
            record = {**baseline, "id": quest}
            classify_retired_route(record)
            self.assertIn("retired_route", record)
            self.assertEqual(record["findings"], ["object_template_points_to_different_quest"])
            live_offer = {**baseline, "id": quest, "offer_reference": True}
            classify_retired_route(live_offer)
            self.assertNotIn("retired_route", live_offer)
        for quest in (27414, 27415, 27416, 27417, 27418):
            record = {**baseline, "id": quest}
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)

    def test_retired_scholomance_routes_require_no_current_offer(self):
        baseline = {"sort": 2057, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "objective_actor_or_credit_route_untraced"]}
        for quest in (5382, 27146):
            record = {**baseline, "id": quest}
            classify_retired_route(record)
            self.assertEqual(record["retired_route"], "Scholomance before the Mists of Pandaria revamp")
            self.assertEqual(record["findings"], ["objective_actor_or_credit_route_untraced"])
            live_offer = {**baseline, "id": quest, "offer_reference": True}
            classify_retired_route(live_offer)
            self.assertNotIn("retired_route", live_offer)

    def test_retired_priest_training_keeps_active_and_unclassified_priest_routes(self):
        baseline = {"sort": -262, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "objective_actor_or_credit_route_untraced"]}
        for quest in (5621, 5712, 8257, 9489, 9586, 10539):
            record = {**baseline, "id": quest}
            classify_retired_route(record)
            self.assertIn("retired_route", record)
            self.assertEqual(record["findings"], ["objective_actor_or_credit_route_untraced"])
        for values in ({"id": 9489, "offer_reference": True}, {"id": 9489, "sort": 0},
                       {"id": 5620}, {"id": 5713}, {"id": 40705}, {"id": 40938}):
            record = {**baseline, **values}
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)
            self.assertEqual(record["findings"], baseline["findings"])

    def test_retired_medal_rewards_use_exact_ids_and_preserve_new_reward_routes(self):
        baseline = {"sort": 0, "quest_info": 0, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "quest_turn_in_route_untraced"]}
        for quest, era in ((31498, "Pandaria"), (31651, "Pandaria"), (34533, "Draenor"), (34742, "Draenor")):
            record = {**baseline, "id": quest}
            classify_retired_route(record)
            self.assertEqual(record["retired_route"], f"{era} Challenge Mode medal rewards")
            self.assertEqual(record["findings"], [])
        for record in ({**baseline, "id": 34532}, {**baseline, "id": 34533, "direct_instance_reward": True}):
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)

    def test_retired_draenor_variants_keep_working_offers_and_objective_findings(self):
        baseline = {"disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "quest_turn_in_route_untraced",
                                 "objective_actor_or_credit_route_untraced"]}
        for quest, category in ((34213, -403), (36358, -403), (36570, -394), (40501, -344),
                                (33028, 6719), (33253, 6719), (33840, 6719), (33148, 6720), (33264, 6720), (33943, 6720),
                                (34004, 6721), (34006, 6721), (34008, 6721), (34684, 6662)):
            with self.subTest(quest=quest):
                retired = {**baseline, "id": quest, "sort": category}
                classify_retired_route(retired)
                self.assertIn("retired_route", retired)
                self.assertEqual(retired["findings"], ["objective_actor_or_credit_route_untraced"])
                for values in ({"offer_reference": True}, {"sort": 0}):
                    active = {**baseline, "id": quest, "sort": category, **values}
                    classify_retired_route(active)
                    self.assertNotIn("retired_route", active)
                    self.assertEqual(active["findings"], baseline["findings"])
        for quest, category in ((34217, -403), (33256, 6719), (33125, 6720), (33132, 6720),
                                (34683, 6662), (36801, 6662)):
            active = {**baseline, "id": quest, "sort": category}
            classify_retired_route(active)
            self.assertNotIn("retired_route", active)
            self.assertEqual(active["findings"], baseline["findings"])


    def test_retired_winter_storm_variants_preserve_the_released_faction_chain(self):
        baseline = {"disabled": False, "sort": 7541, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "objective_actor_or_credit_route_untraced"]}
        for quest in (44922, 44940):
            retired = {**baseline, "id": quest}
            classify_retired_route(retired)
            self.assertIn("retired_route", retired)
            self.assertEqual(retired["findings"], ["objective_actor_or_credit_route_untraced"])
            offered = {**baseline, "id": quest, "offer_reference": True}
            classify_retired_route(offered)
            self.assertNotIn("retired_route", offered)
            self.assertEqual(offered["findings"], baseline["findings"])
        for quest in (38342, 38412, 38617, 38618, 38414):
            released = {**baseline, "id": quest}
            classify_retired_route(released)
            self.assertNotIn("retired_route", released)
            self.assertEqual(released["findings"], baseline["findings"])

    def test_retired_level_100_bonus_events_preserve_legion_weeklies(self):
        baseline = {"sort": -409, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "objective_actor_or_credit_route_untraced"]}
        for quest in (39020, 39021, 39033, 39034, 39040, 39041, 40792):
            with self.subTest(quest=quest):
                retired = {**baseline, "id": quest}
                classify_retired_route(retired)
                self.assertEqual(retired["retired_route"], "Warlords bonus events at Seer Kazal")
                self.assertEqual(retired["findings"], ["objective_actor_or_credit_route_untraced"])
        for quest in (44164, 44166, 44167, 44171, 44172, 44173, 44174, 45799):
            active = {**baseline, "id": quest}
            classify_retired_route(active)
            self.assertNotIn("retired_route", active)

    def test_retired_sealing_fate_honor_preserves_other_payment_routes(self):
        baseline = {"sort": 0, "disabled": False, "offer_reference": False, "findings": ["quest_start_route_untraced"]}
        for quest in (36057, 37458, 37459):
            route = {**baseline, "id": quest}
            classify_retired_route(route)
            self.assertEqual(route["retired_route"], "Warlords Sealing Fate purchases using Honor Points")
            self.assertEqual(route["findings"], [])
        restored = {**baseline, "id": 36057, "offer_reference": True}
        classify_retired_route(restored)
        self.assertNotIn("retired_route", restored)
        for quest in (36054, 36055, 36056, 36058, 37452, 37453, 37454, 37455, 37456, 37457):
            route = {**baseline, "id": quest}
            classify_retired_route(route)
            self.assertNotIn("retired_route", route)

    def test_retired_pandaria_profession_variants_preserve_item_offers(self):
        baseline = {"disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced", "quest_turn_in_route_untraced"]}
        for quest, zone in ((32105, 5931), (32630, 6590)):
            retired = {**baseline, "id": quest, "sort": zone}
            classify_retired_route(retired)
            self.assertEqual(retired["findings"], [])
            active = {**baseline, "id": quest, "sort": zone, "offer_reference": True}
            classify_retired_route(active)
            self.assertNotIn("retired_route", active)
        ledger = {**baseline, "id": 31805, "sort": 5931}
        classify_retired_route(ledger)
        self.assertNotIn("retired_route", ledger)

    def test_saylanna_beta_introduction_does_not_cover_live_lunarwing_quests(self):
        baseline = {"sort": 7558, "disabled": False, "offer_reference": False,
                    "findings": ["quest_start_route_untraced"]}
        beta = {**baseline, "id": 39032}
        classify_retired_route(beta)
        self.assertEqual(beta["retired_route"], "Val'sharah beta introduction at Azalea")
        for quest in (38862, 38889, 40220, 40221):
            live = {**baseline, "id": quest}
            classify_retired_route(live)
            self.assertNotIn("retired_route", live)
        actual_offer = {**baseline, "id": 39032, "offer_reference": True}
        classify_retired_route(actual_offer)
        self.assertNotIn("retired_route", actual_offer)

    def test_retired_classic_variants_preserve_a_real_offer_and_the_thunderfury_successor(self):
        findings = ["quest_start_route_untraced", "item_acquisition_untraced"]
        for quest, category in ((6702, -162), (6704, -162), (6706, -162), (6708, -162),
                                (6062, -261), (6067, -261), (6081, -261), (6082, -261),
                                (6083, -261), (7561, -344)):
            with self.subTest(quest=quest):
                record = {"id": quest, "sort": category, "disabled": False, "offer_reference": False,
                          "findings": findings}
                retired = dict(record)
                classify_retired_route(retired)
                self.assertIn("retired_route", retired)
                self.assertEqual(retired["findings"], ["item_acquisition_untraced"])
                for hypothetical in ({**record, "offer_reference": True}, {**record, "sort": 0}):
                    classify_retired_route(hypothetical)
                    self.assertNotIn("retired_route", hypothetical)
                    self.assertEqual(hypothetical["findings"], findings)
        current = {"id": 7787, "sort": -344, "disabled": False, "offer_reference": False, "findings": findings}
        classify_retired_route(current)
        self.assertNotIn("retired_route", current)

    def test_retired_events_and_ragefire_preserve_current_routes_and_new_evidence(self):
        findings = ["quest_start_route_untraced", "giver_or_receiver_placement_untraced"]
        rows = {1: (25199, 25212, 25229, 25283, 25285, 25287, 25289, 25295, 25393, 25500),
                14: (25444, 25446, 25461, 25470, 25480, 25495, 26951),
                393: (25445,), 2437: (26858, 31035), 719: (26881, 26882, 26898),
                1581: (28004, 28005), 718: (28006, 28007), 209: (28008, 28009),
                717: (28012,), 721: (28013,)}
        for sort, quests in rows.items():
            for quest in quests:
                with self.subTest(quest=quest):
                    record = {"id": quest, "sort": sort, "disabled": False,
                              "offer_reference": False, "findings": findings}
                    retired = dict(record)
                    classify_retired_route(retired)
                    self.assertIn("retired_route", retired)
                    self.assertEqual(retired["findings"], ["giver_or_receiver_placement_untraced"])
                    for changed in ({**record, "offer_reference": True}, {**record, "sort": 0}):
                        classify_retired_route(changed)
                        self.assertNotIn("retired_route", changed)
        for quest, sort in ((24469, 132), (24755, 14), (26897, 719),
                            (30982, 2437), (31034, 2437), (31036, 2437)):
            record = {"id": quest, "sort": sort, "disabled": False,
                      "offer_reference": False, "findings": findings}
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)
            self.assertEqual(record["findings"], findings)

    def test_retired_regional_introductions_leave_current_routes_and_new_offers_visible(self):
        findings = ["quest_start_route_untraced", "objective_actor_or_credit_route_untraced"]
        base = {"disabled": False, "offer_reference": False, "findings": findings}
        for quest, sort in ((26874, 718), (26379, 148), (26412, 33), (26764, 33),
                            (26837, 5287), (26839, 5287), (24521, 4737), (25902, 4737), (28606, 4737),
                            (807, 14), (820, 14), (827, 14), (828, 14), (829, 14),
                            (831, 14), (832, 14), (842, 14), (924, 14), (926, 14),
                            (24860, 4720), (24935, 4720), (24936, 4720), (25124, 4720),
                            (25225, 4720), (25231, 4720), (25903, 4720)):
            with self.subTest(quest=quest):
                record = {**base, "id": quest, "sort": sort}
                retired = dict(record)
                classify_retired_route(retired)
                self.assertIn("retired_route", retired)
                self.assertEqual(retired["findings"], ["objective_actor_or_credit_route_untraced"])
                for changed in ({**record, "offer_reference": True}, {**record, "sort": 0}):
                    classify_retired_route(changed)
                    self.assertNotIn("retired_route", changed)
                    self.assertEqual(changed["findings"], findings)
        for quest, sort in ((26870, 718), (26878, 718), (13601, 148), (26399, 33), (26400, 33), (28607, 4737),
                            (25165, 14), (25167, 14), (25261, 14), (25262, 14), (25263, 14), (25264, 14),
                            (24671, 4720), (24864, 4720), (25265, 4720), (25266, 14), (25267, 1637), (25648, 14)):
            record = {**base, "id": quest, "sort": sort}
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)
            self.assertEqual(record["findings"], findings)

    def test_retired_mulgore_records_preserve_current_routes(self):
        findings = ["quest_start_route_untraced", "item_acquisition_untraced"]
        base = {"sort": 215, "disabled": False, "offer_reference": False, "findings": findings}
        for quest in (746, 748, 754, 756, 758, 759, 760, 764, 765, 775, 776, 854, 14436, 14439, 14440, 14454,
                      24443, 24444, 24445, 24446, 24447, 24464, 24465, 24466, 24481, 24482, 24485):
            with self.subTest(quest=quest):
                record = {**base, "id": quest}
                retired = dict(record)
                classify_retired_route(retired)
                self.assertIn("retired_route", retired)
                self.assertEqual(retired["findings"], ["item_acquisition_untraced"])
                offered = {**record, "offer_reference": True}
                classify_retired_route(offered)
                self.assertNotIn("retired_route", offered)
        for quest in (749, 751, 20440, 24440, 24441, 24456, 24523, 24524, 24550, 24852, 24861, 26179, 26180):
            record = {**base, "id": quest}
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)
            self.assertEqual(record["findings"], findings)

    def test_retired_nerzhul_challenge_still_reports_a_live_offer(self):
        findings = ["quest_start_route_untraced", "quest_turn_in_route_untraced", "objective_actor_or_credit_route_untraced"]
        base = {"id": 37263, "quest_info": 85, "disabled": False, "offer_reference": False, "findings": findings}
        retired = dict(base)
        classify_retired_route(retired)
        self.assertEqual(retired["retired_route"], "Draenor Challenge Mode season")
        self.assertEqual(retired["findings"], ["objective_actor_or_credit_route_untraced"])

        for override in ({"offer_reference": True}, {"quest_info": 0}, {"id": 37152}):
            active = {**base, **override}
            classify_retired_route(active)
            self.assertNotIn("retired_route", active)
            self.assertEqual(active["findings"], findings)

    def test_retired_draenor_ring_preserves_independent_quests_and_known_offers(self):
        findings = ["quest_start_route_untraced", "quest_turn_in_route_untraced", "item_acquisition_untraced"]
        baseline = {"sort": -344, "disabled": False, "offer_reference": False, "findings": findings}
        for quest in (35988, 36014, 37838, 37839, 37840, 39000, 39003, 39697):
            with self.subTest(quest=quest):
                retired = {**baseline, "id": quest}
                classify_retired_route(retired)
                self.assertEqual(retired["retired_route"], "Warlords of Draenor legendary ring")
                self.assertEqual(retired["findings"], ["item_acquisition_untraced"])
                active = {**baseline, "id": quest, "offer_reference": True}
                classify_retired_route(active)
                self.assertNotIn("retired_route", active)
                self.assertEqual(active["findings"], findings)
        for quest in (38274, 39576, 40501):
            other = {**baseline, "id": quest}
            classify_retired_route(other)
            self.assertNotEqual(other.get("retired_route"), "Warlords of Draenor legendary ring")

    def test_retired_brawler_card_pairs_preserve_later_brawler_quests(self):
        findings = ["quest_start_route_untraced", "quest_turn_in_route_untraced", "objective_actor_or_credit_route_untraced"]
        base = {"sort": -399, "disabled": False, "offer_reference": False, "findings": findings}
        for quest in (32836, 32837, 32846, 32847, 32858, 32859):
            with self.subTest(quest=quest):
                retired = {**base, "id": quest}
                classify_retired_route(retired)
                self.assertEqual(retired["retired_route"], "Pre-Legion Brawler's Guild challenge-card quests")
                self.assertEqual(retired["findings"], ["objective_actor_or_credit_route_untraced"])
                for override in ({"offer_reference": True}, {"sort": 0}):
                    active = {**base, "id": quest, **override}
                    classify_retired_route(active)
                    self.assertNotIn("retired_route", active)
                    self.assertEqual(active["findings"], findings)
        for quest in (36702, 45111, 45162, 45312):
            record = {**base, "id": quest}
            classify_retired_route(record)
            self.assertNotIn("retired_route", record)


if __name__ == "__main__":
    unittest.main()

"""Read-only Legion 7.3.5 quest evidence. Flags are investigation candidates."""
import argparse
from collections import Counter, defaultdict
import csv
from functools import cache
import hashlib
import json
from pathlib import Path
import re
import struct

from audit_spell_visuals import Table


ROOT = Path(__file__).resolve().parents[2]
OBJECTIVES = ("kill_or_credit", "item", "gameobject", "talk", "currency", "learn_spell",
              "min_reputation", "max_reputation", "money", "player_kills", "area_trigger",
              "pet_trainer", "defeat_battle_pet", "pet_battle_victories", "criteria_tree",
              "task_in_zone", "have_currency", "obtain_currency")
LOOT_SOURCE = {"creature": 1, "fishing": 3, "object": 4, "item": 5, "mail": 6,
               "pickpocket": 8, "reference": 10, "skinning": 11, "spell": 12, "world": 31}
SPAWN_SAMPLE = 6
QUEST_TYPE_TASK = 3
QUEST_FLAGS_TRACKING = 0x400
QUEST_SPECIAL_FLAGS_NOT_REMOVE_SOURCE = 0x10

# These objective-only rows have native loot, abandonment and reward regressions.
# Shapes match GatheringQuest in Player.cpp. A first-item count of zero removes every copy.
LOST_ISLES_GATHERING_RULES = (
    (14014, 0, 46828, 8, 0, 0, 0, 0, 0),
    (14121, 0, 47530, 12, 0, 0, 0, 0, 0),
    (14123, 0, 48937, 1, 48939, 1, 48941, 1, 0),
    (14124, 0, 48766, 12, 0, 0, 0, 0, 0),
    (14131, 0, 49162, 10, 0, 0, 0, 0, 0),
    (14201, 0, 48525, 5, 0, 0, 0, 0, 0),
    (14241, 0, 49424, 1, 0, 0, 0, 0, 0),
    (14324, 0, 49174, 1, 0, 0, 0, 0, 0),
    (24741, 0, 50239, 5, 0, 0, 0, 0, 0),
    (24744, 0, 50261, 1, 0, 0, 0, 0, 0),
    (24816, 0, 50381, 5, 0, 0, 0, 0, 0),
    (24859, 0, 50437, 5, 0, 0, 0, 0, 0),
    (24946, 0, 52024, 5, 0, 0, 0, 0, 0),
    (24954, 0, 52035, 5, 0, 0, 0, 0, 0),
    (25093, 0, 52346, 1, 52347, 1, 52349, 1, 0),
    (25110, 0, 52483, 0, 0, 0, 0, 0, 0),
    (25201, 0, 52530, 8, 0, 0, 0, 0, 0),
    (25202, 0, 52531, 1, 0, 0, 0, 0, 0),
    (25243, 0, 52559, 1, 0, 0, 0, 0, 0),
)
QUEST_FLAGS_AUTO_COMPLETE = 0x10000
UNIT_FLAGS_BLOCKING_ATTACK = 0x2 | 0x80 | 0x100 | 0x2000000
FIRST_WORLD_QUEST_INFO = 109
LAST_WORLD_QUEST_INFO = 151
EMISSARY_QUEST_INFO = 128
LEGION_ASSAULT_WRAPPER = 146
FIRST_INVASION_POINT_QUEST_INFO = 149
SCENARIO_STEP_BONUS = 1
# Scenario::Reward preserves manual turn-in for these three stories.
MANUAL_SCENARIO_REWARDS = {824, 826, 962}
TEEMING_CRITERIA_TREES = {47415, 50599, 51246, 51710, 51880, 52278, 52327, 52427, 52471,
                         57810, 57866, 58715, 60933}
UNAVAILABLE_LFG_DUNGEONS = {540, 541, 645, 697, 699}
PVP_MATCH_REWARD_TYPES = range(9)
GARRISON_MAP_FAMILIES = {1152: 1152, 1153: 1152, 1330: 1152, 1158: 1158, 1159: 1158, 1331: 1158}
# The surviving authoring record points at the released quest, but the item was
# never obtainable. Require the actual released start before resolving the lead.
RETIRED_ITEM_STARTERS = {
    (27230, 60886): ("npc", 45331),
    (33544, 111478): ("npc", 84176),
    (40794, 133328): ("go", 239328),
}
# Old offer rows still point to these retired chains. Match the retained
# prerequisite as well as the quest so a new route stays visible in the audit.
RETIRED_BLOCKED_ROUTES = {
    7: (9, 783, "rewarded", "Deprecated Northshire Valley campaign before Cataclysm"),
    13: (40, 12, "rewarded", "Westfall campaign before Cataclysm"),
    17: (1517, 2500, "rewarded", "Uldaman campaign before Cataclysm"),
    18: (9, 783, "rewarded", "Northshire Valley campaign before Cataclysm"),
    19: (44, 20, "rewarded", "Redridge campaign before Cataclysm"),
    38: (40, 36, "rewarded", "Westfall campaign before Cataclysm"),
    49: (40, 48, "rewarded", "Westfall campaign before Cataclysm"),
    57: (10, 56, "rewarded", "Duskwood campaign before Cataclysm"),
    67: (10, 66, "rewarded", "Duskwood campaign before Cataclysm"),
    82: (440, 992, "rewarded", "Tanaris campaign before Cataclysm"),
    93: (10, 5, "rewarded", "Duskwood campaign before Cataclysm"),
    115: (44, 20, "rewarded", "Redridge campaign before Cataclysm"),
    119: (44, 118, "rewarded", "Redridge campaign before Cataclysm"),
    121: (44, 120, "rewarded", "Redridge campaign before Cataclysm"),
    130: (44, 129, "rewarded", "Redridge campaign before Cataclysm"),
    132: (40, 65, "rewarded", "Westfall campaign before Cataclysm"),
    138: (40, 136, "rewarded", "Westfall campaign before Cataclysm"),
    149: (10, 148, "rewarded", "Duskwood campaign before Cataclysm"),
    175: (10, 174, "rewarded", "Duskwood campaign before Cataclysm"),
    199: (38, 250, "rewarded", "Loch Modan campaign before Cataclysm"),
    200: (33, 215, "rewarded", "Stranglethorn campaign before Cataclysm"),
    209: (33, 189, "rewarded", "Stranglethorn campaign before Cataclysm"),
    214: (1581, 153, "rewarded", "Deadmines campaign before Cataclysm"),
    221: (10, 173, "rewarded", "Duskwood campaign before Cataclysm"),
    227: (10, 225, "rewarded", "Duskwood campaign before Cataclysm"),
    230: (10, 95, "rewarded", "Duskwood campaign before Cataclysm"),
    237: (38, 224, "rewarded", "Loch Modan campaign before Cataclysm"),
    238: (1497, 232, "rewarded", "Undercity campaign before Cataclysm"),
    246: (44, 244, "rewarded", "Redridge campaign before Cataclysm"),
    248: (44, 94, "rewarded", "Redridge campaign before Cataclysm"),
    260: (0, 259, "rewarded", "Unused Kelt Thomasin quest record"),
    271: (38, 258, "rewarded", "Loch Modan campaign before Cataclysm"),
    277: (11, 276, "rewarded", "Wetlands campaign before Cataclysm"),
    281: (11, 279, "rewarded", "Wetlands campaign before Cataclysm"),
    289: (11, 288, "rewarded", "Wetlands campaign before Cataclysm"),
    291: (1, 287, "rewarded", "Dun Morogh reports before Cataclysm"),
    295: (11, 294, "rewarded", "Wetlands campaign before Cataclysm"),
    306: (11, 305, "rewarded", "Wetlands campaign before Cataclysm"),
    318: (1, 317, "rewarded", "Evershine chain before Cataclysm"),
    336: (1519, 335, "rewarded", "Stormwind campaign before Cataclysm"),
    344: (1519, 343, "rewarded", "Stormwind campaign before Cataclysm"),
    349: (33, 348, "status_not_none", "Stranglethorn campaign before Cataclysm"),
    355: (85, 354, "rewarded", "Tirisfal Glades campaign before Cataclysm"),
    359: (85, 358, "rewarded", "Tirisfal Glades campaign before Cataclysm"),
    368: (85, 367, "rewarded", "Tirisfal Glades campaign before Cataclysm"),
    370: (85, 427, "rewarded", "Tirisfal Glades campaign before Cataclysm"),
    378: (717, 303, "rewarded", "Stockade campaign before Cataclysm"),
    389: (1519, 373, "rewarded", "Stormwind campaign before Cataclysm"),
    407: (85, 365, "rewarded", "Tirisfal Glades campaign before Cataclysm"),
    417: (1, 419, "rewarded", "Dun Morogh campaign before Cataclysm"),
    422: (130, 421, "rewarded", "Silverpine Forest campaign before Cataclysm"),
    430: (130, 429, "rewarded", "Silverpine Forest campaign before Cataclysm"),
    438: (130, 437, "rewarded", "Silverpine Forest campaign before Cataclysm"),
    449: (130, 435, "rewarded", "Silverpine Forest campaign before Cataclysm"),
    450: (130, 447, "rewarded", "Silverpine Forest campaign before Cataclysm"),
    457: (188, 456, "rewarded", "Shadowglen campaign before Cataclysm"),
    465: (11, 464, "rewarded", "Wetlands campaign before Cataclysm"),
    471: (11, 484, "rewarded", "Wetlands campaign before Cataclysm"),
    478: (130, 477, "rewarded", "Silverpine Forest campaign before Cataclysm"),
    499: (267, 496, "rewarded", "Hillsbrad campaign before Cataclysm"),
    502: (267, 501, "rewarded", "Deprecated Hillsbrad Elixir of Pain quest"),
    504: (36, 500, "rewarded", "Alterac Mountains campaign before Cataclysm"),
    512: (36, 510, "rewarded", "Alterac Mountains campaign before Cataclysm"),
    513: (267, 509, "rewarded", "Hillsbrad campaign before Cataclysm"),
    514: (36, 511, "rewarded", "Deprecated letter to Prospector Stormpike"),
    519: (267, 518, "rewarded", "Hillsbrad campaign before Cataclysm"),
    523: (36, 522, "rewarded", "Alterac Mountains campaign before Cataclysm"),
    528: (267, 527, "rewarded", "Hillsbrad campaign before Cataclysm"),
    538: (1519, 337, "rewarded", "Stormwind campaign before Cataclysm"),
    545: (267, 544, "rewarded", "Hillsbrad campaign before Cataclysm"),
    553: (267, 552, "rewarded", "Hillsbrad campaign before Cataclysm"),
    554: (36, 551, "rewarded", "Alterac Mountains campaign before Cataclysm"),
    557: (267, 556, "rewarded", "Hillsbrad campaign before Cataclysm"),
    559: (267, 536, "rewarded", "Hillsbrad campaign before Cataclysm"),
    569: (33, 568, "rewarded", "Stranglethorn campaign before Cataclysm"),
    572: (33, 570, "rewarded", "Stranglethorn campaign before Cataclysm"),
    574: (33, (203, 204), "rewarded", "Original Sergeant Yohwa Kurzen chain"),
    576: (33, 595, "rewarded", "Stranglethorn campaign before Cataclysm"),
    577: (33, 575, "rewarded", "Stranglethorn campaign before Cataclysm"),
    578: (33, 616, "rewarded", "Stranglethorn campaign before Cataclysm"),
    582: (33, 581, "rewarded", "Stranglethorn campaign before Cataclysm"),
    587: (33, 595, "rewarded", "Stranglethorn campaign before Cataclysm"),
    590: (154, 8, "rewarded", "Deathknell campaign before Cataclysm"),
    597: (33, 595, "rewarded", "Stranglethorn campaign before Cataclysm"),
    598: (33, 596, "rewarded", "Stranglethorn campaign before Cataclysm"),
    600: (33, 605, "rewarded", "Stranglethorn campaign before Cataclysm"),
    607: (33, 606, "rewarded", "Stranglethorn campaign before Cataclysm"),
    615: (33, 8552, "rewarded", "Stranglethorn campaign before Cataclysm"),
    623: (33, 617, "rewarded", "Stranglethorn campaign before Cataclysm"),
    625: (33, 624, "rewarded", "Stranglethorn campaign before Cataclysm"),
    627: (33, 210, "rewarded", "Stranglethorn campaign before Cataclysm"),
    630: (33, 594, "rewarded", "Stranglethorn campaign before Cataclysm"),
    632: (11, 631, "rewarded", "Wetlands campaign before Cataclysm"),
    650: (1637, 649, "rewarded", "Orgrimmar campaign before Cataclysm"),
    651: (45, 642, "rewarded", "Arathi Highlands campaign before Cataclysm"),
    657: (267, 658, "rewarded", "Hillsbrad campaign before Cataclysm"),
    662: (45, 663, "rewarded", "Arathi Highlands campaign before Cataclysm"),
    664: (45, 663, "rewarded", "Arathi Highlands campaign before Cataclysm"),
    665: (45, 663, "rewarded", "Arathi Highlands campaign before Cataclysm"),
    678: (45, 677, "rewarded", "Arathi Highlands campaign before Cataclysm"),
    682: (45, 681, "rewarded", "Arathi Highlands campaign before Cataclysm"),
    683: (1537, 637, "rewarded", "Ironforge campaign before Cataclysm"),
    693: (45, 691, "rewarded", "Arathi Highlands campaign before Cataclysm"),
    699: (8, 698, "rewarded", "Swamp of Sorrows campaign before Cataclysm"),
    711: (3, 710, "rewarded", "Badlands campaign before Cataclysm"),
    714: (3, 713, "rewarded", "Badlands campaign before Cataclysm"),
    721: (1517, 720, "rewarded", "Uldaman campaign before Cataclysm"),
    727: (3, 709, "rewarded", "Badlands campaign before Cataclysm"),
    728: (3, 709, "rewarded", "Badlands campaign before Cataclysm"),
    731: (148, 729, "rewarded", "Darkshore campaign before Cataclysm"),
    732: (3, 718, "rewarded", "Badlands campaign before Cataclysm"),
    733: (3, 718, "rewarded", "Badlands campaign before Cataclysm"),
    739: (3, 738, "rewarded", "Badlands campaign before Cataclysm"),
    750: (220, 747, "rewarded", "Red Cloud Mesa campaign before Cataclysm"),
    755: (220, 753, "rewarded", "Red Cloud Mesa campaign before Cataclysm"),
    771: (215, 767, "rewarded", "Mulgore campaign before Cataclysm"),
    793: (3, 782, "rewarded", "Badlands campaign before Cataclysm"),
    804: (363, 790, "rewarded", "Valley of Trials campaign before Cataclysm"),
    806: (14, 823, "rewarded", "Durotar campaign before Cataclysm"),
    811: (14, 810, "rewarded", "Unused Kor'ghan quest record"),
    813: (14, 812, "status_not_none", "Historical Kor'ghan antidote quest"),
    825: (14, 784, "rewarded", "Durotar campaign before Cataclysm"),
    846: (17, 843, "rewarded", "The Barrens campaign before Cataclysm"),
    900: (17, 894, "rewarded", "The Barrens campaign before Cataclysm"),
    948: (148, 947, "rewarded", "Darkshore campaign before Cataclysm"),
    955: (148, 954, "rewarded", "Darkshore campaign before Cataclysm"),
    966: (148, 965, "rewarded", "Darkshore campaign before Cataclysm"),
    975: (618, 969, "rewarded", "Deprecated Cache of Mau'ari quest"),
    977: (618, 3783, "rewarded", "Winterspring campaign before Cataclysm"),
    978: (702, 3661, "rewarded", "Historical Wildkin quest chain"),
    980: (490, 974, "rewarded", "Un'Goro campaign before Cataclysm"),
    985: (148, 984, "rewarded", "Darkshore campaign before Cataclysm"),
    1001: (148, 983, "rewarded", "Darkshore campaign before Cataclysm"),
    1009: (331, 1007, "rewarded", "Ashenvale campaign before Cataclysm"),
    1012: (331, 1011, "rewarded", "Ashenvale campaign before Cataclysm"),
    1017: (331, 1016, "rewarded", "Ashenvale campaign before Cataclysm"),
    1020: (331, 1010, "rewarded", "Orendil's Cure before Cataclysm"),
    1031: (331, 1021, "rewarded", "Ashenvale campaign before Cataclysm"),
    1037: (331, 1022, "rewarded", "Ashenvale campaign before Cataclysm"),
    1052: (405, 261, "rewarded", "Desolace campaign before Cataclysm"),
    1059: (406, 1057, "rewarded", "Stonetalon Charred Vale chain before Cataclysm"),
    1063: (406, 1062, "rewarded", "Stonetalon Goblin Invaders chain before Cataclysm"),
    1068: (406, 1062, "rewarded", "Stonetalon Goblin Invaders chain before Cataclysm"),
    1085: (331, 1070, "rewarded", "Original On Guard in Stonetalon handoff"),
    1088: (406, 1087, "rewarded", "Stonetalon Cenarius' Legacy chain before Cataclysm"),
    1092: (406, 1090, "rewarded", "Stonetalon Gerenzo's Orders chain before Cataclysm"),
    1094: (406, 1093, "rewarded", "Stonetalon Super Reaper chain before Cataclysm"),
    1101: (1717, 1100, "rewarded", "Razorfen Kraul campaign before Cataclysm"),
    1107: (400, 1105, "rewarded", "Thousand Needles campaign before Cataclysm"),
    1112: (400, 1111, "rewarded", "Thousand Needles campaign before Cataclysm"),
    1113: (796, (1109, 24899), "rewarded", "Original Faranell Scarlet Monastery collection"),
    1123: (1638, (1000, 1004, 1018), "rewarded", "Original Rabine Saturna introduction to Silithus"),
    1134: (331, 1008, "rewarded", "Ashenvale campaign before Cataclysm"),
    1136: (1638, 1131, "rewarded", "Thunder Bluff campaign before Cataclysm"),
    1146: (1637, 1145, "rewarded", "Orgrimmar campaign before Cataclysm"),
    1150: (400, 1149, "rewarded", "Thousand Needles campaign before Cataclysm"),
    1153: (17, 893, "rewarded", "The Barrens campaign before Cataclysm"),
    1170: (15, 1169, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    1178: (400, 1176, "rewarded", "Thousand Needles campaign before Cataclysm"),
    1196: (1638, 1195, "rewarded", "Thunder Bluff campaign before Cataclysm"),
    1200: (719, 1198, "rewarded", "Blackfathom Deeps campaign before Cataclysm"),
    1206: (15, 1218, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    1220: (15, 1219, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    1241: (1519, 1274, "rewarded", "Stormwind campaign before Cataclysm"),
    1338: (38, 1339, "rewarded", "Stormpike's smithing order before Cataclysm"),
    1364: (1519, 1363, "rewarded", "Original Mazen's Behest handoff"),
    1366: (405, 1365, "rewarded", "Desolace campaign before Cataclysm"),
    1383: (10, 1372, "rewarded", "Duskwood campaign before Cataclysm"),
    1384: (405, 1382, "rewarded", "Desolace campaign before Cataclysm"),
    1386: (405, 1385, "rewarded", "Desolace campaign before Cataclysm"),
    1421: (8, 1396, "rewarded", "Swamp of Sorrows campaign before Cataclysm"),
    1429: (8, 1424, "rewarded", "Swamp of Sorrows campaign before Cataclysm"),
    1449: (1519, 1448, "rewarded", "Stormwind campaign before Cataclysm"),
    1465: (405, 1437, "rewarded", "Desolace campaign before Cataclysm"),
    1502: (-81, 1498, "rewarded", "Warrior class quests before Cataclysm"),
    1640: (-81, 1639, "rewarded", "Warrior class quests before Cataclysm"),
    1680: (-81, 1678, "rewarded", "Warrior class quests before Cataclysm"),
    1686: (-81, 1683, "rewarded", "Warrior class quests before Cataclysm"),
    1691: (440, 1690, "rewarded", "Tanaris campaign before Cataclysm"),
    1702: (-81, 1699, "rewarded", "Warrior class quests before Cataclysm"),
    1713: (-81, 1712, "rewarded", "Warrior Cyclonian summoning before Cataclysm"),
    1714: (-81, 1712, "status_not_none", "Warrior class quests before Cataclysm"),
    1791: (-81, 1719, "rewarded", "Warrior class quests before Cataclysm"),
    1820: (-81, 1819, "rewarded", "Warrior class quests before Cataclysm"),
    1825: (-81, 1824, "rewarded", "Warrior class quests before Cataclysm"),
    1878: (440, 1707, "rewarded", "Tanaris campaign before Cataclysm"),
    2078: (148, 2098, "rewarded", "Darkshore campaign before Cataclysm"),
    2138: (148, 2118, "rewarded", "Darkshore campaign before Cataclysm"),
    2199: (1517, 2198, "rewarded", "Original Alliance Shattered Necklace chain"),
    2284: (1517, 2283, "rewarded", "Uldaman campaign before Cataclysm"),
    2460: (-162, 10794, "rewarded", "Original Shenthul Rogue class salute"),
    2501: (38, 2500, "rewarded", "Loch Modan campaign before Cataclysm"),
    2522: (4, 2521, "rewarded", "Blasted Lands campaign before Cataclysm"),
    2582: (4, 2581, "rewarded", "Blasted Lands campaign before Cataclysm"),
    2584: (4, 2583, "rewarded", "Blasted Lands campaign before Cataclysm"),
    2586: (4, 2585, "rewarded", "Blasted Lands campaign before Cataclysm"),
    2602: (4, 2601, "rewarded", "Blasted Lands campaign before Cataclysm"),
    2604: (4, 2603, "rewarded", "Blasted Lands campaign before Cataclysm"),
    2606: (440, 2605, "rewarded", "Tanaris campaign before Cataclysm"),
    2621: (4, 2784, "rewarded", "Blasted Lands campaign before Cataclysm"),
    2747: (440, 2741, "rewarded", "Tanaris campaign before Cataclysm"),
    2748: (440, 2741, "rewarded", "Tanaris campaign before Cataclysm"),
    2749: (440, 2741, "rewarded", "Tanaris campaign before Cataclysm"),
    2750: (440, 2741, "rewarded", "Tanaris campaign before Cataclysm"),
    2767: (357, 2766, "rewarded", "Feralas campaign before Cataclysm"),
    2782: (47, 2742, "rewarded", "The Hinterlands campaign before Cataclysm"),
    2843: (133, 2842, "rewarded", "Original Gnomeregan teleport breadcrumb"),
    2845: (357, 2844, "rewarded", "Feralas campaign before Cataclysm"),
    2863: (357, 2862, "rewarded", "Feralas campaign before Cataclysm"),
    2867: (357, 2866, "rewarded", "Feralas campaign before Cataclysm"),
    2874: (440, 2873, "rewarded", "Tanaris campaign before Cataclysm"),
    2934: (47, 2933, "rewarded", "The Hinterlands campaign before Cataclysm"),
    2940: (357, 2939, "rewarded", "Feralas campaign before Cataclysm"),
    2962: (133, 2926, "rewarded", "Gnomeregan campaign before Cataclysm"),
    2970: (357, 2969, "rewarded", "Feralas campaign before Cataclysm"),
    2974: (357, 2973, "rewarded", "Feralas campaign before Cataclysm"),
    2979: (357, 2978, "rewarded", "Feralas campaign before Cataclysm"),
    2980: (357, 2975, "rewarded", "Feralas campaign before Cataclysm"),
    2989: (47, 2988, "rewarded", "The Hinterlands campaign before Cataclysm"),
    3091: (-81, 747, "rewarded", "Tauren class trainer referral before Legion"),
    3093: (-82, 747, "rewarded", "Tauren class trainer referral before Legion"),
    3094: (-263, 747, "rewarded", "Tauren class trainer referral before Legion"),
    3122: (357, 3121, "rewarded", "Feralas campaign before Cataclysm"),
    3124: (357, 3123, "rewarded", "Feralas campaign before Cataclysm"),
    3182: (38, 3181, "rewarded", "Loch Modan campaign before Cataclysm"),
    3365: (132, 3364, "rewarded", "Coldridge Valley campaign before Cataclysm"),
    3368: (51, 3367, "rewarded", "Searing Gorge campaign before Cataclysm"),
    3369: (17, 6981, "rewarded", "The Barrens campaign before Cataclysm"),
    3370: (17, 6981, "rewarded", "The Barrens campaign before Cataclysm"),
    3374: (8, 3373, "rewarded", "Sunken Temple Eranikus continuation before Cataclysm"),
    3378: (51, 3377, "rewarded", "Searing Gorge campaign before Cataclysm"),
    3442: (51, 3441, "rewarded", "Searing Gorge campaign before Cataclysm"),
    3444: (440, (3380, 3445), "rewarded", "Original Marvon Rivetseeker Sunken Temple chain"),
    3449: (1537, 3448, "rewarded", "Ironforge campaign before Cataclysm"),
    3450: (1537, 3448, "rewarded", "Ironforge campaign before Cataclysm"),
    3481: (51, 3463, "rewarded", "Searing Gorge campaign before Cataclysm"),
    3502: (4, 3501, "rewarded", "Blasted Lands campaign before Cataclysm"),
    3505: (1637, 3504, "rewarded", "Orgrimmar campaign before Cataclysm"),
    3514: (17, 3513, "rewarded", "The Barrens campaign before Cataclysm"),
    3516: (16, 3515, "rewarded", "Unused Azshara quest record"),
    3518: (16, 3517, "rewarded", "Azshara campaign before Cataclysm"),
    3519: (188, 4495, "rewarded", "Shadowglen campaign before Cataclysm"),
    3525: (722, 3523, "rewarded", "Razorfen Downs campaign before Cataclysm"),
    3527: (978, 3520, "rewarded", "Zul'Farrak campaign before Cataclysm"),
    3541: (16, 3517, "rewarded", "Azshara campaign before Cataclysm"),
    3542: (16, 3517, "rewarded", "Azshara campaign before Cataclysm"),
    3561: (16, 3517, "rewarded", "Azshara campaign before Cataclysm"),
    3569: (1497, 3568, "rewarded", "Undercity campaign before Cataclysm"),
    3701: (1537, 3702, "rewarded", "Ironforge campaign before Cataclysm"),
    3781: (1657, 3764, "rewarded", "Darnassus campaign before Cataclysm"),
    3782: (1638, 3761, "rewarded", "Thunder Bluff campaign before Cataclysm"),
    3802: (1584, 3801, "rewarded", "Dark Iron Legacy before Cataclysm"),
    3822: (46, 3821, "rewarded", "Burning Steppes campaign before Cataclysm"),
    3824: (46, 3823, "rewarded", "Burning Steppes campaign before Cataclysm"),
    3845: (490, 3844, "rewarded", "Un'Goro campaign before Cataclysm"),
    3903: (9, 33, "rewarded", "Original Northshire Milly Osworth handoff"),
    3907: (1584, 3906, "rewarded", "Blackrock Depths campaign before Cataclysm"),
    3981: (1584, 3906, "rewarded", "Blackrock Depths campaign before Cataclysm"),
    4062: (3, 4061, "rewarded", "Badlands campaign before Cataclysm"),
    4082: (1584, 4081, "rewarded", "Blackrock Depths campaign before Cataclysm"),
    4103: (361, 4101, "rewarded", "Felwood Cenarion Beacon exchanges before Cataclysm"),
    4104: (361, 4101, "rewarded", "Felwood Cenarion Beacon exchanges before Cataclysm"),
    4105: (361, 4101, "rewarded", "Felwood Cenarion Beacon exchanges before Cataclysm"),
    4106: (361, 4101, "rewarded", "Felwood Cenarion Beacon exchanges before Cataclysm"),
    4107: (361, 4101, "rewarded", "Felwood Cenarion Beacon exchanges before Cataclysm"),
    4125: (357, 4124, "rewarded", "Feralas campaign before Cataclysm"),
    4142: (490, 4141, "rewarded", "Un'Goro campaign before Cataclysm"),
    4147: (490, 4145, "rewarded", "Un'Goro campaign before Cataclysm"),
    4244: (490, 4243, "rewarded", "Un'Goro campaign before Cataclysm"),
    4263: (1584, 4262, "rewarded", "Blackrock Depths campaign before Cataclysm"),
    4285: (490, 4284, "rewarded", "Crystal pylon inspections before Cataclysm"),
    4287: (490, 4284, "rewarded", "Crystal pylon inspections before Cataclysm"),
    4288: (490, 4284, "rewarded", "Crystal pylon inspections before Cataclysm"),
    4291: (490, 4290, "rewarded", "Lar'korwi hunt before Cataclysm"),
    4301: (490, 4289, "rewarded", "Un'Goro campaign before Cataclysm"),
    4441: (361, 939, "rewarded", "Felwood campaign before Cataclysm"),
    4450: (51, 4449, "rewarded", "Original Goodsteel Ledger quest"),
    4491: (490, 4492, "rewarded", "Un'Goro campaign before Cataclysm"),
    4506: (361, 4505, "rewarded", "Felwood campaign before Cataclysm"),
    4561: (1497, 4294, "status_not_none", "Original Un'Goro slime sampling test"),
    4642: (1497, (4293, 4294), "rewarded", "Original Chemist Fuely slime experiment"),
    4661: (1497, 4293, "status_not_none", "Original Felwood slime sampling test"),
    4681: (148, 3524, "rewarded", "Darkshore campaign before Cataclysm"),
    4741: (361, 4521, "rewarded", "Felwood campaign before Cataclysm"),
    4743: (1583, 4742, "rewarded", "Lower Blackrock Spire campaign before Cataclysm"),
    4761: (148, 984, "rewarded", "Darkshore campaign before Cataclysm"),
    4765: (1583, 4764, "rewarded", "Lower Blackrock Spire campaign before Cataclysm"),
    4808: (46, 4726, "rewarded", "Burning Steppes campaign before Cataclysm"),
    4812: (148, 4811, "rewarded", "Darkshore campaign before Cataclysm"),
    4863: (618, 4861, "rewarded", "Winterspring campaign before Cataclysm"),
    4865: (400, 4821, "rewarded", "Thousand Needles campaign before Cataclysm"),
    4883: (618, 4882, "rewarded", "Winterspring campaign before Cataclysm"),
    4906: (361, 4421, "rewarded", "Felwood campaign before Cataclysm"),
    4941: (1637, 4903, "rewarded", "Original Eitrigg and Thrall quest chain"),
    4966: (400, 4881, "rewarded", "Thousand Needles campaign before Cataclysm"),
    4972: (28, 4971, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    4982: (1583, 4981, "rewarded", "Lower Blackrock Spire campaign before Cataclysm"),
    4985: (28, 4984, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    5002: (1583, 5001, "rewarded", "Lower Blackrock Spire campaign before Cataclysm"),
    5022: (28, 5021, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    5023: (28, 5021, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    5052: (17, 878, "rewarded", "The Barrens campaign before Cataclysm"),
    5055: (618, 5054, "rewarded", "Winterspring campaign before Cataclysm"),
    5063: (618, 5047, "rewarded", "Winterspring campaign before Cataclysm"),
    5064: (400, 4841, "rewarded", "Thousand Needles campaign before Cataclysm"),
    5067: (618, 5047, "rewarded", "Winterspring campaign before Cataclysm"),
    5068: (618, 5047, "rewarded", "Winterspring campaign before Cataclysm"),
    5084: (618, 5083, "rewarded", "Winterspring campaign before Cataclysm"),
    5097: (28, 5092, "rewarded", "Andorhal watchtowers before Cataclysm"),
    5098: (28, 5096, "rewarded", "Andorhal watchtowers before Cataclysm"),
    5102: (1583, 5089, "rewarded", "Lower Blackrock Spire campaign before Cataclysm"),
    5128: (618, 5123, "rewarded", "Winterspring campaign before Cataclysm"),
    5152: (139, 5149, "rewarded", "Eastern Plaguelands campaign before Cataclysm"),
    5157: (361, 5155, "rewarded", "Felwood campaign before Cataclysm"),
    5161: (618, 5160, "rewarded", "Winterspring campaign before Cataclysm"),
    5203: (361, 5202, "rewarded", "Felwood campaign before Cataclysm"),
    5213: (2017, 5212, "rewarded", "Stratholme campaign before Cataclysm"),
    5215: (28, 5092, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    5228: (28, 5096, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    5241: (139, 5149, "rewarded", "Eastern Plaguelands campaign before Cataclysm"),
    5246: (139, (5245, 28481), "rewarded", "Original Aurora Skycaller collection in Azshara"),
    5261: (9, 783, "rewarded", "Northshire Valley campaign before Cataclysm"),
    5263: (2017, 5262, "rewarded", "Stratholme campaign before Cataclysm"),
    5282: (2017, 5281, "rewarded", "Stratholme's Restless Souls before Cataclysm"),
    5342: (28, 5341, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    5344: (28, 5343, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    5482: (85, 5481, "rewarded", "Tirisfal Glades campaign before Cataclysm"),
    5526: (493, 5527, "rewarded", "Moonglade quest chain before Cataclysm"),
    5534: (16, 3601, "rewarded", "Azshara campaign before Cataclysm"),
    5724: (2437, (5722, 26859), "rewarded", "Original Rahauro Ragefire Chasm handoff"),
    5727: (1637, 5726, "rewarded", "Original Hidden Enemies quest chain"),
    5742: (139, 5542, "rewarded", "Original Tirion Fordring redemption chain"),
    5902: (85, 5901, "rewarded", "Tirisfal Glades campaign before Cataclysm"),
    5904: (28, 5903, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    6023: (28, 6004, "rewarded", "Western Plaguelands campaign before Cataclysm"),
    6027: (405, 5741, "rewarded", "Desolace campaign before Cataclysm"),
    6041: (139, 6026, "rewarded", "Eastern Plaguelands campaign before Cataclysm"),
    6135: (139, 6133, "rewarded", "Original Nathanos Blightcaller hunting chain"),
    6183: (1519, 6182, "rewarded", "Stormwind campaign before Cataclysm"),
    6281: (40, 6181, "rewarded", "Westfall campaign before Cataclysm"),
    6283: (406, 6282, "rewarded", "Stonetalon Bloodfury chain before Cataclysm"),
    6381: (406, 6301, "rewarded", "Stonetalon Cycle of Rebirth chain before Cataclysm"),
    6401: (406, 6523, "rewarded", "Stonetalon Kaya chain before Cataclysm"),
    6481: (406, 6421, "rewarded", "Stonetalon Boulderslide Ravine chain before Cataclysm"),
    6521: (722, 6522, "rewarded", "Razorfen Downs campaign before Cataclysm"),
    6545: (331, 6543, "status_not_none", "Ashenvale campaign before Cataclysm"),
    6546: (331, 6543, "status_not_none", "Warsong field reports before Cataclysm"),
    6547: (331, 6543, "status_not_none", "Ashenvale campaign before Cataclysm"),
    6563: (719, 6562, "rewarded", "Original Je'neu Sancrea Blackfathom Deeps chain"),
    6565: (719, 6564, "rewarded", "Blackfathom Deeps campaign before Cataclysm"),
    6581: (331, 6571, "status_not_none", "Ashenvale campaign before Cataclysm"),
    6629: (406, 6548, "rewarded", "Stonetalon Grimtotem chain before Cataclysm"),
    6701: (-162, 6681, "rewarded", "Rogue class quests before Cataclysm"),
    6761: (1657, (1015, 1019, 1047), "rewarded", "Original Cenarion Circle New Frontier introduction"),
    6821: (16, (6804, 6805), "rewarded", "Original Hydraxis Upper Blackrock Spire collection"),
    7046: (2100, 7044, "rewarded", "Maraudon campaign before Cataclysm"),
    7201: (1584, 3906, "rewarded", "Blackrock Depths campaign before Cataclysm"),
    7429: (2557, 5525, "rewarded", "Dire Maul campaign before Cataclysm"),
    7462: (2557, 7461, "rewarded", "Dire Maul campaign before Cataclysm"),
    7491: (1637, 7490, "rewarded", "Orgrimmar campaign before Cataclysm"),
    7496: (1519, 7495, "rewarded", "Stormwind campaign before Cataclysm"),
    7508: (2557, 7507, "rewarded", "Dire Maul campaign before Cataclysm"),
    7725: (357, 7003, "rewarded", "Feralas campaign before Cataclysm"),
    7726: (357, 7721, "rewarded", "Feralas campaign before Cataclysm"),
    7733: (357, 2821, "rewarded", "Feralas campaign before Cataclysm"),
    7734: (357, 2822, "rewarded", "Feralas campaign before Cataclysm"),
    7736: (51, 7722, "rewarded", "Searing Gorge campaign before Cataclysm"),
    7842: (47, 7841, "rewarded", "The Hinterlands campaign before Cataclysm"),
    7846: (47, 7845, "rewarded", "The Hinterlands campaign before Cataclysm"),
    7877: (2557, 7461, "rewarded", "Dire Maul campaign before Cataclysm"),
    8151: (-261, 8152, "rewarded", "Original Ogtinc Hunter class chain"),
    8241: (51, 7722, "rewarded", "Searing Gorge campaign before Cataclysm"),
    8242: (51, 7722, "rewarded", "Searing Gorge campaign before Cataclysm"),
    8288: (2677, 8286, "rewarded", "Historical Blackwing Lair quest chain"),
    8362: (1377, 8361, "rewarded", "Silithus campaign before Cataclysm"),
    8383: (2839, 8375, "rewarded", "Historical Alterac Valley quest chain"),
    8387: (2839, 8369, "rewarded", "Historical Alterac Valley quest chain"),
    8409: (-22, 8322, "rewarded", "Historical seasonal quest chain"),
    8424: (-81, 8423, "rewarded", "Warrior class quests before Cataclysm"),
    8462: (361, 8460, "rewarded", "Felwood campaign before Cataclysm"),
    8466: (361, 8460, "rewarded", "Felwood campaign before Cataclysm"),
    8467: (361, 8460, "rewarded", "Deprecated Feathers for Nafien quest"),
    8469: (361, 8464, "rewarded", "Felwood campaign before Cataclysm"),
    8493: (-365, 8492, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8495: (-365, 8494, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8500: (-365, 8499, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8504: (-365, 8503, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8506: (-365, 8505, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8508: (1377, 8507, "status_not_none", "Original Silithus Field Duty papers"),
    8510: (-365, 8509, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8512: (-365, 8511, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8514: (-365, 8513, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8516: (-365, 8515, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8518: (-365, 8517, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8521: (-365, 8520, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8523: (-365, 8522, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8525: (-365, 8524, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8527: (-365, 8526, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8529: (-365, 8528, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8533: (-365, 8532, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8543: (-365, 8542, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8546: (-365, 8545, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8548: (1377, 8800, "rewarded", "Silithus campaign before Cataclysm"),
    8550: (-365, 8549, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8553: (33, 8552, "rewarded", "Stranglethorn campaign before Cataclysm"),
    8572: (1377, 8800, "rewarded", "Silithus campaign before Cataclysm"),
    8573: (1377, 8800, "rewarded", "Silithus campaign before Cataclysm"),
    8574: (1377, 8800, "rewarded", "Silithus campaign before Cataclysm"),
    8581: (-365, 8580, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8583: (-365, 8582, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8589: (-365, 8588, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8591: (-365, 8590, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8601: (-365, 8600, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8605: (-365, 8604, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8608: (-365, 8607, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8610: (-365, 8609, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8612: (-365, 8611, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8614: (-365, 8613, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8616: (-365, 8615, "rewarded", "Ahn'Qiraj repeatable war supplies"),
    8893: (440, 2741, "rewarded", "Tanaris campaign before Cataclysm"),
    9024: (-22, 8903, "rewarded", "Historical seasonal quest chain"),
    9446: (28, (9445, 9474), "rewarded", "Original Anchorite Truuen Tomb of the Lightbringer escort"),
    9476: (47, 9469, "rewarded", "The Hinterlands campaign before Cataclysm"),
    9522: (331, 9520, "rewarded", "Ashenvale campaign before Cataclysm"),
    9589: (3563, 9587, "rewarded", "Historical Hellfire Ramparts quest chain"),
    9765: (3715, 9764, "rewarded", "Historical Steamvault quest chain"),
    9980: (3519, 9975, "rewarded", "Terokkar Forest Deirom rescue beta"),
    9981: (3519, 9976, "rewarded", "Historical Terokkar Forest quest chain"),
    10048: (3519, 9949, "rewarded", "Terokkar Forest Deirom rescue beta"),
    10049: (3519, 9950, "rewarded", "Historical Terokkar Forest quest chain"),
    10091: (3688, 10178, "rewarded", "Original Shadow Labyrinth Soul Devices"),
    10095: (3688, 10094, "rewarded", "Original Shadow Labyrinth Codex of Blood chain"),
    10218: (3792, 10216, "rewarded", "Historical Mana-Tombs quest chain"),
    10284: (1941, 10283, "rewarded", "Escape from Durnholde before Cataclysm"),
    10756: (3483, 10755, "rewarded", "Historical Hellfire Peninsula quest chain"),
    10762: (3483, 10754, "rewarded", "Shattered Halls attunement before Cataclysm"),
    11128: (15, 11126, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11138: (15, 11137, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11145: (15, 11146, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11147: (15, 11146, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11160: (15, 11158, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11161: (15, 11158, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11163: (3433, 11178, "rewarded", "Historical Ghostlands quest chain"),
    11166: (3805, 11132, "rewarded", "Historical Zul'Aman quest chain"),
    11181: (15, 11180, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11192: (15, 11191, "rewarded", "Dustwallow Marsh campaign before Cataclysm"),
    11486: (-370, 11454, "rewarded", "Historical Brewfest introduction"),
    11487: (-370, 11454, "rewarded", "Historical Brewfest introduction"),
    13159: (4415, 13158, "rewarded", "Warden Alturas's original Violet Hold quest"),
    13627: (-241, 13820, "rewarded", "Argent Tournament Coliseum construction"),
    13681: (-241, 13820, "rewarded", "Argent Tournament Coliseum construction"),
    13939: (188, 458, "rewarded", "Earlier Tarindrella Fel Moss branch"),
    13978: (4714, 13972, "rewarded", "Original Gilneas Grimmburg alpha chain"),
    24462: (132, 24460, "rewarded", "Paul's unused test quest chain"),
    25282: (-23, 25253, "rewarded", "Cataclysm pre-launch elemental invasion"),
    26155: (38, 25117, "rewarded", "Loch Modan beta chain before Cataclysm"),
    26461: (719, 26460, "rewarded", "Original Cataclysm Blackfathom Villainy branch"),
    26790: (406, 26789, "rewarded", "Unused Cataclysm Magmadar quest in Stonetalon"),
    28891: (1377, 28890, "rewarded", "Unoffered alternate Layo Starstrike Southwind record"),
}
# These retired quests retain both enabled and disabled prerequisite records.
# An enabled record does not restore a documented removed offer.
RETIRED_ALTERNATIVE_ROUTES = {
    794: (363, (792,), (1499,), "Classic Burning Blade Medallion replaced by 25132"),
    1119: (400, (621,), (1118,), "Classic Errands for Kravel in the Shimmering Flats"),
    1159: (400, (1156,), (6627,), "Classic Thousand Needles Test of Faith chain"),
    1369: (405, (1367,), (1386,), "Classic Desolace Magram centaur chain"),
    1370: (405, (1368,), (1384,), "Classic Desolace Gelkis centaur chain"),
    2801: (4, (2783,), (2623,), "Classic You Are Rakh'likh, Demon chain"),
    3129: (357, (3128,), (3127,), "Classic Muisek reward replaced by 25391"),
    4024: (1584, (4023,), (4022,), "Classic Cyrus Therepentous and Bael'Gar chain"),
    8922: (440, (8912,), (8905, 8906, 8907, 8908, 8909, 8910, 8911, 10492), "Classic Dungeon Set 2 chain"),
    9033: (3456, (9121,), (9122, 9123), "Classic Argent Dawn Naxxramas quest"),
    9386: (-369, (9319,), (9339,), "Midsummer Festival Flamekeeper before 2.4"),
    13373: (210, (13378,), (13379,), "Icecrown Horde bomber progression before 4.1"),
}
# These items still have StartQuest metadata, but the original acquisitions
# were removed. Reopen the cases if a source for any exact starter appears.
RETIRED_ITEM_OFFERS = {
    361: (85, {2839}, "Agamand's undelivered letter before Cataclysm"),
    460: (130, {3317}, "Alaric's grave storyline before Cataclysm"),
    830: (14, {4881}, "Tiragarde Keep admiral's orders before Cataclysm"),
    1148: (400, {5877}, "Rustmaul Dig Site silithid samples before Cataclysm"),
    1480: (405, {6766, 20310}, "Original Desolace corrupter storyline"),
    7761: (1583, {18987}, "Blackwing Lair attunement removed in 6.2.2"),
}
# These zero-amount rows survive the Legion quest splits documented in the
# 90–100 audit. Match the exact objective so a changed requirement is visible.
LEGACY_ZERO_OBJECTIVES = {
    (40373, 286169, 0, 100166, 0): 39687,
    (42449, 284257, 1, 137621, 0): 42448,
}

# These placed creatures award quest credit from their linked handlers.
LOST_ISLES_SCRIPT_CREDIT = {
    (24671, 266420, 38117, 10): (
        52712, 71170, 0, "npc_wild_clucker", "?SpellHit@npc_wild_cluckerAI@npc_wild_clucker@@", (38111,)),
    (24864, 265690, 38413, 12): (
        50602, 71914, 71917, "npc_naga_hatchling", "?OnSpellClick@npc_naga_hatchlingAI@npc_naga_hatchling@@",
        (38412, 44578, 44579, 44580)),
}
# Confirmed retired and superseded routes, matched by quest ID and category.
RETIRED_QUESTS = (
    ("quest_info", 85, "Pandaria Challenge Mode season", {31519, 31520, 31522, 31523, 31524, 31525,
        31526, 31527, 31528, 31998, 32000, 32001, 32002, 32003, 32004, 32005, 32006, 32007}),
    ("quest_info", 85, "Draenor Challenge Mode season", {37260, 37261, 37262, 37263, 37264, 37265, 37266,
        37272, 37273, 37274, 37275, 37277, 37278, 37279}),
    ("quest_info", 83, "Pandaria legendary cloak", {31482, 32390, 32432, 32474, 32476, 32593, 32595, 32861, 33104}),
    ("sort", -344, "Warlords of Draenor legendary ring", {
        35988, 35989, 35990, 35991, 35992, 35993, 35994, 35995, 35997, 35998, 36000, 36004,
        36005, 36006, 36007, 36009, 36010, 36012, 36013, 36014, 36016, 36017, 36018, 36157, 36158,
        36206, 37834, 37835, 37836, 37837, 37838, 37839, 37840, 37841, 37964, 39000, 39003, 39004,
        39018, 39019, 39022, 39023, 39024, 39057, 39697}),
    ("sort", -399, "Pre-Legion Brawler's Guild challenge-card quests", set(range(32836, 32860))),
    ("sort", 5840, "Golden Lotus reputation storyline before 5.4", {30632, 30638, 30639, 30640, 30641,
        30644, 30645, 30646}),
    ("sort", 5840, "Golden Lotus elite dailies before 5.4", {30225, 30227, 30233, 30234, 30235, 30236,
        30239, 30248, 30249, 30251, 30296, 30297, 30302, 30482, 31136}),
    # Hidden consolation and medal additions for the old dungeon difficulties.
    ("sort", 0, "Pandaria Challenge Mode medal rewards", {*range(31498, 31502), *range(31620, 31652)}),
    ("sort", 0, "Draenor Challenge Mode medal rewards", {*range(34524, 34532), *range(34533, 34557), 34742}),
    ("sort", -403, "Obsolete Draenor blacksmithing introduction", {36358}),
    ("sort", -403, "Unreleased Draenor Garrison Support quest for Corki", {34213}),
    ("sort", -394, "Obsolete Garrison Menagerie variant", {36570}),
    ("sort", -344, "Draenor REUSEME_40501 placeholder", {40501}),
    ("sort", 6719, "Obsolete Shadowmoon Valley introductions to Karabor", {33028, 33253}),
    ("sort", 6719, "Unreleased Shadowmoon Valley Worgen storyline", {33840}),
    ("sort", 6720, "Obsolete Frostfire Ridge outrider stories", {33148, 33264, 33943}),
    ("sort", 6721, "Obsolete Gorgrond stories at Bastion Rise and Stonemaul", {34004, 34006, 34008}),
    ("sort", 6662, "Superseded Alliance One Step Ahead variant", {34684}),
    ("sort", 7541, "Unreleased Inside the Winter Storm variants superseded by Above the Winter Moonlight", {44922, 44940}),
    ("quest_info", 130, "Pre-release Huge Highmountain Salmon variant absent from 26972", {41608}),
    ("sort", 9, "Northshire Valley campaign before Cataclysm", {6}),
    ("sort", 12, "Elwynn report and Stormwind shipment before Cataclysm", {39, 61}),
    ("sort", 47, "Hinterlands Honey Ripple collection before Cataclysm", {77}),
    ("sort", 1637, "Orgrimmar Honey Ripple delivery before Cataclysm", {81}),
    ("sort", 1519, "Stormwind Speaking of Fortitude chain before Cataclysm", {345, 346, 347}),
    ("sort", 3, "Badlands Liquid Stone recipe quest before Cataclysm", {715}),
    ("sort", 16, "Retired Ergll delivery superseded by Wash Out", {14133}),
    ("sort", 85, "Proof of Demise and the original Dillinger deliveries before Cataclysm", {374, 404, 426}),
    ("sort", 85, "Earlier Tirisfal patrol, plague and Bethor routes marked deprecated in TDB 735.00",
     {356, 360, 366, 369, 371, 372, 405, 408, 409, 410, 411, 431, 445, 492}),
    ("sort", 85, "Tirisfal lich return chain marked deprecated in TDB 735.00", {24984, 24985, 24986, 24987}),
    ("sort", 44, "Lakeshire gnoll, whelp and bridge quests before Cataclysm", {89, 122, 124, 126}),
    ("sort", 38, "Loch Modan trogg attack superseded by A Decisive Strike 26148", {217}),
    ("sort", 132, "Coldridge Valley trogg and mail quests before Cataclysm", {170, 233, 234}),
    ("sort", 1, "Operation: Gnomeregan pre-Cataclysm event", {
        25199, 25212, 25229, 25283, 25285, 25287, 25289, 25295, 25393, 25500}),
    ("sort", 14, "Zalazane's Fall pre-Cataclysm event", {25444, 25446, 25461, 25470, 25480, 25495}),
    ("sort", 393, "Zalazane's Fall pre-Cataclysm event", {25445}),
    ("sort", 14, "Sen'jin cleanup before the Shattering", {26951}),
    ("sort", 14, "Original Ak'Zeloth delivery superseded by 25264", {809}),
    ("sort", 14, "Earlier Margoz, Skull Rock and Neeru quests marked deprecated in TDB 735.00", {827, 828, 829}),
    ("sort", 14, "Earlier Durotar quests and placeholders marked deprecated in TDB 735.00",
     {807, 820, 831, 832, 842, 924, 926}),
    ("sort", 4720, "Earlier Lost Isles quests marked deprecated in TDB 735.00",
     {24860, 24935, 24936, 25124, 25225, 25231, 25903}),
    ("sort", 2437, "Stone Guard Kurjack's Ragefire Chasm campaign before 5.0.4", {26858, 31035}),
    ("sort", 719, "Blackfathom Deeps introductions and Kelris before 6.0.2", {26881, 26882, 26898}),
    ("sort", 1581, "Cataclysm beta Deadmines board introductions", {28004, 28005}),
    ("sort", 718, "Cataclysm beta Wailing Caverns board introductions", {28006, 28007}),
    ("sort", 718, "Unused Wailing Caverns introduction before the Muyoh escort", {26874}),
    ("sort", 148, "Alternate Darkshore refugee report superseded by 13601", {26379}),
    ("sort", 33, "Earlier Mosh'Ogg Bounty route superseded by 26399", {26412}),
    ("sort", 33, "Removed Northern Stranglethorn Venture Co. druid rescue", {26764}),
    ("sort", 5287, "Removed Cape of Stranglethorn introductions", {26837, 26839}),
    ("sort", 4737, "Alternate Kezan spare keys route superseded by 28607", {28606}),
    ("sort", 4737, "Earlier Kezan quests marked deprecated in TDB 735.00", {24521, 25902}),
    ("sort", 215, "Mulgore well-cleansing chain before Cataclysm", {748, 754, 756, 758, 759, 760}),
    ("sort", 215, "Mulgore journey and hunting trial under Cairne before Cataclysm", {775, 776}),
    ("sort", 215, "Earlier Journey into Thunder Bluff superseded by 24550", {14439}),
    ("sort", 215, "Obsolete Rites of the Earthmother hunting trial under Baine", {14440}),
    ("sort", 215, "Original Supervisor Fizsprocket superseded by 26180 in 4.0.3a", {765}),
    ("sort", 215, "Original Venture Company quest superseded by 26179 in 4.0.3a", {764}),
    ("sort", 215, "Dwarven Digging variants removed in the Shattering", {746, 14436}),
    ("sort", 215, "Class-specific Cataclysm beta captive quests replaced by 24852", {14454, 24443, 24444, 24445, 24446, 24447}),
    ("sort", 215, "Cataclysm beta class trainer lessons after the captive quests", {24464, 24465, 24466, 24481, 24482, 24485}),
    ("sort", 215, "Mulgore introduction to the Crossroads before Cataclysm", {854}),
    ("sort", 209, "Cataclysm beta Shadowfang Keep board introductions", {28008, 28009}),
    ("sort", 717, "Cataclysm beta Stockade board introduction", {28012}),
    ("sort", 721, "Cataclysm beta Gnomeregan board introduction", {28013}),
    ("sort", 440, "Tanaris silithid investigation before Cataclysm", {10, 32, 110, 113, 162}),
    ("sort", 357, "Feralas silithid report before Cataclysm", {4267}),
    ("sort", 1517, "Uldaman campaign before Cataclysm", {2202}),
    ("sort", -263, "Original Druid aquatic form training", {26, 27, 28, 29, 30, 31, 272}),
    ("sort", -262, "Earlier Priest training quests marked deprecated in both TDB archives", {
        *range(5621, 5713), 8254, 8255, 8256, 8257, 9489, 9586, 10364, 10376, 10377, 10378, 10379, 10534, 10539}),
    ("sort", -409, "Warlords bonus events at Seer Kazal", {39020, 39021, 39033, 39034, 39040, 39041, 40792}),
    ("sort", 0, "Warlords Sealing Fate purchases using Honor Points", {36057, 37458, 37459}),
    ("sort", 5931, "Superseded Pristine Monument Ledger variant", {32105}),
    ("sort", 6590, "Pandaria engineering journal quest before 5.4", {32630}),
    ("sort", 7558, "Val'sharah beta introduction at Azalea", {39032}),
    ("sort", 15, "Dustwallow Marsh storyline before Cataclysm", {1170, 1171, 1172, 1173}),
    ("sort", 2057, "Scholomance before the Mists of Pandaria revamp", {5382, 27146}),
    ("sort", -162, "Deprecated classic dungeon placeholders", {6702, 6704, 6706, 6708}),
    ("sort", -261, "Hunter pet training before Cataclysm", {6062, 6067, 6081, 6082, 6083}),
    ("sort", -344, "Superseded Rise, Thunderfury! quest", {7561}),
)


def number(row, key, default=0):
    value = row.get(key)
    return int(value) if value not in (None, "", "NULL") else default


def group(rows, key):
    result = defaultdict(list)
    for row in rows:
        result[key(row)].append(row)
    return result


def integers(row, *keys):
    return [number(row, key) for key in keys]


def quest_prerequisites(quests, addons):
    # QuestDataStore loads direct PrevQuestID and reverse NextQuestID as
    # alternative prerequisite links. Admission may also require an exclusive group.
    prerequisites = defaultdict(set)
    for quest, addon in addons.items():
        if quest not in quests:
            continue
        previous, successor = integers(addon, "PrevQuestID", "NextQuestID")
        if previous and abs(previous) in quests:
            prerequisites[quest].add(previous)
        if successor and abs(successor) in quests:
            prerequisites[abs(successor)].add(quest if successor > 0 else -quest)
    return prerequisites


def audit_prerequisites(links, disabled):
    routes = [{"quest": abs(link), "status": "rewarded" if link > 0 else "status_not_none",
               "disabled": abs(link) in disabled} for link in sorted(links, key=lambda link: (abs(link), link))]
    if not any(route["disabled"] for route in routes):
        return routes, None
    if all(route["disabled"] for route in routes):
        return routes, "previous_quest_disabled"
    return routes, "previous_quest_disabled_with_alternative"


def trace_self_turnin_offers(records, quests):
    # A self turn-in can publish RewardNextQuest or accept it automatically.
    # Start with known offers so a chain without an entry does not hide a gap.
    by_id = {record["id"]: record for record in records if not record["disabled"]}
    pending = [record for record in by_id.values() if record["offer_reference"]]
    while pending:
        source = pending.pop()
        row = quests[source["id"]]
        flags = number(row, "Flags")
        if (number(row, "QuestType") == QUEST_TYPE_TASK or flags & QUEST_FLAGS_TRACKING
                or not flags & QUEST_FLAGS_AUTO_COMPLETE):
            continue
        successor = by_id.get(number(row, "RewardNextQuest"))
        if not successor or successor is source:
            continue
        successor.setdefault("self_turnin_predecessors", []).append(source["id"])
        if not successor["offer_reference"]:
            successor["offer_reference"] = True
            successor["findings"].remove("quest_start_route_untraced")
            pending.append(successor)
    for record in by_id.values():
        if "self_turnin_predecessors" in record:
            record["self_turnin_predecessors"].sort()


def scenario_reward_sources(steps, scenarios, criteria):
    sources = defaultdict(list)
    eligible = ((step, *data) for step, data in steps.items()
                if data[0] in scenarios and data[0] not in MANUAL_SCENARIO_REWARDS
                and data[4] not in TEEMING_CRITERIA_TREES)
    for scenario, rows in group(eligible, lambda row: row[1]).items():
        rows.sort(key=lambda row: row[3])
        if [row[3] for row in rows] != list(range(len(rows))):
            continue
        # Scenario::UpdateCurrentStep passes the previous step when advancing
        # to the normal step count or the full count including bonus steps.
        normal_count = sum(not (row[4] & SCENARIO_STEP_BONUS) for row in rows)
        terminals = [(normal_count, "main")]
        if normal_count != len(rows):
            terminals.append((len(rows), "bonus"))
        for count, kind in terminals:
            if count:
                step, _, quest, _, _, tree = rows[count - 1]
                if quest and tree in criteria:
                    sources[quest].append({"scenario": scenario, "step": step, "completion": kind})
    return sources


def lfg_reward_sources(rows, dungeon_entries, quests):
    sources = defaultdict(list)
    for row in rows:
        dungeon, max_level, first = integers(row, "dungeonId", "maxLevel", "firstQuestId")
        entry = dungeon_entries.get(dungeon)
        if not entry or dungeon in UNAVAILABLE_LFG_DUNGEONS or not max_level or first not in quests:
            continue
        dungeon_type, minimum, maximum = entry
        if dungeon_type in (0, 4) or not minimum or maximum < minimum:
            continue
        for kind, field in (("first", "firstQuestId"), ("repeat", "otherQuestId"), ("role", "bonusQuestId")):
            quest = number(row, field)
            if quest in quests:
                sources[quest].append({"dungeon": dungeon, "reward": kind, "row_max_level": max_level,
                                       "dungeon_levels": [minimum, maximum]})
    return sources


def pvp_reward_sources(rows, quests):
    sources = defaultdict(list)
    for row in rows:
        reward_type, bracket = integers(row, "Type", "BracketLevel")
        # Battleground::PlayerReward selects the appropriate side and outcome
        # and grants the configured quest directly at an eligible bracket.
        if reward_type not in PVP_MATCH_REWARD_TYPES:
            continue
        for result, alliance, horde in (("first_win", "QuestAFirst", "QuestHFirst"),
                                       ("repeat_win", "QuestAWin", "QuestHWin"),
                                       ("loss", "QuestAlose", "QuestHLose")):
            for side, field in (("alliance", alliance), ("horde", horde)):
                quest = number(row, field)
                if quest in quests:
                    sources[quest].append({"type": reward_type, "minimum_bracket": bracket,
                                           "side": side, "result": result})
    return sources


def classify_instance_rewards(record):
    if (record["disabled"] or record["offer_reference"] or record["objectives"]
            or not any(record.get(field) for field in ("scenario_rewards", "lfg_rewards", "pvp_match_rewards"))
            or any(kind.endswith("_end") for kind, _ in record["relations"])):
        return
    # RewardQuest is called directly. This evidence does not seed a chain of offers.
    record["direct_instance_reward"] = True
    clear_untraced_routes(record)


def classify_retired_route(record):
    if record["disabled"] or record.get("direct_instance_reward"):
        return
    if route := RETIRED_BLOCKED_ROUTES.get(record["id"]):
        sort, prerequisite, status, content = route
        prerequisites = (prerequisite,) if isinstance(prerequisite, int) else prerequisite
        if (record.get("sort") == sort and "previous_quest_disabled" in record["findings"]
                and record.get("prerequisites") == [{"quest": entry, "status": status, "disabled": True} for entry in prerequisites]):
            record["retired_route"] = content
            record["findings"] = sorted("retired_prerequisite_route" if finding == "previous_quest_disabled" else finding
                                        for finding in record["findings"])
            return
    if record["offer_reference"]:
        route = RETIRED_ITEM_OFFERS.get(record["id"])
        if route:
            sort, entries, content = route
            starters = [item for item in record.get("items", ()) if item["role"] == "starter"]
            if (record.get("sort") == sort and {item["entry"] for item in starters} == entries
                    and not any(kind.endswith("_start") for kind, _ in record.get("relations", ()))
                    and not any(record.get(field) for field in (
                        "adventure_offers", "area_task_start", "world_quest_rotation", "vignette_tracking_kills",
                        "smart_tracking_turnins", "transmog_set_tracking", "self_turnin_predecessors",
                        "character_creation_receipts", "paragon_offers", "seasonal_relations",
                        "quest_spells", "smart_quest", "legacy_start", "scenario_rewards", "lfg_rewards",
                        "pvp_match_rewards"))
                    and not any(item.get(source) for item in starters for source in (
                        "loot_routes", "vendors", "reward_quests", "create_item_effects",
                        "smart_add_item", "object_markers"))):
                record["retired_route"] = content
                clear_untraced_routes(record)
        return
    alternative_finding = "previous_quest_disabled_with_alternative"
    if alternative_finding in record["findings"] and (route := RETIRED_ALTERNATIVE_ROUTES.get(record["id"])):
        sort, disabled, enabled, content = route
        expected, _ = audit_prerequisites((*disabled, *enabled), set(disabled))
        if record.get("sort") == sort and record.get("prerequisites") == expected:
            record["retired_route"] = content
            clear_untraced_routes(record)
            record["findings"] = sorted("retired_prerequisite_route" if finding == alternative_finding else finding
                                        for finding in record["findings"])
            return
    for field, value, content, quests in RETIRED_QUESTS:
        if record.get(field) == value and record["id"] in quests:
            record["retired_route"] = content
            clear_untraced_routes(record)
            break


def clear_untraced_routes(record):
    record["findings"] = [finding for finding in record["findings"]
                          if finding not in ("quest_start_route_untraced", "quest_turn_in_route_untraced")]


def signed(value, bits):
    limit = 1 << bits
    return ((value + limit // 2) % limit) - limit // 2


def row_values(row, columns):
    return [row.get(column) for column in columns.split()]


def direct_rotation(entry):
    return number(entry, "Timer") > 0 and not number(entry, "EventID")


def rotation_template_in_zone(template, zone):
    return (number(template, "ZoneID") in (0, zone) and
            0 <= number(template, "Min") <= number(template, "Max") and number(template, "Max") > 0)


def file_hash(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


class Evidence:
    def __init__(self, path, dbc, binary):
        self.path = path
        self.dbc = dbc
        self.binary = binary
        self.hashes = {}
        self.deleted = defaultdict(set)
        for row in self.rows("hotfix_lookup"):
            ids = self.deleted[number(row, "TableHash")]
            (ids.add if number(row, "Deleted") else ids.discard)(number(row, "RecordID"))

    def rows(self, name):
        path = self.path / (name + ".tsv")
        self.hashes[f"sql/{path.name}"] = file_hash(path)
        with path.open(encoding="utf-8-sig", newline="") as stream:
            yield from csv.DictReader(stream, delimiter="\t", quoting=csv.QUOTE_NONE)

    def optional_rows(self, name):
        if (self.path / (name + ".tsv")).exists():
            return self.rows(name)
        return ()

    def table(self, name, index=-1, layout=None):
        path = self.dbc / (name + ".db2")
        table = Table(path, index, layout)
        self.hashes[f"db2/{path.name}"] = table.sha256
        return table

    def native_rows(self, name, read, hotfix=None, hotfix_read=None, index=-1, layout=None):
        table = self.table(name, index, layout)
        records = {key: read(table, i) for i, key in enumerate(table.ids)}
        for key, original in table.copy_pairs:
            records[key] = records[original]
        if hotfix:
            records.update((number(r, "ID"), hotfix_read(r)) for r in self.rows(hotfix))
        return {key: value for key, value in records.items()
                if key not in self.deleted[table.u32(20)]}

    def linked_object_symbols(self, symbols):
        symbols = {(prefix, (objects,) if isinstance(objects, str) else objects) for prefix, objects in symbols}
        map_path = self.binary.with_suffix(".map")
        if not map_path.is_file():
            return False
        with self.binary.open("rb") as stream:
            stream.seek(0x3c)
            header = struct.unpack("<I", stream.read(4))[0]
            stream.seek(header + 8)
            timestamp = struct.unpack("<I", stream.read(4))[0]
        with map_path.open(encoding="utf-8", errors="replace") as stream:
            for line in stream:
                if match := re.search(r"Timestamp is ([0-9a-fA-F]+)", line):
                    if int(match[1], 16) != timestamp:
                        return False
                    break
            else:
                return False
            missing = set(symbols)
            for line in stream:
                if match := re.match(r"^\s+\w+:\w+\s+(\?\S+)\s+[0-9A-Fa-f]+\s+f(?: i)?\s+(\S+)", line):
                    name, obj = match.groups()
                    missing.difference_update((prefix, objects) for prefix, objects in symbols
                                              if obj in objects and name.startswith(prefix))
                    if not missing:
                        return True
            return False

    def linked_transmog_tracking(self):
        return self.linked_object_symbols((("?RewardTransmogSetTracking@CollectionMgr@@", "game:CollectionMgr.obj"),))

    def linked_lost_isles_gathering_rules(self):
        if not self.linked_object_symbols((("?TakeQuestSourceItem@Player@@", ("Player.obj", "game:Player.obj")),)):
            return {}
        binary = self.binary.read_bytes()
        return {row[0]: {item: amount for item, amount in zip(row[2:8:2], row[3:8:2]) if item}
                for row in LOST_ISLES_GATHERING_RULES if struct.pack("<9I", *row) in binary}


def sparse_items(evidence):
    path = evidence.dbc / "ItemSparse.db2"
    data = path.read_bytes()
    evidence.hashes["db2/ItemSparse.db2"] = hashlib.sha256(data).hexdigest()
    count, fields = struct.unpack_from("<II", data, 4)
    table_hash, layout, minimum, maximum = struct.unpack_from("<4I", data, 20)
    flags = struct.unpack_from("<H", data, 44)[0]
    catalog = struct.unpack_from("<I", data, 60)[0]
    if data[:4] != b"WDC1" or layout != 0x4007DE16 or fields != 64 or not flags & 1:
        raise ValueError("Unexpected Legion ItemSparse layout")
    meta = (ROOT / "src/server/game/DataStores/DB2Metadata.h").read_text(encoding="utf-8")
    types, array_sizes = re.search(
        r'struct ItemSparseMeta.+?types = "([^"]+)".+?arraySizes\[64\] = \{([^}]+)\}',
        meta, re.S).groups()
    sizes = [int(n) for n in array_sizes.split(",")]
    widths = [4 - struct.unpack_from("<h", data, 84 + 4 * j)[0] // 8 for j in range(fields)]
    result = {}
    physical_records = set()
    for item in range(minimum, maximum + 1):
        start, length = struct.unpack_from("<IH", data, catalog + (item - minimum) * 6)
        if not start or not length:
            continue
        physical_records.add((start, length))
        offset, end = start, start + length
        for index, (kind, size, width) in enumerate(zip(types, sizes, widths)):
            if kind == "s":
                offset = data.index(0, offset, end) + 1
                if index == 1:
                    name = data[start + widths[0]:offset - 1].decode("utf-8")
            else:
                if index in (31, 47):
                    value = int.from_bytes(data[offset:offset + width], "little", signed=index == 47)
                    if index == 31:
                        quest = value
                    else:
                        result[item] = [name, quest, value]
                        break
                offset += size * (4 if kind == "f" else width)
    if len(physical_records) != count:
        raise ValueError(f"ItemSparse catalog declared {count} records, found {len(physical_records)}")
    result.update((number(r, "ID"), [r["Display"], *integers(r, "StartQuestID", "RequiredLevel")])
                  for r in evidence.rows("hotfix_item_sparse"))
    return {key: value for key, value in result.items() if key not in evidence.deleted[table_hash]}


def cpp_evidence(quest_ids, script_names, binary):
    quest_refs = defaultdict(list)
    names = defaultdict(list)
    paths = sorted((ROOT / "src/server/scripts").rglob("*.cpp"))
    paths.extend(ROOT / "src/server/game" / name for name in (
        "Entities/Player/Player.cpp", "Entities/GameObject/GameObject.cpp",
        "Globals/QuestData.cpp", "Handlers/QuestHandler.cpp", "Spells/SpellEffects.cpp"))
    for path in paths:
        rel = path.relative_to(ROOT).as_posix()
        for line_number, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            if re.search(r'quest|KilledMonsterCredit|KillCreditGO|GroupEventHappens', line, re.I):
                for value in set(re.findall(r'(?<![\w.])\d{1,6}(?=[uUlL]?\b)', line)):
                    if int(value) in quest_ids:
                        quest_refs[int(value)].append([rel, line_number, line.strip()[:240]])
            for token in set(re.findall(r'[A-Za-z_][\w]*', line)) & script_names:
                if ("class " in line or "struct " in line or "Register" in line or
                        "new " in line or f'"{token}"' in line):
                    if len(names[token]) < 16:
                        names[token].append([rel, line_number, line.strip()[:240]])
    release = binary.read_bytes()
    return quest_refs, {name: {"references": names[name],
                               "name_string_in_release": (name + "\0").encode() in release}
                        for name in sorted(script_names)}


class Audit:
    def __init__(self, evidence, min_level, max_level, include_zero_minimum_offers):
        self.e = e = evidence
        self.max_level = max_level
        self.quests = {number(r, "ID"): r for r in e.rows("quests")}
        self.addons = {number(r, "ID"): r for r in e.rows("addons")}
        self.prerequisites = quest_prerequisites(self.quests, self.addons)
        self.primary_scope = {q for q, r in self.quests.items()
                              if any(min_level <= number(r, k) <= max_level for k in ("QuestLevel", "MinLevel"))}
        self.scope = self.primary_scope.copy()
        if include_zero_minimum_offers:
            self.scope.update(q for q, r in self.quests.items() if number(r, "MinLevel") == 0)
        self.disabled = {number(r, "entry"): r["comment"] for r in e.rows("disabled")}
        objectives = list(e.rows("objectives"))
        self.objectives = group((r for r in objectives if number(r, "QuestID") in self.scope),
                                lambda r: number(r, "QuestID"))
        self.item_objective_quests = defaultdict(set)
        for objective in objectives:
            quest, kind, entry = integers(objective, "QuestID", "Type", "ObjectID")
            if kind == 1:
                self.item_objective_quests[entry].add(quest)
        self.lost_isles_gathering_rules = e.linked_lost_isles_gathering_rules()
        self.world_quest_rotations = group(e.optional_rows("world_quest_rotations"), lambda r: number(r, "QuestID"))
        self.world_quest_rotation_templates = group(e.optional_rows("world_quest_rotation_templates"),
                                                    lambda r: number(r, "QuestInfoID"))
        wrappers = self.world_quest_rotation_templates.get(LEGION_ASSAULT_WRAPPER, ())
        self.legion_assault_zones = set()
        for quest, row in self.quests.items():
            info, zone = integers(row, "QuestInfoID", "QuestSortID")
            if (quest not in self.disabled and info == LEGION_ASSAULT_WRAPPER and zone > 0
                    and any(direct_rotation(entry) for entry in self.world_quest_rotations.get(quest, ()))
                    and any(not number(template, "PrimaryID") and rotation_template_in_zone(template, zone)
                            for template in wrappers)):
                self.legion_assault_zones.add(zone)
        self.world_quest_alliance_analogs = {number(r, "alliance_quest")
                                            for r in e.optional_rows("world_quest_faction_analogs")}
        self.area_groups = defaultdict(set)
        members = e.native_rows("AreaGroupMember", lambda t, i: [t.value(i, 0), t.parents.get(i, 0)],
                                "hotfix_area_group_member" if (e.path / "hotfix_area_group_member.tsv").exists() else None,
                                lambda r: integers(r, "AreaID", "AreaGroupID"), layout=0x50AA43EE)
        for area, area_group in members.values():
            self.area_groups[area_group].add(area)
        self.native_objectives = group(
            e.native_rows("QuestObjective",
                          lambda t, i: [t.ids[i], t.parents.get(i, 0), *[t.value(i, j) for j in (3, 2, 1, 5, 6)]],
                          "hotfix_quest_objective",
                          lambda r: integers(r, "ID", "QuestID", "Type", "ObjectID", "Amount", "StorageIndex", "Flags"),
                          layout=0xDD995180).values(), lambda r: r[1])
        self.relations = group((r for r in e.rows("relations") if number(r, "quest") in self.scope),
                               lambda r: number(r, "quest"))
        self.adventure_offers = defaultdict(list)
        level_conditions = e.native_rows(
            "PlayerCondition", lambda t, i: [t.value(i, j) for j in (4, 5)],
            "hotfix_player_condition", lambda r: integers(r, "MinLevel", "MaxLevel"),
            index=2, layout=0x5B3DA113)
        journal = e.native_rows(
            "AdventureJournal", lambda t, i: [t.value(i, j) for j in (8, 15, 20)],
            "hotfix_adventure_journal", lambda r: integers(r, "QuestID", "ButtonActionType", "PlayerConditionID"),
            layout=0xB2FFA8DD)
        scouting_map = e.native_rows(
            "AdventureMapPOI", lambda t, i: [t.value(i, j) for j in (6, 4, 5)],
            "hotfix_adventure_map", lambda r: integers(r, "QuestID", "Type", "PlayerConditionID"),
            layout=0x0C288A82)
        for kind, catalog, quest_action in (("journal", journal, 3), ("scouting_map", scouting_map, 1)):
            for entry, (quest, action, condition) in catalog.items():
                if action != quest_action or quest not in self.scope:
                    continue
                levels = level_conditions.get(condition) if condition else [0, 0]
                self.adventure_offers[quest].append({
                    "type": kind, "id": entry, "condition": condition, "condition_levels": levels})
        self.creation_receipts = group(e.rows("character_creation_quests"), lambda r: number(r, "questid"))
        self.paragon_offers = defaultdict(list)
        paragons = e.native_rows(
            "ParagonReputation", lambda t, i: [t.value(i, j) for j in (1, 2, 0)],
            "hotfix_paragon_reputation", lambda r: integers(r, "QuestID", "FactionID", "LevelThreshold"),
            layout=0xD7712F98)
        for entry, (quest, faction, threshold) in paragons.items():
            if quest in self.scope:
                self.paragon_offers[quest].append([entry, faction, threshold])
        self.creatures = {number(r, "entry"): r for r in e.rows("creatures")}
        self.objects = {number(r, "entry"): r for r in e.rows("objects")}
        self.gossip_options = {(number(r, "MenuID"), number(r, "OptionID")): r for r in e.optional_rows("gossip_option_links")}
        self.native_objects = e.native_rows("GameObjects", lambda t, i: [t.value(i, 10), t.value(i, 6)],
                                            "hotfix_gameobjects", lambda r: integers(r, "TypeID", "DisplayID"),
                                            index=11, layout=0x597E8643)
        self.displays = e.native_rows("GameObjectDisplayInfo", lambda t, i: True)
        self.criteria = e.native_rows("CriteriaTree", lambda t, i: True, "hotfix_criteria_tree", lambda r: True)
        self.scenario_rewards = {}
        if (e.path / "hotfix_scenario_step.tsv").exists() and (e.path / "hotfix_scenario.tsv").exists():
            scenarios = e.native_rows("Scenario", lambda t, i: True, "hotfix_scenario", lambda r: True)
            steps = e.native_rows(
                "ScenarioStep", lambda t, i: [t.value(i, j) for j in (2, 4, 5, 6, 7)],
                "hotfix_scenario_step",
                lambda r: integers(r, "ScenarioID", "RewardQuestID", "OrderIndex", "Flags", "Criteriatreeid"),
                layout=0x201B0EFC)
            self.scenario_rewards = scenario_reward_sources(steps, scenarios, self.criteria)
        self.lfg_rewards = {}
        if (e.path / "hotfix_lfg_dungeons.tsv").exists():
            dungeon_entries = e.native_rows(
                "LFGDungeons", lambda t, i: [t.value(i, j) for j in (17, 13, 4)],
                "hotfix_lfg_dungeons", lambda r: integers(r, "TypeID", "MinLevel", "MaxLevel"),
                layout=0xF02081A0)
            self.lfg_rewards = lfg_reward_sources(e.optional_rows("lfg_dungeon_rewards"), dungeon_entries, self.quests)
        self.pvp_match_rewards = pvp_reward_sources(e.optional_rows("pvp_match_rewards"), self.quests)
        self.areas = e.native_rows("AreaTable", lambda t, i: "", "hotfix_area", lambda r: r["AreaName"])
        self.area_triggers = e.native_rows("AreaTrigger", lambda t, i: True, index=14)
        self.quest_poi = group(e.rows("quest_poi"), lambda r: number(r, "QuestID"))
        self.item_basics = e.native_rows("Item", lambda t, i: t.value(i, 1), "hotfix_item",
                                         lambda r: number(r, "ClassID"), layout=0x0DFCC83D)
        self.items = sparse_items(e)
        self.mission_quest_items = {}
        chart_rewards = [row for row in e.optional_rows("mission_rewards") if
                         integers(row, "MissionID", "RewardItemID", "ItemAmount") == [752, 128693, 1]]
        if chart_rewards and e.linked_object_symbols((
                ("?RecordLegendaryFleetClaim@Garrison@@", "Garrison.obj"),
                ("?HasLegendaryFleetChartReceipt@Garrison@@", "Garrison.obj"),
                ("?BonusRoll@Mission@@", "GarrisonMission.obj"))):
            self.mission_quest_items[39697, 128693] = {"mission": 752, "item_amount": 1}
        self.item_starters = group(((item, data) for item, data in self.items.items()
                                   if item in self.item_basics and data[1] in self.scope), lambda pair: pair[1][1])
        self.spells = e.native_rows("Spell", lambda t, i: True, "hotfix_spell", lambda r: True, layout=0x2273DFFF)
        self.casting_requirements = {
            spell: [area, focus] for spell, area, focus in e.native_rows(
                "SpellCastingRequirements", lambda t, i: [t.value(i, 0), signed(t.value(i, 2), 16), t.value(i, 3)],
                layout=0xD8B56E5D).values()
        }
        self.item_effects = group((r for r in e.native_rows(
            "ItemEffect", lambda t, i: [t.parents.get(i, 0), *[t.value(i, c) for c in (0, 7)],
                                       signed(t.value(i, 3), 16)],
            "hotfix_item_effect", lambda r: integers(r, "ItemID", "SpellID", "TriggerType", "Charges"),
            layout=0xA390FA40).values() if r[1] and r[2] in (0, 5)), lambda r: r[0])
        self.effects = group(e.native_rows(
            "SpellEffect", lambda t, i: [t.parents.get(i, 0), *[t.value(i, c) for c in (1, 3, 5, 12, 16)],
                                         *t.value(i, 26), *t.value(i, 28)],
            "hotfix_spell_effect", lambda r: integers(r, "SpellID", "Effect", "EffectIndex", "DifficultyID",
                                                     "EffectItemType", "EffectTriggerSpell", "EffectMiscValue1",
                                                     "EffectMiscValue2", "ImplicitTarget1", "ImplicitTarget2"),
            index=0, layout=0x3244098B).values(), lambda r: r[0])
        self.quest_spells = defaultdict(list)
        self.item_makers = defaultdict(list)
        self.credit = defaultdict(list)
        self.summons = defaultdict(list)
        for spell, effects in self.effects.items():
            for row in effects:
                _, kind, _, _, item, _, misc, _, _, _ = row
                if kind in (16, 150) and misc in self.scope:
                    self.quest_spells[misc].append(row)
                if item and kind in (24, 157, 206):
                    self.item_makers[item].append(row)
                if misc and kind in (90, 134):
                    self.credit[misc].append(row)
                # EffectTransmitted and personal-visibility summons also use MiscValue for the object entry.
                if misc and kind in (28, 50, 76, 104, 171):
                    self.summons[("npc" if kind == 28 else "go", misc)].append(["spell", spell, kind])

        self.smart = group(e.rows("smart"), lambda r: (number(r, "source_type"), number(r, "entryorguid")))
        self.smart_quest = defaultdict(list)
        self.smart_credit = defaultdict(list)
        self.smart_items = defaultdict(list)
        for (source, entry), rows in self.smart.items():
            for row in rows:
                event, event_arg, action, arg = integers(row, "event_type", "event_param1", "action_type", "action_param1")
                if (event in (19, 20) and event_arg in self.scope):
                    self.smart_quest[event_arg].append(row)
                if action in (6, 7, 15, 26, 211, 223) and arg in self.scope and arg != event_arg:
                    self.smart_quest[arg].append(row)
                if action in (12, 50, 220) and arg:
                    self.summons[("go" if action == 50 else "npc", arg)].append(["smart", source, entry, number(row, "id")])
                if action == 33 and arg:
                    self.smart_credit[arg].append(row)
                if action == 56 and arg:
                    self.smart_items[arg].append(row)
        for row in e.rows("summon_groups"):
            self.summons[("npc", number(row, "entry"))].append(
                ["summon_group", *integers(row, "summonerType", "summonerId", "groupId")])
        self.conditions = group(e.rows("conditions"), lambda r: tuple(integers(
            r, "SourceTypeOrReferenceId", "SourceGroup", "SourceEntry", "SourceId")))
        self.spell_conditions = defaultdict(list)
        for (source, _, spell, _), rows in self.conditions.items():
            if source in (13, 17):
                self.spell_conditions[spell].extend(rows)
        self.spell_checks = group(e.rows("spell_checks"), lambda r: number(r, "spellId"))
        self.spell_scripts = group(e.rows("spell_scripts"), lambda r: abs(number(r, "spell_id")))
        self.spell_destinations = {number(row, "id"): row for row in e.optional_rows("spell_destinations")}
        self.spell_click = group(e.rows("spell_click"), lambda r: number(r, "npc_entry"))
        self.spell_area = defaultdict(list)
        self.spell_area_by_spell = defaultdict(list)
        for row in e.rows("spell_area"):
            self.spell_area_by_spell[number(row, "spell")].append(row)
            for quest in set(integers(row, "quest_start", "quest_end")) & self.scope:
                self.spell_area[quest].append(row)
        self.phase_quests = defaultdict(list)
        self.phase_defs = {tuple(integers(r, "zoneId", "entry")): r for r in e.rows("phase_definitions")}
        for (source, zone, entry, _), rows in self.conditions.items():
            if source == 23:
                for quest in {number(r, "ConditionValue1") for r in rows
                              if number(r, "ConditionTypeOrReference") in (8, 9, 14, 28, 41)} & self.scope:
                    self.phase_quests[quest].append([self.phase_defs.get((zone, entry)), rows])
        self.object_actions = group(e.rows("object_actions"), lambda r: number(r, "entry"))
        self.object_visuals = group(e.rows("object_visuals"), lambda r: number(r, "questID"))
        self.event_relations = group(
            (*e.rows("npc_quest_events"), *e.rows("go_quest_events")), lambda r: number(r, "quest"))
        self.area_scripts = group(e.rows("area_scripts"), lambda r: number(r, "entry"))
        self.start_scripts = group(e.rows("db_quest_start"), lambda r: number(r, "id"))
        self.end_scripts = group(e.rows("db_quest_end"), lambda r: number(r, "id"))
        self.db_quest_credit = defaultdict(list)
        for table in ("db_quest_start", "db_quest_end", "db_event_scripts", "db_object_scripts"):
            for row in e.rows(table):
                command, value = integers(row, "command", "datalong")
                if command == 7 and value in self.scope:
                    self.db_quest_credit[value].append([table, row])
                elif command == 10 and value:
                    self.summons[("npc", value)].append([table, number(row, "id")])

        self.reverse_credit = defaultdict(list)
        self.npc_loot = defaultdict(list)
        self.go_loot = defaultdict(list)
        self.go_quest_items = defaultdict(list)
        self.focus_objects = defaultdict(list)
        for npc, row in self.creatures.items():
            for alias in set(integers(row, "KillCredit1", "KillCredit2")) - {0}:
                self.reverse_credit[alias].append(npc)
            for kind, field in (("creature", "lootid"), ("pickpocket", "pickpocketloot"), ("skinning", "skinloot")):
                if loot := number(row, field):
                    self.npc_loot[kind, loot].append(npc)
        for obj, row in self.objects.items():
            if loot := self.object_loot_key(row):
                self.go_loot[loot].append(obj)
            if number(row, "type") == 8:
                self.focus_objects[number(row, "Data0")].append(obj)
            for item in set(integers(row, *(f"questItem{i}" for i in range(1, 7)))) - {0}:
                self.go_quest_items[item].append(obj)
        self.spawns = {}
        self.garrison_spawns = {
            kind: group((row for row in e.optional_rows(table) if number(row, "map") in GARRISON_MAP_FAMILIES
                         and number(row, "plotID") > 0), lambda row: number(row, "id"))
            for kind, table in (("npc", "garrison_creature_spawns"), ("go", "garrison_object_spawns"))
        }
        for kind, prefix in (("npc", "creature"), ("go", "object")):
            events = group(e.rows(f"{prefix}_events"), lambda r: number(r, "guid"))
            pools = group(e.rows(f"{prefix}_pools"), lambda r: number(r, "guid"))
            self.spawns[kind] = group(e.rows(f"{prefix}_spawns"), lambda r: number(r, "id"))
            for rows in self.spawns[kind].values():
                for row in rows:
                    guid = number(row, "guid")
                    row["events"] = [number(r, "eventEntry") for r in events.get(guid, [])]
                    row["pools"] = [number(r, "pool_entry") for r in pools.get(guid, [])]
        self.tracking_kills = {}
        if (e.path / "creature_vignettes.tsv").exists() and (e.path / "hotfix_vignette.tsv").exists():
            vignettes = e.native_rows("Vignette", lambda t, i: t.value(i, 6), "hotfix_vignette",
                                     lambda r: number(r, "VisibleTrackingQuestID"), layout=0x52E3B381)
            self.tracking_kills = self.vignette_kills(e.rows("creature_vignettes"), vignettes)
        self.tracking_turnins = self.smart_tracking_turnins()
        self.tracking_sets = {}
        transmog_tables = ("hotfix_transmog_set", "hotfix_transmog_set_item")
        if all((e.path / (name + ".tsv")).exists() for name in transmog_tables) and e.linked_transmog_tracking():
            sets = e.native_rows("TransmogSet", lambda t, i: [t.value(i, 6), t.value(i, 7)],
                                 "hotfix_transmog_set", lambda r: integers(r, "TrackingQuestID", "ClassMask"),
                                 index=4, layout=0xBEDFD7D1)
            pieces = e.native_rows("TransmogSetItem", lambda t, i: t.value(i, 1), "hotfix_transmog_set_item",
                                   lambda r: number(r, "TransmogSetID"), index=0, layout=0x0E96B3A2)
            piece_counts = Counter(pieces.values())
            self.tracking_sets = group(([quest, item_set, class_mask, piece_counts[item_set]]
                                        for item_set, (quest, class_mask) in sets.items()
                                        if quest in self.scope and piece_counts[item_set]), lambda row: row[0])
        self.loot = defaultdict(list)
        self.references = defaultdict(list)
        for kind in (*LOOT_SOURCE, "zone"):
            for row in e.rows(f"loot_{kind}"):
                item, currency, reference = integers(row, "Item", "Currency", "Reference")
                if reference and float(row["Chance"]) >= 0:
                    self.references[abs(reference)].append((kind, row))
                if item and not currency:
                    self.loot[item].append((kind, row))
        self.vendors = group(e.rows("vendor_items"), lambda r: number(r, "item"))
        package_items = group(e.native_rows(
            "QuestPackageItem", lambda t, i: [t.value(i, 0), t.value(i, 1)],
            "hotfix_quest_package" if (e.path / "hotfix_quest_package.tsv").exists() else None,
            lambda r: integers(r, "ItemID", "PackageID"), layout=0xCF9401CF).values(), lambda pair: pair[1])
        self.rewards = defaultdict(list)
        reward_columns = [f"RewardItem{i}" for i in range(1, 5)]
        reward_columns += [f"RewardChoiceItemID{i}" for i in range(1, 7)]
        for quest, row in self.quests.items():
            package_id = number(row, "QuestPackageID")
            items = set(integers(row, *reward_columns))
            if package_id:
                items.update(item for item, _ in package_items.get(package_id, []))
            for item in items - {0}:
                self.rewards[item].append(quest)
        self.cpp_names = set()

    @staticmethod
    def object_loot_key(row):
        kind = number(row, "type")
        return number(row, "Data0" if kind == 51 else "Data1") if kind in (3, 25, 50, 51) else 0

    def vignette_kills(self, bindings, vignettes):
        routes = defaultdict(list)
        for binding in bindings:
            actor, vignette = integers(binding, "entry", "VignetteID")
            quest = vignettes.get(vignette)
            if quest not in self.scope or quest in self.disabled:
                continue
            creature = self.creatures.get(actor)
            if not (number(self.quests[quest], "Flags") & QUEST_FLAGS_TRACKING) or not creature:
                continue
            # The kill dispatcher reads VisibleTrackingQuestID from the Vignette.
            if number(creature, "unit_flags") & UNIT_FLAGS_BLOCKING_ATTACK:
                continue
            spawns = [number(spawn, "guid") for spawn in self.spawns["npc"].get(actor, ())
                      if number(spawn, "spawnMask") and not number(spawn, "unit_flags") & UNIT_FLAGS_BLOCKING_ATTACK]
            if spawns:
                routes[quest].append({"entry": actor, "vignette": vignette, "spawns": spawns})
        return routes

    def smart_tracking_turnins(self):
        routes = defaultdict(list)
        receivers = {(quest, number(row, "id")) for quest, rows in self.relations.items() for row in rows
                     if row["kind"] == "npc_end" and quest not in self.disabled}
        for (source, actor), rows in self.smart.items():
            creature = self.creatures.get(actor, {})
            if source != 0 or creature.get("AIName") != "SmartAI":
                continue
            spawns = [number(row, "guid") for row in self.spawns["npc"].get(actor, ()) if number(row, "spawnMask")]
            if not spawns:
                continue
            for row in rows:
                event, action, target, chance = integers(row, "event_type", "action_type", "target_type", "event_chance")
                if (event, action, target, chance) != (20, 85, 7, 100):
                    continue
                event_id, predecessor, spell = integers(row, "id", "event_param1", "action_param1")
                if ((predecessor, actor) not in receivers or spell not in self.spells or
                        any(integers(row, "event_phase_mask", "event_flags", "event_param2", "event_param3",
                                     "event_param4", "action_param2")) or
                        self.conditions.get((22, event_id + 1, actor, 0)) or self.spell_conditions.get(spell) or
                        self.spell_checks.get(spell) or self.spell_scripts.get(spell)):
                    continue
                for effect in self.effects.get(spell, ()):
                    _, kind, index, difficulty, _, _, quest, _, target_a, target_b = effect
                    if ((kind, difficulty, target_a, target_b) != (16, 0, 1, 0) or quest not in self.scope or
                            quest in self.disabled or not number(self.quests[quest], "Flags") & QUEST_FLAGS_TRACKING):
                        continue
                    # The quest-complete effect rewards a hidden tracking flag on the invoker.
                    routes[quest].append({"entry": actor, "spawns": spawns, "prerequisite_turn_in": predecessor,
                                          "event": event_id, "spell": spell, "effect": index})
        return routes

    def record_script(self, name):
        if name not in (None, "", "NULL", "SmartAI", "SmartGameObjectAI"):
            self.cpp_names.add(name)
            return name
        return None

    def lost_isles_script_credit(self, quest, objective, credit, amount, provided_item):
        route = LOST_ISLES_SCRIPT_CREDIT.get((quest, objective, credit, amount))
        if route is None:
            return None
        item, spell, click, script, symbol, creatures = route
        if (provided_item != item or spell not in self.spells or
                not any(effect[1] == spell and effect[2] == 0 for effect in self.item_effects.get(item, ())) or
                (click and click not in self.spells)):
            return None
        actors = sorted(entry for entry in creatures
                        if self.creatures.get(entry, {}).get("ScriptName") == script
                        and any(number(row, "map") == 648 and number(row, "spawnMask")
                                for row in self.spawns["npc"].get(entry, ()))
                        and (not click or any(number(row, "spell_id") == click for row in self.spell_click.get(entry, ()))))
        if not actors or not self.e.linked_object_symbols(((symbol, ("scripts:lost_isles.obj", "lost_isles.obj")),)):
            return None
        self.record_script(script)
        return {"actors": actors, "map": 648, "item": item, "spell": spell, "spell_click": click,
                "script": script, "linked_handler": symbol}

    def lost_isles_mine_cart_credit(self, quest, objective, credit, amount):
        if (quest, objective, credit, amount) != (25184, 265596, 39335, 1):
            return None
        offer, cart, receiver = 39341, 39329, 38124
        offer_script, cart_script = "npc_lost_isles_mine_cart_offer", "npc_lost_isles_mine_cart"
        summon_script, exit_script = "spell_lost_isles_summon_mine_cart", "spell_lost_isles_mine_cart_exit"
        relations = {(row["kind"], number(row, "id")) for row in self.relations.get(quest, ())}
        if not {("npc_start", offer), ("npc_end", receiver)} <= relations:
            return None
        if any(self.creatures.get(entry, {}).get("ScriptName") != script
               for entry, script in ((offer, offer_script), (cart, cart_script))):
            return None
        if any(integers(row, "event_type", "event_param1", "action_type") == [19, quest, 62]
               for row in self.smart.get((0, offer), ())):
            return None
        for entry, guid, mask in ((offer, 242666, 16384), (receiver, 242693, 32768)):
            if not any(integers(row, "guid", "map", "phaseMask") == [guid, 648, mask] and number(row, "spawnMask")
                       for row in self.spawns["npc"].get(entry, ())):
                return None
        if number(self.spell_destinations.get(73746, {}), "target_map") != 648:
            return None
        if not any(integers(row, "area", "autocast", "quest_start", "quest_start_status", "quest_end", "quest_end_status")
                   == [4720, 1, quest, 66, 25265, 43] for row in self.spell_area_by_spell.get(73756, ())):
            return None
        for spell, script in ((73746, summon_script), (73755, exit_script)):
            if not any(row["ScriptName"] == script for row in self.spell_scripts.get(spell, ())):
                return None
        for spell, kind, index, trigger, misc, properties, target in (
                (73759, 140, 0, 73746, 0, 0, 25), (73746, 28, 0, 0, cart, 827, 46),
                (73755, 90, 1, 0, credit, 0, 92)):
            if not any((row[1], row[2], row[5], row[6], row[7], row[8]) == (kind, index, trigger, misc, properties, target)
                       for row in self.effects.get(spell, ())):
                return None
        handlers = ("?OnQuestAccept@npc_lost_isles_mine_cart_offer@", "?UpdateLifecycle@npc_lost_isles_mine_cart@",
                    "?Summon@spell_lost_isles_summon_mine_cart@", "?GuardCredit@spell_lost_isles_mine_cart_exit@")
        if not self.e.linked_object_symbols(tuple((handler, ("lost_isles_mine_cart.obj", "scripts:lost_isles_mine_cart.obj"))
                                                  for handler in handlers)):
            return None
        for script in (offer_script, cart_script, summon_script, exit_script):
            self.record_script(script)
        return {"map": 648, "offer": [offer, 242666], "vehicle": cart, "receiver": [receiver, 242693],
                "spells": [73759, 73746, 73747, 73755], "linked_handlers": handlers}

    def lost_isles_soulstone_credit(self, quest, objective, credit, amount):
        if (quest, objective, credit, amount) != (25123, 266993, 39276, 1):
            return None

        item, spell, boss = 52481, 73702, 39194
        script = "spell_lost_isles_destroy_soulstone"
        if (spell not in self.spells or
                not any(effect[1:3] == [spell, 0] for effect in self.item_effects.get(item, ())) or
                [spell, 3, 0, 0, 0, 0, 0, 0, 25, 0] not in self.effects.get(spell, ()) or
                not any(number(row, "spell_id") == spell and row["ScriptName"] == script
                        for row in self.spell_scripts.get(spell, ()))):
            return None

        target = self.conditions.get((13, 1, spell, 0), ())
        if not any(integers(row, "ElseGroup", "ConditionTypeOrReference", "ConditionTarget", "ConditionValue1",
                            "ConditionValue2", "ConditionValue3", "NegativeCondition") == [0, 31, 0, 3, boss, 0, 0]
                   for row in target):
            return None

        placements = sorted(number(row, "guid") for row in self.spawns["npc"].get(boss, ())
                            if integers(row, "map", "zoneId") == [648, 4720] and number(row, "spawnMask"))
        corpse_loot = any(route[0] == "creature" and boss in route[2] and route[5]
                          for route in self.loot_routes(item))
        if not placements or not corpse_loot:
            return None

        handlers = ("?CheckTarget@" + script + "@@", "?DestroySoulstone@" + script + "@@")
        if not self.e.linked_object_symbols(tuple((handler, ("lost_isles.obj", "scripts:lost_isles.obj"))
                                                  for handler in handlers)):
            return None
        self.record_script(script)
        return {"map": 648, "corpse_entry": boss, "corpse_placements": placements, "item": item, "spell": spell,
                "script": script, "linked_handlers": handlers}

    def ghostlands_aquantion_credit(self, quest, objective, credit, amount, provided_item):
        if (quest, objective, credit, amount, provided_item) != (9174, 259168, 16292, 1, 22675):
            return None
        altar, spawn, lock, spell = 181157, 11750, 1637, 28226
        altar_script, spell_script = "go_aquantion_altar", "spell_aquantion_medallions"
        template = self.objects.get(altar, {})
        if (credit not in self.creatures or template.get("ScriptName") != altar_script or
                integers(template, "type", "Data0", "Data1", "Data2") != [10, lock, quest, 0] or
                not any(integers(row, "guid", "map", "zoneId") == [spawn, 530, 3433] and number(row, "spawnMask")
                        for row in self.spawns["go"].get(altar, ()))):
            return None
        if (not any(effect[1:3] == [spell, 0] for effect in self.item_effects.get(provided_item, ())) or
                not any(effect[1] == 33 and effect[3] == 0 and 23 in effect[8:10]
                        for effect in self.effects.get(spell, ())) or
                not any(row["ScriptName"] == spell_script for row in self.spell_scripts.get(spell, ()))):
            return None
        handlers = ("?CanOpen@go_aquantion_altar@", "?OnOpened@go_aquantion_altar@", "?UpdateAI@go_aquantion_altar@")
        objects = ("scripts:zone_ghostlands.obj", "zone_ghostlands.obj")
        if not self.e.linked_object_symbols(tuple((handler, objects) for handler in handlers)):
            return None
        self.record_script(altar_script)
        self.record_script(spell_script)
        return {"map": 530, "zone": 3433, "altar": [altar, spawn], "lock": lock, "item": provided_item,
                "spell": spell, "summoned_actor": credit, "scripts": [altar_script, spell_script], "linked_handlers": handlers}

    def desolace_kodo_roundup_credit(self, quest, objective, credit, amount, provided_item):
        if (quest, objective, credit, amount, provided_item) != (5561, 258025, 11627, 3, 13892):
            return None
        tame, tamer_aura, follow_aura, gossip_aura = 18153, 18172, 18377, 18362
        if (not {tame, tamer_aura, follow_aura, gossip_aura}.issubset(self.spells) or
                not any(effect[1:3] == [tame, 0] for effect in self.item_effects.get(provided_item, ()))):
            return None
        smeed, spawn = 11596, 173285
        relations = {(relation["kind"], number(relation, "id")) for relation in self.relations.get(quest, ())}
        if not {("npc_start", smeed), ("npc_end", smeed)} <= relations:
            return None

        def placements(entry):
            return sorted(number(row, "guid") for row in self.spawns["npc"].get(entry, ())
                          if integers(row, "map", "zoneId") == [1, 405] and number(row, "spawnMask"))

        script = "npc_aged_dying_ancient_kodo"
        wild = {entry: placements(entry) for entry in (4700, 4701, 4702)}
        if (spawn not in placements(smeed) or not all(wild.values()) or
                any(self.creatures.get(entry, {}).get("ScriptName") != script for entry in (*wild, credit))):
            return None
        handlers = ("?SpellHit@npc_aged_dying_ancient_kodoAI@", "?OnGossipHello@npc_aged_dying_ancient_kodo@@")
        if not self.e.linked_object_symbols(tuple((handler, ("scripts:zone_desolace.obj", "zone_desolace.obj")) for handler in handlers)):
            return None
        self.record_script(script)
        return {"map": 1, "zone": 405, "actors": wild, "receiver": [smeed, spawn], "tamed_actor": credit,
                "item": provided_item, "spells": [tame, tamer_aura, follow_aura, gossip_aura],
                "script": script, "linked_handlers": handlers}

    def cooking_the_books_credit(self, quest):
        if quest != 39003:
            return {}
        triggers = (10126, 10193)
        trigger_script = "at_talador_cooking_the_books"
        cordana_script = "npc_talador_cordana_library"
        tome_script = "npc_talador_library_tome"
        felblind_script = "spell_talador_cordana_felblind"
        if (any(trigger not in self.area_triggers or
                not any(row["ScriptName"] == trigger_script for row in self.area_scripts.get(trigger, ()))
                for trigger in triggers) or
                self.creatures.get(94054, {}).get("ScriptName") != cordana_script or
                self.creatures.get(94156, {}).get("ScriptName") != tome_script or
                not any(row["ScriptName"] == felblind_script for row in self.spell_scripts.get(186481, ())) or
                [186481, 90, 1, 0, 0, 0, 94054, 0, 22, 7] not in self.effects.get(186481, ())):
            return {}

        trigger = "?OnTrigger@at_talador_cooking_the_books@"
        gossip = "?OnGossipSelect@npc_talador_cordana_library@"
        delivery = "?SetGUID@npc_talador_library_cordana@"
        felblind = "?SelectOwner@spell_talador_cordana_felblind@"
        credit = "?EffectKillCreditPersonal@Spell@@"
        guard = "?CanReceiveConfrontation@CookingTheBooks@@"
        talador = ("zone_talador.obj", "scripts:zone_talador.obj")
        if not self.e.linked_object_symbols((
                (trigger, talador), (gossip, talador), (delivery, talador), (felblind, talador),
                (credit, ("SpellEffects.obj", "game:SpellEffects.obj")),
                (guard, ("Player.obj", "game:Player.obj")))):
            return {}
        return {
            (278780, 94052, 1): {"area_triggers": triggers, "script": trigger_script,
                                 "linked_handlers": [trigger]},
            (278781, 94053, 1): {"actor": 94054, "summoned_by": triggers[1], "script": cordana_script,
                                 "linked_handlers": [trigger, gossip, delivery]},
            (278782, 94054, 1): {"actor": 94054, "tome": 94156, "spell": 186481,
                                 "scripts": [cordana_script, tome_script, felblind_script],
                                 "linked_handlers": [felblind, credit, guard]},
        }

    def mo_better_shredder_credit(self, quest):
        if quest != 27622:
            return {}
        wreck, spell = 46100, 85897
        wreck_script = "npc_mo_better_shredder"
        signal_script = "spell_mo_better_shredder_signal"
        if (self.creatures.get(wreck, {}).get("ScriptName") != wreck_script or
                not any(integers(row, "spell_id", "cast_flags", "user_type") == [spell, 1, 0]
                        for row in self.spell_click.get(wreck, ())) or
                not any(row["ScriptName"] == signal_script for row in self.spell_scripts.get(spell, ()))):
            return {}

        signal_effects = self.effects.get(spell, ())
        if ([spell, 28, 0, 0, 0, 0, 46112, 61, 49, 0] not in signal_effects or
                [spell, 134, 1, 0, 0, 0, 46108, 0, 1, 0] not in signal_effects or
                not any(integers(row, "ElseGroup", "ConditionTypeOrReference", "ConditionTarget", "ConditionValue1",
                                 "ConditionValue2", "ConditionValue3", "NegativeCondition") == [0, 9, 0, quest, 0, 0, 0]
                        for row in self.conditions.get((18, wreck, spell, 0), ())) or
                not {46112, 45189, 46098}.issubset(self.creatures)):
            return {}
        spawns = sorted(number(row, "guid") for row in self.spawns["npc"].get(wreck, ())
                        if integers(row, "map", "zoneId") == [0, 4922] and number(row, "spawnMask"))
        handlers = ("?CompleteSignal@spell_mo_better_shredder_signal@", "?Begin@npc_mo_better_shredder@",
                    "?UpdateAI@npc_mo_better_shredder@")
        if not spawns or not self.e.linked_object_symbols(tuple(
                (handler, ("mo_better_shredder.obj", "scripts:mo_better_shredder.obj")) for handler in handlers)):
            return {}
        return {
            (264806, 46108, 1): {"wreck": wreck, "placements": spawns, "spell": spell, "salvage_expert": 46112,
                                 "scripts": [wreck_script, signal_script], "linked_handlers": handlers[:2]},
            (264807, 46109, 1): {"wreck": wreck, "placements": spawns, "attackers": [45189, 46098],
                                 "scripts": [wreck_script, signal_script], "linked_handlers": handlers},
        }

    def outland_transform_credit(self, quest, objective, credit, amount, provided_item):
        if (quest, objective, credit, amount, provided_item) == (10190, 261207, 19595, 10, 28369):
            zone, giver, giver_spawn, original, spell = 3523, 19578, 23686, 18879, 34219
            effect = [spell, 6, 0, 0, 0, 0, 0, 0, 25, 0]
            script, obj = "mob_phase_hunter", "zone_netherstorm.obj"
            symbols = (("?EnterCombat@mob_phase_hunterAI@mob_phase_hunter@@", ("scripts:" + obj, obj)),
                       ("?UpdateAI@mob_phase_hunterAI@mob_phase_hunter@@", ("scripts:" + obj, obj)))
            if self.creatures.get(original, {}).get("ScriptName") != script:
                return None
        elif (quest, objective, credit, amount, provided_item) == (10255, 252821, 16992, 1, 23337):
            zone, giver, giver_spawn, original, spell = 3483, 16991, 13249, 16880, 34665
            effect = [spell, 3, 0, 0, 0, 0, 0, 0, 25, 0]
            script, obj = "spell_q10255_administer_antidote", "spell_quest.obj"
            symbols = (("?GetSpellScript@spell_q10255_administer_antidote@@", ("scripts:" + obj, obj)),
                       ("?HandleDummy@spell_generic_quest_update_entry_SpellScript@@", ("scripts:" + obj, obj)))
            if not any(number(row, "spell_id") == spell and row["ScriptName"] == script
                       for row in self.spell_scripts.get(spell, ())):
                return None
        elif (quest, objective, credit, amount, provided_item) == (10369, 261656, 20680, 1, 29513):
            zone, giver, giver_spawn, original, spell = 3483, 19361, 22790, 19354, 35460
            effect = [spell, 6, 1, 0, 0, 35463, 0, 0, 6, 0]
            script = "SmartAI"
            if not any(integers(row, "ElseGroup", "ConditionTypeOrReference", "ConditionTarget", "ConditionValue1",
                                "ConditionValue2", "ConditionValue3", "NegativeCondition") == [0, 9, 0, quest, 0, 0, 0]
                       for row in self.conditions.get((17, 0, spell, 0), ())):
                return None
        elif (quest, objective, credit, amount, provided_item) == (10426, 253250, 20983, 10, 29818):
            zone, giver, giver_spawn, original, spell = 3523, 20871, 27207, 20774, 35772
            effect = [spell, 3, 0, 0, 0, 0, 0, 0, 25, 38]
            script = "SmartAI"
        else:
            return None

        if script == "SmartAI":
            if self.creatures.get(original, {}).get("AIName") != script:
                return None
            preserve_combat = int(quest == 10369)
            if not any(integers(row, "id", "link", "event_type", "event_phase_mask", "event_chance", "event_flags",
                                "event_param1", "action_type", "action_param1", "action_param2", "action_param3", "target_type")
                       == [2, 0, 8, 0, 100, 0, spell, 36, credit, preserve_combat, preserve_combat, 1] and not row["Difficulties"]
                       for row in self.smart.get((0, original), ())):
                return None
            symbols = (("?SpellHit@SmartAI@@", "SmartAI.obj"), ("?ProcessAction@SmartScript@@", "SmartScript.obj"),
                       ("?UpdateEntry@Creature@@", "Creature.obj"))

        def placements(entry):
            return sorted(number(row, "guid") for row in self.spawns["npc"].get(entry, ())
                          if integers(row, "map", "zoneId") == [530, zone] and number(row, "spawnMask"))

        original_spawns = placements(original)
        relations = {(relation["kind"], number(relation, "id")) for relation in self.relations.get(quest, ())}
        if (not {giver, original, credit}.issubset(self.creatures) or not original_spawns or
                giver_spawn not in placements(giver) or not {("npc_start", giver), ("npc_end", giver)} <= relations or
                spell not in self.spells or effect not in self.effects.get(spell, ()) or
                not any(row[1:3] == [spell, 0] for row in self.item_effects.get(provided_item, ()))):
            return None

        if not any(integers(row, "ElseGroup", "ConditionTypeOrReference", "ConditionTarget", "ConditionValue1",
                            "ConditionValue2", "ConditionValue3", "NegativeCondition") == [0, 31, 1, 3, original, 0, 0]
                   for row in self.conditions.get((17, 0, spell, 0), ())):
            return None
        if not self.e.linked_object_symbols(symbols):
            return None
        if script != "SmartAI":
            self.record_script(script)
        return {"map": 530, "zone": zone, "source_actor": original, "source_placements": original_spawns,
                "transformed_actor": credit, "giver": [giver, giver_spawn], "item": provided_item, "spell": spell,
                "script": script, "linked_handlers": tuple(handler for handler, _ in symbols)}

    def netherstorm_manaforge_credit(self, quest, objective, credit, amount):
        routes = (
            (183770, 9991, 20209, 8036, 29366, ((10299, 258235), (10329, 262308))),
            (183956, 10190, 20417, 8113, 29396, ((10321, 261908), (10330, 259093))),
            (184311, 10440, 20418, 8115, 29397, ((10322, 262046), (10338, 261772))),
            (184312, 10441, 20440, 8116, 29411, ((10323, 261790), (10365, 260805))),
        )
        for console, spawn, controller, menu, crystal, branches in routes:
            if credit != controller or amount != 1 or (quest, objective) not in branches:
                continue
            console_script, controller_script = "go_manaforge_control_console", "npc_manaforge_control_console"
            template = self.objects.get(console, {})
            option = self.gossip_options.get((menu, 0), {})
            if (template.get("ScriptName") != console_script or integers(template, "type", "Data3") != [2, menu] or
                    self.creatures.get(controller, {}).get("ScriptName") != controller_script or
                    number(option, "OptionBroadcastTextID") != 18119 or number(option, "ActionMenuID") != 0):
                return None
            if not any(integers(row, "guid", "map", "zoneId") == [spawn, 530, 3523] and number(row, "spawnMask")
                       for row in self.spawns["go"].get(console, ())):
                return None
            if not any(integers(row, "Type", "ObjectID", "Amount") == [1, crystal, 1]
                       for row in self.objectives.get(quest, ())):
                return None
            conditions = {tuple(integers(row, "ElseGroup", "ConditionTypeOrReference", "ConditionTarget",
                                         "ConditionValue1", "ConditionValue2", "ConditionValue3", "NegativeCondition"))
                          for row in self.conditions.get((15, menu, 0, 0), ())}
            for branch, (quest_id, _) in enumerate(branches):
                if not {(branch, 9, 0, quest_id, 0, 0, 0), (branch, 2, 0, crystal, 1, 0, 0)} <= conditions:
                    return None
            handlers = ("?GossipSelect@ConsoleAI@go_manaforge_control_console@@",
                        "?Begin@ConsoleAI@go_manaforge_control_console@@",
                        "?UpdateAI@npc_manaforge_control_consoleAI@npc_manaforge_control_console@@")
            if not self.e.linked_object_symbols(tuple((symbol, ("scripts:zone_netherstorm.obj", "zone_netherstorm.obj"))
                                                       for symbol in handlers)):
                return None
            self.record_script(console_script)
            self.record_script(controller_script)
            return {"map": 530, "zone": 3523, "console": [console, spawn], "menu": menu, "option": 0,
                    "item": crystal, "controller": controller, "scripts": [console_script, controller_script],
                    "linked_handlers": handlers}
        return None

    def netherstorm_talbuk_credit(self, quest, objective, credit, amount, provided_item):
        if (quest, objective, credit, amount, provided_item) != (10427, 255965, 20982, 12, 29817):
            return None
        tag, reward, giver, giver_spawn = 35771, 40347, 20871, 27207
        if (not {tag, reward}.issubset(self.spells) or
                not any(row[1:3] == [tag, 0] for row in self.item_effects.get(provided_item, ())) or
                [tag, 3, 0, 0, 0, 0, 0, 0, 25, 38] not in self.effects.get(tag, ()) or
                [reward, 134, 0, 0, 0, 0, credit, 0, 25, 0] not in self.effects.get(reward, ())):
            return None

        def guards(source, group, entry):
            return {tuple(integers(row, "ElseGroup", "ConditionTypeOrReference", "ConditionTarget", "ConditionValue1",
                                   "ConditionValue2", "ConditionValue3", "NegativeCondition"))
                    for row in self.conditions.get((source, group, entry, 0), ())}

        admission = {(0, 9, 0, quest, 0, 0, 0), (0, 36, 1, 0, 0, 0, 0), (0, 1, 1, 42648, 0, 0, 1)}
        if (guards(17, 0, tag) != admission or
                guards(13, 1, tag) != {(0, 31, 0, 3, 20610, 0, 0), (1, 31, 0, 3, 20777, 0, 0)}):
            return None

        def placements(entry):
            return sorted(number(row, "guid") for row in self.spawns["npc"].get(entry, ())
                          if integers(row, "map", "zoneId", "areaId") == [530, 3523, 3738] and number(row, "spawnMask"))

        related = {(relation["kind"], number(relation, "id")) for relation in self.relations.get(quest, ())}
        if giver_spawn not in placements(giver) or not {("npc_start", giver), ("npc_end", giver)} <= related:
            return None
        animals = {}
        for original, event in ((20610, 3), (20777, 2)):
            if (self.creatures.get(original, {}).get("AIName") != "SmartAI" or guards(22, event + 1, original) != admission or
                    not any(integers(row, "id", "link", "event_type", "event_flags", "event_param1", "action_type",
                                     "action_param1", "action_param2", "target_type") == [event, 5, 8, 1, tag, 11, reward, 18, 7]
                            for row in self.smart.get((0, original), ()))):
                return None
            animals[original] = placements(original)
            if not animals[original]:
                return None
        handlers = (("?SpellHit@SmartAI@@", "SmartAI.obj"), ("?ProcessAction@SmartScript@@", "SmartScript.obj"),
                    ("?EffectKillCredit@Spell@@", ("game:SpellEffects.obj", "SpellEffects.obj")))
        if not self.e.linked_object_symbols(handlers):
            return None
        return {"map": 530, "zone": 3523, "giver": [giver, giver_spawn], "tagged_actors": animals, "item": provided_item,
                "spells": [tag, reward], "linked_handlers": [handler for handler, _ in handlers]}

    def durotar_second_sight_credit(self, quest, objective, credit, amount):
        if (quest, objective, credit, amount) != (40982, 281587, 102563, 1):
            return None
        spell = 188501
        script = "npc_100874_illidari_enforcer_dh_questline"
        symbol = "?UpdateAI@npc_100874_illidari_enforcer_dh_questlineAI@npc_100874_illidari_enforcer_dh_questline@@"
        relations = {(relation["kind"], number(relation, "id")) for relation in self.relations.get(quest, ())}
        if not {("npc_start", 100873), ("npc_end", 100873)} <= relations:
            return None
        if (self.creatures.get(100874, {}).get("ScriptName") != script or spell not in self.spells or
                not any(row[1] == 6 and row[8] == 1 for row in self.effects.get(spell, ())) or
                "7531" not in self.phase_defs.get((14, 3), {}).get("phaseId", "").split()):
            return None
        placements = {entry: [number(row, "guid") for row in self.spawns["npc"].get(entry, ())
                              if integers(row, "map", "zoneId", "areaId") == [1, 14, 4982] and
                              number(row, "spawnMask") and "7531" in row["PhaseId"].split()]
                      for entry in (100873, 100874)}
        if not all(placements.values()) or not self.e.linked_object_symbols(((symbol, "zone_durotar.obj"),)):
            return None
        self.record_script(script)
        return {"actors": [100874], "map": 1, "phase": 7531, "spell": spell, "script": script,
                "placements": placements, "linked_handler": symbol}

    @cache
    def actor(self, kind, entry):
        if kind == "go":
            record = self.objects.get(entry)
            if not record and entry in self.native_objects:
                return {"entry": entry, "db2_only_template": self.native_objects[entry],
                        **self.spawn_info(kind, entry)}
        else:
            record = self.creatures.get(entry)
        info = {"entry": entry, "template_present": bool(record), **self.spawn_info(kind, entry)}
        if not record:
            return info
        info["script"] = self.record_script(record["ScriptName"])
        info["ai"] = record["AIName" if kind == "npc" else "AiName"]
        info["smart_rows"] = len(self.smart.get((0 if kind == "npc" else 1, entry), []))
        spawn_rows = self.spawns[kind].get(entry, [])
        source = 0 if kind == "npc" else 1
        info["spawn_specific_smart_rows"] = sum(len(self.smart.get((source, -number(r, "guid")), [])) for r in spawn_rows)
        if kind == "npc":
            info.update(name=record["Name1"], npc_flags=number(record, "npcflag"),
                        unit_flags=number(record, "unit_flags"),
                        levels=integers(record, "minlevel", "maxlevel", "LevelScalingMin", "LevelScalingMax"),
                        spellclick=[{"spell": number(r, "spell_id"), "conditions": self.conditions.get(
                            (18, entry, number(r, "spell_id"), 0), [])} for r in self.spell_click.get(entry, [])])
        else:
            kind_id = number(record, "type")
            quest_column = {3: "Data8", 5: "Data5", 8: "Data4", 10: "Data1", 50: "Data8"}.get(kind_id)
            info.update(name=record["name"], type=kind_id, flags=number(record, "flags"),
                        display=number(record, "displayId"), loot=self.object_loot_key(record),
                        quest_gate=number(record, quest_column) if quest_column else 0,
                        actions=self.object_actions.get(entry, []))
        return info

    def spawn_info(self, kind, entry):
        spawns = self.spawns[kind].get(entry, [])
        info = {"spawn_count": len(spawns), "maps": sorted({number(r, "map") for r in spawns}),
                "zones": sorted({number(r, "zoneId") for r in spawns}),
                "static_unphased_ungated_count": sum(not (r["events"] or r["pools"] or
                    r["PhaseId"] not in ("0", "") or number(r, "phaseMask") not in (0, 1) or
                    (kind == "go" and number(r, "spawntimesecs") < 0)) for r in spawns),
                "spawn_sample": [[*row_values(r, "guid map zoneId areaId spawnMask PhaseId phaseMask position_x position_y position_z"),
                                  r["events"], r["pools"]] for r in spawns[:SPAWN_SAMPLE]],
                "summon_references": self.summons.get((kind, entry), [])}
        if garrison := self.garrison_spawns[kind].get(entry):
            info["garrison_placements"] = [{
                "id": number(row, "idx"),
                "map_family": GARRISON_MAP_FAMILIES[number(row, "map")],
                "plot": number(row, "plotID"),
                "building": number(row, "BuildID"),
                "construction_actor": bool(number(row, "building")),
                "position": [float(value) for value in row_values(row, "position_x position_y position_z")],
            } for row in garrison]
        return info

    @cache
    def loot_routes(self, item):
        def parents(kind, row, visited, through):
            entry = number(row, "Entry")
            if kind == "reference":
                if entry not in visited:
                    for parent_kind, parent in self.references.get(entry, []):
                        yield from parents(parent_kind, parent, visited | {entry}, [entry, *through])
                return
            actors = self.go_loot.get(entry, []) if kind == "object" else self.npc_loot.get((kind, entry), [])
            yield [kind, entry, list(actors), through, row["Chance"], number(row, "QuestRequired"),
                   number(row, "LootMode"), self.conditions.get((LOOT_SOURCE.get(kind, 0), entry, item, 0), [])]
        routes = []
        for kind, row in self.loot.get(item, []):
            for route in parents(kind, row, set(), []):
                if route[3]:
                    route.append([row["Chance"], number(row, "QuestRequired"), number(row, "LootMode"),
                                  self.conditions.get((10, number(row, "Entry"), item, 0), [])])
                if route not in routes:
                    routes.append(route)
        return routes

    def item(self, entry, quest, role, amount, findings):
        data = self.items.get(entry)
        routes = self.loot_routes(entry)
        vendors = [[number(r, "entry"), number(r, "ExtendedCost"), number(r, "PlayerConditionID")]
                   for r in self.vendors.get(entry, []) if number(r, "type") == 1]
        info = {"entry": entry, "role": role, "amount": amount, "data": data,
                "class": self.item_basics.get(entry), "loot_routes": routes, "vendors": vendors,
                "reward_quests": self.rewards.get(entry, []), "create_item_effects": self.item_makers.get(entry, []),
                "smart_add_item": self.smart_items.get(entry, []), "object_markers": self.go_quest_items.get(entry, [])}
        if entry not in self.item_basics or not data:
            findings.add("item_template_missing")
        if role == "objective" and (mission := self.mission_quest_items.get((quest, entry))) and mission["item_amount"] >= amount:
            info["mission_reward"] = mission
        if role in ("objective", "starter") and not any((routes, vendors, info["reward_quests"],
                info["create_item_effects"], info["smart_add_item"], info.get("mission_reward"),
                entry == number(self.quests[quest], "StartItem"))):
            placed_offer = False
            if role == "starter" and (starter := RETIRED_ITEM_STARTERS.get((quest, entry))):
                kind, receiver = starter
                if any(row["kind"] == f"{kind}_start" and number(row, "id") == receiver for row in self.relations.get(quest, [])):
                    actor = self.actor(kind, receiver)
                    placed_offer = actor.get("spawn_count") and (kind == "go" or actor.get("npc_flags", 0) & 2)
                    if placed_offer:
                        info[f"retired_starter_with_released_{kind}"] = receiver
            if not placed_offer:
                findings.add("item_acquisition_untraced")
        if role == "objective" and routes and not any(
            (kind not in ("object", "creature", "pickpocket", "skinning") or
             any(self.spawns["go" if kind == "object" else "npc"].get(a) or
                 self.summons.get(("go" if kind == "object" else "npc", a)) for a in actors))
             and (float(chance) >= 0) for kind, _, actors, _, chance, *_ in routes):
            findings.add("loot_source_without_traced_placement")
        if role == "objective":
            loot_objects = {a for route in routes if route[0] == "object" for a in route[2]}
            for route in routes:
                if route[0] == "object" and not route[2] and route[1] in self.objects:
                    alleged_object = self.objects[route[1]]
                    if number(alleged_object, "type") in (3, 25, 50, 51):
                        findings.add("loot_entry_has_no_object_template_link")
            info["object_sources"] = [self.actor("go", a) for a in sorted(loot_objects | set(info["object_markers"]))]
            if any(self.spawns["go"].get(a) for a in loot_objects | set(info["object_markers"])):
                findings.add("static_item_source_visibility_requires_phase_or_script_check")
            if not loot_objects and entry != number(self.quests[quest], "StartItem") and any(
                    self.objects.get(a) and number(self.objects[a], "type") in (3, 50) for a in info["object_markers"]):
                findings.add("object_item_marker_without_linked_loot")
        uses, on_obtain = [], []
        for _, spell, trigger, charges in self.item_effects.get(entry, []):
            scripts = [self.record_script(r["ScriptName"]) for r in self.spell_scripts.get(spell, [])]
            checks = self.spell_checks.get(spell, [])
            conditions = self.spell_conditions.get(spell, [])
            area, focus = self.casting_requirements.get(spell, [-1, 0])
            effect = {"spell": spell, "trigger": trigger, "charges": charges, "spell_present": spell in self.spells,
                      "effects": self.effects.get(spell, []), "conditions": conditions, "checks": checks,
                      "area_rules": self.spell_area_by_spell.get(spell, []),
                      "base_db2_required_area_group": area, "base_db2_spell_focus": focus,
                      "focus_objects": [self.actor("go", a) for a in self.focus_objects.get(focus, [])] if focus else [],
                      "triggered_spells": {r[5]: self.effects.get(r[5], []) for r in self.effects.get(spell, []) if r[5]},
                      "scripts": [name for name in scripts if name]}
            # Player::CastItemUseSpell accepts trigger 0. Inventory storage
            # handles trigger 5 when the character obtains the item.
            if trigger == 5:
                on_obtain.append(effect)
                if spell not in self.spells:
                    findings.add("item_obtain_spell_missing")
                continue
            uses.append(effect)
            if (role != "objective" or self.item_basics.get(entry) == 12) and not (
                    checks or conditions or scripts or self.spell_area_by_spell.get(spell) or area > 0 or focus):
                findings.add("item_use_target_gate_requires_manual_review")
            if spell not in self.spells:
                findings.add("item_use_spell_missing")
        if uses:
            info["uses"] = uses
        if on_obtain:
            info["on_obtain"] = on_obtain
        return info

    def rotation_start(self, quest, row):
        # Match the direct rotation loader and outdoor area registration.
        kind, info, zone, area_group = integers(row, "QuestType", "QuestInfoID", "QuestSortID", "AreaGroupID")
        if (kind != QUEST_TYPE_TASK or not FIRST_WORLD_QUEST_INFO <= info < FIRST_INVASION_POINT_QUEST_INFO
                or info == EMISSARY_QUEST_INFO
                or zone <= 0 or quest in self.world_quest_alliance_analogs):
            return None
        templates = [template for template in self.world_quest_rotation_templates.get(info, [])
                     if rotation_template_in_zone(template, zone)]
        direct = any(not number(template, "PrimaryID") for template in templates)
        assault = (zone in self.legion_assault_zones and
                   any(number(template, "PrimaryID") == LEGION_ASSAULT_WRAPPER for template in templates))
        if not direct and not assault:
            return None
        rows = self.world_quest_rotations.get(quest, [])
        if not rows or not all(direct_rotation(entry) for entry in rows):
            return None
        if area_group:
            areas = self.area_groups[area_group]
        else:
            area_lists = {tuple(sorted(set((entry.get("AreaID") or "").split()))) for entry in rows}
            if len(area_lists) != 1:
                return None
            explicit = area_lists.pop()
            if len(rows) > 1 and not explicit:
                return None
            areas = {int(area) for area in explicit if area.isdecimal()}
            if not explicit:
                areas = {number(spawn, "areaId")
                         for objective in self.objectives.get(quest, [])
                         if (kind := {0: "npc", 2: "go"}.get(number(objective, "Type")))
                         for spawn in self.spawns[kind].get(number(objective, "ObjectID"), [])
                         if number(spawn, "zoneId") == zone}
        route = {"zone": zone, "areas": sorted(areas & self.areas.keys())}
        if assault and not direct:
            route["legion_assault"] = True
        return route

    def area_task_start(self, row):
        # LoadQuests registers ordinary tasks from their native AreaGroupID.
        # World tasks are registered later through the rotation loader.
        kind, info, area_group = integers(row, "QuestType", "QuestInfoID", "AreaGroupID")
        if kind != QUEST_TYPE_TASK or FIRST_WORLD_QUEST_INFO <= info <= LAST_WORLD_QUEST_INFO or not area_group:
            return []
        return sorted(self.area_groups[area_group] & self.areas.keys())

    def gathering_abandonment_rule(self, quest, item, amount, special):
        removal = self.lost_isles_gathering_rules.get(quest, {}).get(item)
        if (special & QUEST_SPECIAL_FLAGS_NOT_REMOVE_SOURCE or self.item_objective_quests.get(item) != {quest}
                or removal not in (0, amount)):
            return None
        return {"item": item, "maximum_removed": removal or "all", "linked_handler": "Player::TakeQuestSourceItem"}

    def outland_provided_item_cleanup(self, quest, item, items, objectives, flags_ex, special):
        if (quest, item) not in ((10255, 23337), (10369, 29513), (10427, 29817)) or flags_ex or special:
            return None
        data = self.items.get(item)
        if (not data or data[1] or self.item_basics.get(item) != 12 or
                sorted((role, amount) for entry, role, amount in items if entry == item) != [("objective", 1), ("provided", 1)] or
                not any(objective.get("linked_creature_credit", {}).get("item") == item for objective in objectives)):
            return None
        handlers = (("?TakeQuestSourceItem@Player@@", "Player.obj"), ("?RewardQuest@Player@@", "Player.obj"),
                    ("?HandleQuestLogRemoveQuest@WorldSession@@", ("game:QuestHandler.obj", "QuestHandler.obj")),
                    ("?HandleQuestGiverChooseReward@WorldSession@@", ("game:QuestHandler.obj", "QuestHandler.obj")))
        if not self.e.linked_object_symbols(handlers):
            return None
        return {"item": item, "abandonment_quantity": 1, "reward_quantity": 1,
                "linked_handlers": [handler for handler, _ in handlers]}

    def quest(self, quest):
        row = self.quests[quest]
        addon = self.addons.get(quest, {})
        findings = set()
        flags, flags_ex = integers(row, "Flags", "FlagsEx")
        special = number(addon, "SpecialFlags")
        result = {"id": quest, "title": row["LogTitle"], "summary": row["LogDescription"],
                  "level": number(row, "QuestLevel"), "minimum": number(row, "MinLevel"),
                  "scaling_max": number(row, "QuestMaxScalingLevel"), "expansion": number(row, "Expansion"),
                  "sort": number(row, "QuestSortID"), "quest_info": number(row, "QuestInfoID"),
                  "race_mask": row["AllowableRaces"], "flags": flags, "flags_ex": flags_ex,
                  "suggested_group": number(row, "SuggestedGroupNum"),
                  "limit_seconds": number(row, "TimeAllowed"), "addon": addon, "disabled": quest in self.disabled}
        if result["disabled"]:
            result["disable_reason"] = self.disabled[quest]
        for value in [*integers(addon, "PrevQuestID", "NextQuestID"), number(row, "RewardNextQuest")]:
            if value and abs(value) not in self.quests:
                findings.add("chain_link_template_missing")
        prerequisites, finding = audit_prerequisites(self.prerequisites.get(quest, ()), self.disabled)
        if prerequisites:
            result["prerequisites"] = prerequisites
        if finding:
            findings.add(finding)
        relations = []
        for relation in self.relations.get(quest, []):
            kind, entry = relation["kind"], number(relation, "id")
            entry_kind = kind.removeprefix("event_").split("_")[0]
            actor = self.actor(entry_kind, entry) if entry_kind in ("npc", "go") else {"entry": entry}
            relations.append([kind, actor])
            if actor.get("template_present") is False:
                findings.add("giver_or_receiver_template_missing")
            if entry_kind in ("npc", "go") and not (actor["spawn_count"] or actor["summon_references"] or
                                                   actor.get("garrison_placements")):
                findings.add("giver_or_receiver_placement_untraced")
            if kind in ("npc_start", "npc_end") and actor.get("npc_flags", 0) & 2 == 0:
                if not any(number(s, "npcflag") & 2 for s in self.spawns["npc"].get(entry, [])):
                    findings.add("npc_relation_questgiver_flag_untraced")
        result["relations"] = relations
        result["has_placed_offer_actor"] = any(
            kind.endswith("_start") and (actor.get("spawn_count") or actor.get("garrison_placements"))
            for kind, actor in relations)
        result["seasonal_relations"] = self.event_relations.get(quest, [])
        result["quest_conditions"] = [r for source in (19, 20) for r in self.conditions.get((source, 0, quest, 0), [])]
        result["phases"] = self.phase_quests.get(quest, [])
        result["spell_area"] = self.spell_area.get(quest, [])
        # The core requires both masks to include the quest's current status.
        for spell_area in result["spell_area"]:
            start, end, start_mask, end_mask = integers(
                spell_area, "quest_start", "quest_end", "quest_start_status", "quest_end_status")
            if start == end == quest and not (start_mask & end_mask):
                findings.add("spell_area_quest_status_masks_conflict")
        result["object_visuals"] = self.object_visuals.get(quest, [])
        result["poi_count"] = len(self.quest_poi.get(quest, []))
        result["quest_spells"] = self.quest_spells.get(quest, [])
        result["smart_quest"] = self.smart_quest.get(quest, [])
        result["legacy_start"] = self.start_scripts.get(number(row, "StartScript"), [])
        result["legacy_end"] = self.end_scripts.get(number(row, "CompleteScript"), [])
        result["legacy_event_credit"] = self.db_quest_credit.get(quest, [])
        result["adventure_offers"] = self.adventure_offers.get(quest, [])
        result["character_creation_receipts"] = self.creation_receipts.get(quest, [])
        result["paragon_offers"] = self.paragon_offers.get(quest, [])
        if scenario_rewards := self.scenario_rewards.get(quest):
            result["scenario_rewards"] = scenario_rewards
        if lfg_rewards := self.lfg_rewards.get(quest):
            result["lfg_rewards"] = lfg_rewards
        if pvp_rewards := self.pvp_match_rewards.get(quest):
            result["pvp_match_rewards"] = pvp_rewards
        if tracking_kills := self.tracking_kills.get(quest):
            result["vignette_tracking_kills"] = tracking_kills
        if tracking_turnins := self.tracking_turnins.get(quest):
            result["smart_tracking_turnins"] = tracking_turnins
        tracking_sets = self.tracking_sets.get(quest) if flags & QUEST_FLAGS_TRACKING and not self.objectives.get(quest) else None
        if tracking_sets:
            result["transmog_set_tracking"] = tracking_sets
        rotation = self.rotation_start(quest, row)
        if rotation is not None:
            result["world_quest_rotation"] = rotation
            if not rotation["areas"]:
                findings.add("world_quest_rotation_area_untraced")
        if task_areas := self.area_task_start(row):
            result["area_task_start"] = task_areas
        starter_items = [entry for entry, _ in self.item_starters.get(quest, [])]
        # Client conditions carry additional eligibility predicates. A level
        # match only identifies a possible offer in the audit's level range.
        adventure_level_candidate = any(offer["condition_levels"] is None or
                                        offer["condition_levels"][0] <= self.max_level
                                        for offer in result["adventure_offers"])
        result["offer_reference"] = bool(any(kind.endswith("_start") for kind, _ in relations) or starter_items or
                adventure_level_candidate or (rotation and rotation["areas"]) or task_areas or tracking_kills or tracking_turnins or tracking_sets or
                any(r[1] == 150 for r in result["quest_spells"]) or
                any(number(s, "action_type") == 7 for s in result["smart_quest"]))
        if not result["offer_reference"]:
            findings.add("quest_start_route_untraced")
        if (number(row, "QuestType") != QUEST_TYPE_TASK and not any(kind.endswith("_end") for kind, _ in relations)
                and not (flags & (QUEST_FLAGS_TRACKING | QUEST_FLAGS_AUTO_COMPLETE))):
            findings.add("quest_turn_in_route_untraced")
        items = [(item, "starter", 1) for item in starter_items]
        if start := number(row, "StartItem"):
            items.append((start, "provided", number(addon, "ProvidedItemCount") or 1))
        for slot in range(1, 5):
            if drop := number(row, f"ItemDrop{slot}"):
                items.append((drop, "extra_drop", number(row, f"ItemDropQuantity{slot}")))
        objectives = []
        slots = Counter()
        scripted_credit = self.cooking_the_books_credit(quest) or self.mo_better_shredder_credit(quest)
        for objective in self.objectives.get(quest, []):
            oid, kind, entry, amount, storage, opt_flags = integers(
                objective, "ID", "Type", "ObjectID", "Amount", "StorageIndex", "Flags")
            detail = {"id": oid, "type": OBJECTIVES[kind] if 0 <= kind < len(OBJECTIVES) else kind,
                      "entry": entry, "amount": amount, "slot": storage, "flags": opt_flags,
                      "description": objective["Description"], "optional": bool(opt_flags & 4)}
            if source_quest := LEGACY_ZERO_OBJECTIVES.get((quest, oid, kind, entry, amount)):
                detail["legacy_objective_from_quest"] = source_quest
                objectives.append(detail)
                continue
            if amount == 0 and kind in (0, 1, 2, 3) and not detail["optional"]:
                findings.add("required_objective_zero_amount")
            if storage >= 0 and kind not in (10, 14):
                slots[storage] += 1
            if kind == 1 and entry:
                items.append((entry, "objective", amount))
            elif kind in (0, 2, 3, 11):
                actor_kind = "go" if kind == 2 else "npc"
                detail["actor"] = actor = self.actor(actor_kind, entry)
                if actor.get("template_present") is False:
                    findings.add("objective_actor_template_missing")
                aliases = self.reverse_credit.get(entry, []) if kind == 0 else []
                detail["credit_aliases"] = [[a, self.spawn_info("npc", a)] for a in aliases]
                detail["credit_effects"] = self.credit.get(entry, []) if kind == 0 else []
                detail["smart_credit"] = self.smart_credit.get(entry, []) if kind in (0, 2) else []
                linked_credit = None
                linked_spell_credit = None
                if kind == 0:
                    linked_credit = scripted_credit.get((oid, entry, amount))
                    if linked_credit is None:
                        linked_credit = self.lost_isles_script_credit(quest, oid, entry, amount, number(row, "StartItem"))
                    if linked_credit is None:
                        linked_credit = self.durotar_second_sight_credit(quest, oid, entry, amount)
                    if linked_credit is None:
                        linked_credit = self.desolace_kodo_roundup_credit(quest, oid, entry, amount, number(row, "StartItem"))
                    if linked_credit is None:
                        linked_credit = self.ghostlands_aquantion_credit(quest, oid, entry, amount, number(row, "StartItem"))
                    if linked_credit is None:
                        linked_credit = self.outland_transform_credit(quest, oid, entry, amount, number(row, "StartItem"))
                    if linked_credit is None:
                        linked_credit = self.netherstorm_talbuk_credit(quest, oid, entry, amount, number(row, "StartItem"))
                    if linked_credit is None:
                        linked_credit = self.netherstorm_manaforge_credit(quest, oid, entry, amount)
                    if quest == 25184:
                        linked_credit = self.lost_isles_mine_cart_credit(quest, oid, entry, amount)
                        if linked_credit is None:
                            findings.add("lost_isles_mine_cart_ride_requires_verified_chain")
                    linked_spell_credit = self.lost_isles_soulstone_credit(quest, oid, entry, amount)
                if linked_credit:
                    detail["linked_creature_credit"] = linked_credit
                if linked_spell_credit:
                    detail["linked_spell_credit"] = linked_spell_credit
                placed_or_summoned_alias = any(source["spawn_count"] or source["summon_references"] or
                                               source.get("garrison_placements")
                                               for _, source in detail["credit_aliases"])
                if not (actor["spawn_count"] or actor["summon_references"] or detail["credit_effects"] or
                        detail["smart_credit"] or actor.get("garrison_placements") or placed_or_summoned_alias or
                        linked_credit or linked_spell_credit):
                    findings.add("objective_actor_or_credit_route_untraced")
                if kind == 2:
                    if actor["static_unphased_ungated_count"]:
                        findings.add("static_object_visible_without_template_phase_gate")
                    if actor.get("flags", 0) & 0x16:
                        findings.add("object_interaction_requires_unlock_or_flag_review")
                    if actor.get("quest_gate") in self.quests and actor["quest_gate"] != quest:
                        findings.add("object_template_points_to_different_quest")
                    if actor.get("display") and actor["display"] not in self.displays:
                        findings.add("object_display_missing_from_client_db2")
            elif kind == 5 and entry not in self.spells:
                findings.add("objective_spell_missing")
            elif kind == 10:
                detail["native_area_trigger"] = entry in self.area_triggers
                detail["area_scripts"] = self.area_scripts.get(entry, [])
            elif kind == 14 and entry not in self.criteria:
                findings.add("objective_criteria_tree_missing")
            objectives.append(detail)
        if any(count > 1 for count in slots.values()):
            findings.add("objective_storage_slot_shared")
        result["objectives"] = objectives
        result["native_objectives"] = self.native_objectives.get(quest, [])
        if result["native_objectives"]:
            actual = {(o["id"], o["entry"], o["amount"]) for o in objectives}
            if any((r[0], r[3], r[4]) not in actual for r in result["native_objectives"]):
                findings.add("native_objective_differs_from_world_sql")
        if start and any(role == "objective" and item == start for item, role, _ in items):
            if cleanup := self.outland_provided_item_cleanup(quest, start, items, objectives, flags_ex, special):
                result["linked_provided_item_cleanup"] = cleanup
            else:
                findings.add("same_item_provided_and_required_review_cleanup")
        abandon_items = {entry for entry, role, _ in items if role in ("provided", "extra_drop")}
        result["items"] = []
        for item, role, amount in items:
            item_info = self.item(item, quest, role, amount, findings)
            cleanup = {
                "objective": "retained_by_flags_ex" if flags_ex & 1 else "consume_objective_amount",
                "provided": "retained_by_special_flags" if special & 16 else "remove_provided_quantity",
                "extra_drop": ("retained_by_flags_ex_and_special_flags" if flags_ex & 1 and special & 16 else
                               "remove_configured_quantity_or_9999"),
                "starter": "separate_item_starter_and_objective_rules",
            }[role]
            item_info["turn_in_policy"] = cleanup
            if role == "objective":
                item_info["abandonment_has_provided_or_drop_entry"] = item in abandon_items
                if (item not in abandon_items and item_info["class"] == 12
                        and any(route[5] for route in item_info["loot_routes"])):
                    if rule := self.gathering_abandonment_rule(quest, item, amount, special):
                        item_info["linked_objective_abandonment_rule"] = rule
                    else:
                        findings.add("quest_only_loot_abandonment_cleanup_requires_review")
            result["items"].append(item_info)
        result["findings"] = sorted(findings)
        return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exports", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--release", type=Path, default=ROOT / "build-extractors/bin/Release")
    parser.add_argument("--min-level", type=int, default=1)
    parser.add_argument("--max-level", type=int, default=20)
    parser.add_argument("--include-zero-minimum-offers", action=argparse.BooleanOptionalAction,
                        help="Include unlevelled offer candidates. Enabled by default for audits starting at level 1.")
    args = parser.parse_args()
    if not 1 <= args.min_level <= args.max_level:
        parser.error("expected 1 <= min-level <= max-level")
    include_zero_minimum_offers = args.include_zero_minimum_offers
    if include_zero_minimum_offers is None:
        include_zero_minimum_offers = args.min_level == 1
    args.output.mkdir(parents=True, exist_ok=True)
    evidence = Evidence(args.exports, args.release / "dbc/enUS", args.release / "worldserver.exe")
    audit = Audit(evidence, args.min_level, args.max_level, include_zero_minimum_offers)
    all_records = [audit.quest(q) for q in sorted(audit.scope)]
    trace_self_turnin_offers(all_records, audit.quests)
    for record in all_records:
        classify_instance_rewards(record)
        classify_retired_route(record)
    records = []
    without_offer = []
    excluded_scope = Counter()
    for record in all_records:
        quest = record["id"]
        if quest in audit.primary_scope:
            record["scope"] = "level_or_minimum"
            records.append(record)
        elif record["offer_reference"]:
            record["scope"] = "zero_minimum_with_offer_reference"
            records.append(record)
        else:
            if record["disabled"]:
                category = "disabled"
            elif record["flags"] & 0x400:
                category = "hidden_tracking_flag"
            elif record["title"] in ("", "NULL"):
                category = "untitled"
            elif re.search(r"\b(test|debug|dnd|tracking|obsolete|unused|nyi|placeholder|deprecated)\b",
                           record["title"], re.IGNORECASE):
                category = "internal_title_candidate"
            else:
                category = "named_candidate"
            excluded_scope[category] += 1
            without_offer.append({
                **{key: record[key] for key in ("id", "title", "level", "disabled", "flags",
                                               "adventure_offers", "character_creation_receipts", "paragon_offers")},
                "category": category,
            })
    cpp, names = cpp_evidence(audit.scope, audit.cpp_names, evidence.binary)
    missing_offer_ids = {record["id"] for record in without_offer}
    dependencies = defaultdict(list)
    for record in records:
        if record["disabled"]:
            continue
        for field in ("PrevQuestID", "NextQuestID"):
            linked = number(record["addon"], field)
            if abs(linked) in missing_offer_ids:
                dependencies[abs(linked)].append([record["id"], field, linked])
        for condition in record["quest_conditions"]:
            kind, linked = integers(condition, "ConditionTypeOrReference", "ConditionValue1")
            if kind in (8, 9, 14, 28, 41) and linked in missing_offer_ids:
                dependencies[linked].append([record["id"], "condition", kind])
    results = Counter()
    findings_with_placed_offer = Counter()
    types = Counter()
    evidence_sets = Counter()
    level_range = f"{args.min_level}_{args.max_level}"
    with (args.output / "quests.jsonl").open("w", encoding="utf-8") as stream:
        for record in records:
            record["cpp_quest_id_candidates"] = cpp.get(record["id"], [])
            if record["disabled"]:
                evidence_sets["disabled"] += 1
            else:
                results.update(record["findings"])
                if record["has_placed_offer_actor"]:
                    findings_with_placed_offer.update(record["findings"])
                types.update(o["type"] for o in record["objectives"])
            evidence_sets[f"authored_level_{level_range}"] += args.min_level <= record["level"] <= args.max_level
            evidence_sets[f"minimum_level_{level_range}"] += args.min_level <= record["minimum"] <= args.max_level
            evidence_sets["scaling_level_minus_one"] += record["level"] == -1
            evidence_sets["zero_minimum_with_offer_reference"] += record["scope"] == "zero_minimum_with_offer_reference"
            evidence_sets["enabled_with_item"] += bool(record["items"]) and not record["disabled"]
            evidence_sets["enabled_with_on_use_item"] += any(i.get("uses") for i in record["items"]) and not record["disabled"]
            evidence_sets["enabled_cpp_quest_id_candidate"] += bool(record["cpp_quest_id_candidates"]) and not record["disabled"]
            stream.write(json.dumps(record, ensure_ascii=False, separators=(",", ":")) + "\n")
    with (args.output / "candidates.tsv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.writer(stream, delimiter="\t")
        writer.writerow(("quest", "title", "quest_level", "min_level", "disabled", "sort", "findings"))
        for r in records:
            writer.writerow((r["id"], r["title"], r["level"], r["minimum"], r["disabled"],
                             r["sort"], ", ".join(r["findings"])))
    for path in sorted(args.exports.glob("*.tsv")):
        evidence.hashes.setdefault(f"sql/{path.name}", file_hash(path))
    scope = f"{args.min_level} <= QuestLevel <= {args.max_level} OR {args.min_level} <= MinLevel <= {args.max_level}"
    if include_zero_minimum_offers:
        scope += "; MinLevel=0 with a traced offer reference"
    summary = {"scope": scope,
               "database_quests": len(audit.quests), "scoped": len(records),
               "enabled": len(records) - evidence_sets["disabled"], "coverage": evidence_sets,
               "zero_minimum_without_offer_reference": len(without_offer),
               "zero_minimum_without_offer_categories": excluded_scope,
               "zero_minimum_without_offer_with_scoped_dependency": len(dependencies),
               "zero_minimum_without_offer_with_cpp_quest_id_candidate": sum(bool(cpp.get(r["id"])) for r in without_offer),
               "enabled_objective_types": types, "enabled_quest_candidate_counts": results,
               "enabled_candidate_counts_with_placed_offer": findings_with_placed_offer,
               "script_names": len(names),
               "script_names_with_release_string": sum(r["name_string_in_release"] for r in names.values()),
               "script_names_without_release_string": [k for k, r in names.items() if not r["name_string_in_release"]],
               "worldserver_sha256": file_hash(evidence.binary), "input_sha256": evidence.hashes,
               "limits": "Static evidence. A name, source reference, placement, phase or DB2 effect is not a gameplay pass."}
    for record in without_offer:
        record["cpp_quest_id_candidates"] = cpp.get(record["id"], [])
        record["scoped_dependencies"] = dependencies.get(record["id"], [])
    for name, data in (("summary", summary), ("cpp-bindings", names), ("zero-minimum-without-offer", without_offer)):
        (args.output / (name + ".json")).write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(json.dumps({k: v for k, v in summary.items() if k != "input_sha256"}, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()

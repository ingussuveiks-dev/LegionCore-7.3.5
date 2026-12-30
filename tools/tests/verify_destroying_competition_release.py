"""Verify the linked destroyer tutorial and native multi-currency charge paths."""
from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)
release = native["args"].release
binary = native["binary"]
mapping = (release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == struct.unpack_from("<I", binary, native["pe"] + 8)[0]

calls = native["calls"]
symbol = native["symbol"]
currency = "?GetCurrencyReagents@SpellMgr@@"
shipment = "?CreateShipment@Garrison@@"
recovery = "?RestoreDestroyerTutorialMission@Garrison@@"
build = "?RefreshFirstDestroyer@Garrison@@"
save = "?SaveDestroyerTutorialProgress@Garrison@@"
mission_start = "?Start@Mission@@"
mission_complete = "?Complete@Mission@@"

for caller, callee in (
    ("?CheckItems@Spell@@", currency),
    ("?TakeReagents@Spell@@", currency),
    ("?HandleCreateShipment@WorldSession@@", shipment),
    (shipment, build),
    (shipment, save),
    (save, "?SaveInventoryAndGoldToDB@Player@@"),
    (save, "?SaveTutorialShipyardProgress@Garrison@@"),
    ("?HandleGarrisonOpenMissionNpc@WorldSession@@", recovery),
    (mission_complete, "?LoseFirstDestroyer@Garrison@@"),
    (mission_start, save),
    (mission_complete, save),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (currency, "SpellMgr.obj"),
    ("?CheckItems@Spell@@", "Spell.obj"),
    ("?TakeReagents@Spell@@", "Spell.obj"),
    (shipment, "Garrison.obj"),
    (recovery, "Garrison.obj"),
    (mission_start, "GarrisonMission.obj"),
    (mission_complete, "GarrisonMission.obj"),
    ("?AddSC_wod_shadowmoon_valley@@", "zone_shadowmoon_valley.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

assert b"spell_draenor_first_destroyer_blueprint\x00" in binary
print("PASS linked blueprint registration, workshop/order recovery, mission loss and multi-currency validation and debit")

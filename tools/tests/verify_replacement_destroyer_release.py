"""Verify linked replacement shipment, recruitment, and combat mission paths."""
from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)
binary = native["binary"]
mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == struct.unpack_from("<I", binary, native["pe"] + 8)[0]

calls = native["calls"]
symbol = native["symbol"]
replacement = "?ReplacementDestroyerForPlayer@DraenorShipwright@@"
collect = "?CollectTutorialDestroyer@Garrison@@"
receipt = "?HasCollectedDestroyer@Garrison@@"
recruit = "?EffectAddGarrisonFollower@Spell@@"
restore = "?RestoreDestroyerTutorialMission@Garrison@@"
start = "?Start@Mission@@"
complete = "?Complete@Mission@@"
bonus = "?BonusRoll@Mission@@"
save = "?SaveDestroyerTutorialProgress@Garrison@@"
for caller, callee in (
    ("?CompleteShipments@Garrison@@", collect),
    (recruit, "?CanRecruitTutorialDestroyer@Garrison@@"),
    (recruit, "?AddFollower@Garrison@@"),
    ("?HandleGarrisonOpenMissionNpc@WorldSession@@", restore),
    (restore, replacement),
    (start, receipt),
    (complete, receipt),
    (complete, save),
    (bonus, replacement),
    (bonus, save),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (replacement, "Player.obj"),
    (collect, "Garrison.obj"),
    (recruit, "SpellEffects.obj"),
    (restore, "Garrison.obj"),
    (complete, "GarrisonMission.obj"),
    ("?AddSC_wod_shadowmoon_valley@@", "zone_shadowmoon_valley.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

assert b"spell_draenor_collect_replacement_destroyer\x00" in binary
print("PASS linked replacement shipment, scoped recruitment and pickup, and persistent combat mission receipts")

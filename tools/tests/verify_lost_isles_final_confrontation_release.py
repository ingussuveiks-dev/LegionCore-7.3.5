"""Verify the linked Final Confrontation vehicle and surrender callbacks."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = (
    ("?AddSC_lost_isle@@", "lost_isles.obj", ("?AddSC_lost_isles_final_confrontation@@",)),
    ("?Summon@spell_lost_isles_summon_final_uniform@", "lost_isles_final_confrontation.obj",
     ("?BindQuestObject@Player@@", "??$AddToMap@VCreature@@@Map@@", "?CastSpell@Unit@@")),
    ("?UpdateLifecycle@FinalUniformAI@", "lost_isles_final_confrontation.obj",
     ("?GetPassenger@Vehicle@@", "?KilledMonsterCredit@Player@@")),
    ("?DamageTakenAfterScaling@FinalPrinceAI@", "lost_isles_final_confrontation.obj",
     ("?GetCharmerOrOwnerPlayerOrPlayerItself@Unit@@", "?SummonCreature@WorldObject@@",
      "?KilledMonsterCredit@Player@@", "?CanReceiveVictory@")),
    ("?CanReceiveVictory@", "lost_isles_final_confrontation.obj", ("?IsAtGroupRewardDistance@Player@@",)),
)

for prefix, obj, callees in checks:
    name, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?{re.escape(obj)}$",
        mapping, re.M,
    ), name
    calls = native["calls"](name)
    for callee in callees:
        assert any(native["symbol"](symbol) in calls for symbol in native["symbols"] if symbol.startswith(callee)), callee

print("PASS linked Final Confrontation registration, scoped vehicle, driver credit and surrender")

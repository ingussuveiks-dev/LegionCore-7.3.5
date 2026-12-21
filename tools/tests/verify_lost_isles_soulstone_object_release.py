"""Verify that the linked corpse summon binds loot and collision before map publication."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

encounter = "npc_lost_isles_blastshadow_encounter@@"
publish = f"?SummonStoneFor@{encounter}"
checks = {
    f"?JustDied@{encounter}": (publish,),
    publish: ("?CanReceiveSoulstoneChest@", "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N"),
    "?SummonChest@spell_lost_isles_summon_soulstone@@": (
        "?GetOriginalCaster@SpellScript@@",
        "?CanReceiveSoulstoneChest@",
        "?SetSpellId@GameObject@@",
        "?BindQuestObject@Player@@",
        "?EnableQuestScopedCollision@GameObject@@",
        "??$AddToMap@VGameObject@@@Map@@",
        "?ExecuteLogEffectSummonObject@Spell@@",
    ),
}
for prefix, callees in checks.items():
    symbol, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(
        rf"^\s+\w+:\w+\s+{re.escape(symbol)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?lost_isles\.obj$",
        mapping, re.M,
    ), symbol
    calls = native["calls"](symbol, ordered=True)
    addresses = [native["symbol"](callee) for callee in callees]
    missing = [callee for callee, address in zip(callees, addresses) if address not in calls]
    assert not missing, (prefix, missing)
    if prefix.startswith("?SummonChest@"):
        order = [calls.index(address) for address in addresses[-5:]]
        assert order == sorted(order), "The quest object must be scoped before publication"

print("PASS linked Lost Isles corpse summon, quest loot binding and actor-aware collision")

"""Check the Wild Mine Cart Ride bindings in the final worldserver link."""

from pathlib import Path
import re

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

checks = (
    ("?AddSC_lost_isle@@", "lost_isles.obj", ("?AddSC_lost_isles_mine_cart@@",)),
    ("?AddSC_lost_isles_mine_cart@@", "lost_isles_mine_cart.obj", ()),
    ("?OnQuestAccept@npc_lost_isles_mine_cart_offer@", "lost_isles_mine_cart.obj", ("?Start@MineCartOfferAI@",)),
    ("?Summon@spell_lost_isles_summon_mine_cart@", "lost_isles_mine_cart.obj", (
        "?BindQuestObject@Player@@", "??$AddToMap@VCreature@", "?CastCustomSpell@Unit@@",
    )),
    ("?UpdateLifecycle@npc_lost_isles_mine_cart@", "lost_isles_mine_cart.obj", (
        "?GetPassenger@Vehicle@@", "?Launch@MoveSplineInit@Movement@@", "?CastSpell@Unit@@Q",
    )),
    ("?GuardCredit@spell_lost_isles_mine_cart_exit@", "lost_isles_mine_cart.obj", (
        "?CanCredit@npc_lost_isles_mine_cart@", "?PreventHitDefaultEffect@SpellScript@@",
    )),
    ("?Dismount@spell_lost_isles_mine_cart_exit@", "lost_isles_mine_cart.obj", (
        "?GetQuestObjectiveData@Player@@", "?Finish@npc_lost_isles_mine_cart@",
    )),
)
for prefix, obj, targets in checks:
    name, = (name for name in native["symbols"] if name.startswith(prefix))
    assert re.search(rf"^\s+\w+:\w+\s+{re.escape(name)}\s+[0-9a-fA-F]{{16}}\s+f\s+(?:i\s+)?{re.escape(obj)}$", mapping, re.M), name
    if targets:
        calls = native["calls"](name)
        for target in targets:
            assert any(native["symbol"](n) in calls for n in native["symbols"] if n.startswith(target)), (prefix, target)

print("PASS linked Wild Mine Cart Ride registration, scoped native boarding, spline, personal credit guard and dismount")

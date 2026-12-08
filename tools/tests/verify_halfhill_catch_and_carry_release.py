"""Verify the linked granary quest aura, owner-scoped visuals and native credit."""

from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
symbol, calls = native["symbol"], native["calls"]
script = "?AddSC_valley_of_the_four_winds@@"
update = "?Update@spell_halfhill_catch_grain@"
bind = "?BindBag@spell_halfhill_catch_grain@"
assert symbol(script) in calls("?AddPandariaScripts@@")
assert b"spell_halfhill_catch_grain\0" in native["binary"]
assert symbol("?GetQuestCancellationReceipt@Player@@") in calls(bind)
assert symbol("?GetSpellVisual@SpellInfo@@") in calls("?Validate@spell_halfhill_catch_grain@")

dispatch = calls(update)
assert symbol("?Write@PlaySpellVisual@Spells@WorldPackets@@") in dispatch
assert symbol("?SendDirectMessage@Player@@") in dispatch
assert symbol("?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@@Z") in dispatch
assert symbol("?GetCreature@Map@@") in dispatch or any(
    symbol("?GetCreature@Map@@") in calls(name)
    for name in native["symbols"]
    if name.startswith("?FindActor@CatchAndCarry@")
)

print("PASS linked Halfhill original actors, quest-attempt binding, private visual packet and native delivery credit.")

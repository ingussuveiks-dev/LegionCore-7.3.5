"""Verify the linked Marley flight, private actor guard and landing credit."""

import bisect
from pathlib import Path
import runpy
import struct

native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))


def verify(caller, target, identifier):
    address = native["symbol"](caller)
    base = native["base"]
    index = bisect.bisect_right(native["starts"], address - base) - 1
    begin, end, unwind = native["functions"][index]
    assert begin <= address - base < end, caller
    root = native["root"](begin, unwind)
    for next_begin, next_end, next_unwind in native["functions"][index + 1:]:
        if next_begin != end or native["root"](next_begin, next_unwind) != root:
            break
        end = next_end
    start = native["offset"](address)
    code = native["binary"][start:start + base + end - address]
    assert struct.pack("<I", identifier) in code, (caller, identifier)
    assert native["symbol"](target) in native["calls"](caller), (caller, target)


verify("?EffectForceCast@Spell@@", "?CastCustomSpell@Unit@@QEAAXIW4SpellValueMod@@", 73575)
verify("?EffectKillCredit@Spell@@", "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@I@Z", 73591)
verify("?GetNPCIfCanInteractWith@Player@@", "?IsWithinLOSInMap@WorldObject@@", 39188)
verify("?OnGossipSelect@npc_marley_flight_giver@", "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N", 73578)
verify("?UpdateAI@npc_marley_flying_machine@", "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N", 73591)
verify("?OnUpdate@player_marley_crash_recovery@", "?SummonCreature@Map@@", 73592)
print("PASS: linked PE contains Marley's launch, private passenger seat, landing credit and wounded interaction guard")

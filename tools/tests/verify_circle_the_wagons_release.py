"""Verify the Fire Cannon and quest handoff in the linked x64 PE."""

import bisect
from pathlib import Path
import runpy
import struct

native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))


def verify(caller, target, spell):
    base = native["base"]
    address = native["symbol"](caller)
    index = bisect.bisect_right(native["starts"], address - base) - 1
    begin, end, _ = native["functions"][index]
    assert begin <= address - base < end, caller
    start = native["offset"](address)
    code = native["binary"][start:start + base + end - address]
    assert struct.pack("<I", spell) in code, (caller, spell)
    assert native["symbol"](target) in native["calls"](caller), (caller, target)


verify("?HandleQuestGiverChooseReward@WorldSession@@", "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@UPosition@@", 75976)
verify("?EffectDummy@Spell@@", "?DealDamage@Unit@@", 66728)
verify("?_RewardKillCredit@KillRewarder@@", "?GetQuestCancellationReceipt@Player@@", 66728)
print("PASS: linked PE contains the River Boat handoff, Fire Cannon damage and delayed quest receipt")

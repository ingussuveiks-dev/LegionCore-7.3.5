"""Verify linked Command of the Seas admission, recovery and reward guards."""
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
upgrade = "?HasUpgradedLegendaryShipyard@"
recover = "?CreditUpgradedLegendaryShipyard@"
receiver = "?IsFinalAssaultReceiver@"
can_reward = "?CanRewardQuest@Player@@QEAA_NPEBVQuest@@_N"
reward = "?RewardQuest@Player@@"
reward_internal = "?RewardQuestInternal@Player@@"

for caller, callee in (
    (upgrade, "?GetShipyardLevel@Garrison@@"),
    (recover, upgrade),
    (recover, "?KilledMonsterCredit@Player@@AEAAXIVObjectGuid@@II@Z"),
    ("?AddQuestAndCheckCompletion@Player@@", recover),
    ("?OnEnterMap@Player@@", recover),
    ("?CanStartQuestAt@Player@@", receiver),
    ("?CanCompleteQuest@Player@@", upgrade),
    (can_reward, upgrade),
    (reward, reward_internal),
    (reward_internal, can_reward),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix in (upgrade, recover, "?CanStartQuestAt@Player@@", reward, reward_internal):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?: i)?\s+Player\.obj$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked Command of the Seas dock identity, upgrade receipt and quest recovery")

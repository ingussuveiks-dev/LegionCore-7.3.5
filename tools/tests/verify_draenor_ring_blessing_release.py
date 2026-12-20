"""Verify the linked Draenor ceremony selection, receipt and reward paths."""
from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)
mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == struct.unpack_from("<I", native["binary"], native["pe"] + 8)[0]

calls = native["calls"]
symbol = native["symbol"]
select = "?OnGossipSelect@BlessingSpeaker@"
terminal = "?OnTrigger@BlessingTerminal@"
clear = "?ClearRitual@"
receiver = "?IsRingBlessingReceiver@"
reward = "?CanRewardQuest@Player@@QEAA_NPEBVQuest@@_N"
cast = "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N"

for caller, callee in (
    (select, cast),
    (select, clear),
    (terminal, cast),
    (terminal, clear),
    (clear, "?SendSpellScene@Player@@"),
    ("?OnUpdate@BlessingPlayer@", "?IncompleteQuest@Player@@"),
    ("?SceneCompleted@Player@@", "?TrigerScene@Player@@"),
    ("?TrigerScene@Player@@", "?OnSceneTrigger@ScriptMgr@@"),
    ("?RewardQuest@Player@@", receiver),
    ("?RewardQuest@Player@@", reward),
    ("?RewardQuest@Player@@", "?RewardQuestPackage@Player@@"),
):
    assert symbol(callee) in calls(caller), (caller, callee)

for prefix, obj in (
    (select, "zone_talador.obj"),
    (terminal, "zone_talador.obj"),
    (clear, "zone_talador.obj"),
    (receiver, "Player.obj"),
    (reward, "Player.obj"),
    ("?SceneCanceled@Player@@", "Player.obj"),
):
    line = rf"^\s+\w+:\w+\s+{re.escape(prefix)}\S+\s+[0-9a-fA-F]{{16}}\s+f(?: i)?\s+{re.escape(obj)}$"
    assert re.search(line, mapping, re.M | re.I), prefix

print("PASS linked original ceremony selection, scene acknowledgement and native ring package reward")

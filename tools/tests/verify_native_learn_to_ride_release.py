"""Verify the linked level-up path references the original racial riding spells."""

import bisect
from pathlib import Path
import re
import struct

parser = Path(__file__).with_name("verify_scenario_lfg_release.py")
native = {}
exec(compile(parser.read_text().split("\ncleanup = ", 1)[0], str(parser), "exec"), native)

mapping = (native["args"].release / "worldserver.map").read_text(errors="replace")
timestamp = re.search(r"Timestamp is ([0-9A-Fa-f]+)", mapping)
assert timestamp and int(timestamp[1], 16) == native["u32"](native["pe"] + 8)

level_symbol = "?GiveLevel@Player@@"
level_name, = (name for name in native["symbols"] if name.startswith(level_symbol))
assert re.search(rf"^\s+\w+:\w+\s+{re.escape(level_name)}\s+[0-9A-Fa-f]{{16}}\s+f\s+Player\.obj$", mapping, re.M)
level_calls = native["calls"](level_symbol)
for callee in (
    "?GetSkillValue@Player@@", "?GetQuestStatus@Player@@", "?CanTakeQuest@Player@@",
    "?CastSpell@Unit@@QEAA?AW4SpellCastResult@@PEAV1@I_N",
    "?GetMailLevelReward@ObjectMgr@@", "?SendMailTo@MailDraft@@",
):
    assert native["symbol"](callee) in level_calls, callee

table = re.search(r"^\s+\w+:\w+\s+\S*routes\S*GetRidingIntroduction\S*\s+([0-9A-Fa-f]{16})\s+Player\.obj$", mapping, re.M)
assert table, "Missing linked riding route table"
table_address = int(table[1], 16)
routes = (
    (1, 32618, 139479, 14079, 46875, 224),
    (2, 32669, 139481, 14086, 46880, 231),
    (3, 32662, 139474, 14083, 46877, 226),
    (4, 32664, 139480, 14085, 46876, 225),
    (5, 32672, 139484, 14089, 46881, 233),
    (6, 32670, 139482, 14087, 46884, 229),
    (7, 32663, 139475, 14084, 46878, 228),
    (8, 32671, 139483, 14088, 46883, 230),
    (9, 32673, 139476, 0, 0, 0),
    (10, 32668, 139472, 14081, 46882, 232),
    (11, 32661, 139473, 14082, 46879, 227),
    (25, 32665, 139471, 0, 0, 0),
    (26, 32667, 139478, 0, 0, 0),
)
table_offset = native["offset"](table_address)
assert tuple(struct.unpack_from("<6I", native["binary"], table_offset + 24 * i) for i in range(len(routes))) == routes

address = native["symbol"](level_symbol)
rva = address - native["base"]
index = bisect.bisect_right(native["starts"], rva) - 1
begin, end, unwind = native["functions"][index]
assert begin <= rva < end
root = native["root"](begin, unwind)
for next_begin, next_end, next_unwind in native["functions"][index + 1:]:
    if next_begin != end or native["root"](next_begin, next_unwind) != root:
        break
    end = next_end
start = native["offset"](address)
body = native["binary"][start:start + end - rva]
references = {
    address + i + 7 + struct.unpack_from("<i", body, i + 3)[0]
    for i in range(len(body) - 6)
    if body[i] & 0xF8 == 0x48 and body[i + 1] == 0x8D and body[i + 2] & 0xC7 == 0x05
}
assert table_address in references, "Player::GiveLevel does not use the linked riding routes"
print("PASS linked level-up routing, all 13 riding quest spells and retained native mail handling")

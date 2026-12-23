"""Verify the Sharas'dal pickup changes in a matching Release executable and map."""

import bisect
import hashlib
import re
import struct
import sys
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM


release = Path(sys.argv[1])
binary = (release / "worldserver.exe").read_bytes()


def u32(at):
    return struct.unpack_from("<I", binary, at)[0]


pe = u32(0x3C)
section_count = struct.unpack_from("<H", binary, pe + 6)[0]
optional_size = struct.unpack_from("<H", binary, pe + 20)[0]
optional = pe + 24
base = struct.unpack_from("<Q", binary, optional + 24)[0]
sections = []
for index in range(section_count):
    at = optional + optional_size + index * 40
    sections.append((u32(at + 12), u32(at + 16), u32(at + 20)))


def file_offset(address):
    for rva, size, offset in sections:
        if rva <= address - base < rva + size:
            return offset + address - base - rva
    raise ValueError(f"Address outside executable sections: {address:x}")


unwind_rva = u32(optional + 112 + 3 * 8)
unwind_size = u32(optional + 112 + 3 * 8 + 4)
unwind_at = file_offset(base + unwind_rva)
functions = list(struct.iter_unpack("<III", binary[unwind_at:unwind_at + unwind_size]))
starts = [start for start, _, _ in functions]
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True


def resolve(address):
    for _ in range(16):
        at = file_offset(address)
        if binary[at] != 0xE9:
            return address
        address += 5 + struct.unpack_from("<i", binary, at + 1)[0]
    raise ValueError("Unexpected incremental-link thunk cycle")


symbols = {}
map_line = re.compile(r"\s+[\da-fA-F]+:[\da-fA-F]+\s+(\?\S+)\s+([\da-fA-F]{16})\s+f\s+(?:i\s+)?(\S+)")
with (release / "worldserver.map").open() as stream:
    for line in stream:
        match = map_line.match(line)
        if match:
            name, address, obj = match.groups()
            symbols[name] = (int(address, 16), obj)


def symbol(prefix, obj):
    matches = [address for name, (address, owner) in symbols.items()
               if name.startswith(prefix) and owner == obj]
    assert len(matches) == 1, (prefix, obj, matches)
    return resolve(matches[0])


def unwind_root(begin, unwind):
    for _ in range(16):
        at = file_offset(base + unwind)
        if not binary[at] & 0x20:
            return begin
        chained = at + 4 + 4 * ((binary[at + 2] + 1) // 2)
        begin, _, unwind = struct.unpack_from("<III", binary, chained)
    raise ValueError("Unexpected unwind chain cycle")


def instructions(address):
    rva = address - base
    index = bisect.bisect_right(starts, rva) - 1
    begin, end, unwind = functions[index]
    assert begin <= rva < end, f"No unwind bounds for {address:x}"
    root = unwind_root(begin, unwind)
    for tail_begin, tail_end, tail_unwind in functions[index + 1:]:
        if tail_begin != end or unwind_root(tail_begin, tail_unwind) != root:
            break
        end = tail_end
    at = file_offset(address)
    return list(decoder.disasm(binary[at:at + end - rva], address))


def immediates(rows):
    return {operand.imm for row in rows for operand in row.operands
            if operand.type == CS_OP_IMM}


def calls(rows):
    return {resolve(row.operands[0].imm) for row in rows
            if row.mnemonic == "call" and row.operands[0].type == CS_OP_IMM}


create = instructions(symbol("?Create@GameObject@@", "GameObject.obj"))
assert {1600, 249342, 134299} <= immediates(create), "Scoped database rotation missing"
rotation_calls = calls(create)
assert symbol("?SetWorldRotation@GameObject@@", "GameObject.obj") in rotation_calls
assert (symbol("?SetWorldRotationAngles@GameObject@@", "GameObject.obj") in rotation_calls
        or symbol("?fromEulerAnglesZYX@Matrix3@G3D@@", "G3DLIB:Matrix3.obj") in rotation_calls)

highlight_address = symbol("?ActivateToQuest@GameObject@@", "GameObject.obj")
highlight = instructions(highlight_address)
assert {1600, 249342, 134299, 1066, 40341} <= immediates(highlight), "Scoped pickup highlight missing"
assert symbol("?GetCurrentStep@Scenario@@", "Scenario.obj") in calls(highlight)
values_update = instructions(symbol("?BuildValuesUpdate@GameObject@@", "GameObject.obj"))
assert highlight_address in calls(values_update)

begin = instructions(symbol("?Begin@AI@go_art_sharasdal@@", "Sharasdal.obj"))
assert {209683, 209684} <= immediates(begin), "Native jump/scene pair missing"
assert symbol("?GetSpellTargetPosition@SpellMgr@@", "SpellMgr.obj") in calls(begin)
assert symbol("?ForceValuesUpdateAtIndex@Object@@", "Object.obj") in calls(begin)
symbol("?GetData@AI@go_art_sharasdal@@", "Sharasdal.obj")
print("PASS linked Sharas'dal rotation, pickup hint and real landing lookup")
print("worldserver SHA-256", hashlib.sha256(binary).hexdigest())

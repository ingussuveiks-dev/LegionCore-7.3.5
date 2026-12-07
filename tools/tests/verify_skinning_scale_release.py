"""Verify the linked Storm Drake Scale carry limit and client hotfix notification."""

import bisect
from pathlib import Path
import runpy

from capstone import Cs, CS_ARCH_X86, CS_MODE_64, CS_OP_IMM, CS_OP_MEM, CS_OP_REG
from capstone.x86_const import X86_REG_RIP


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
decoder = Cs(CS_ARCH_X86, CS_MODE_64)
decoder.detail = True


def disassemble(start, end):
    position = native["offset"](start)
    return list(decoder.disasm(native["binary"][position:position + end - start], start))


hotfix_loader = "?LoadingExtraHotfixData@DB2Manager@@"
address = native["symbol"](hotfix_loader)
index = bisect.bisect_right(native["starts"], address - native["base"]) - 1
begin, end, _ = native["functions"][index]
assert begin <= address - native["base"] < end
instructions = disassemble(address, native["base"] + end)
apply_item_hotfix = "?ApplyHotfix@?$DB2HotfixGenerator@UItemSparseEntry@@@@QEAAXIP6AXPEAUItemSparseEntry@@@Z_N@Z"


def check_item(item_id, limit):
    sites = [index for index, instruction in enumerate(instructions)
             if instruction.mnemonic == "mov" and instruction.operands[0].type == CS_OP_REG
             and instruction.reg_name(instruction.operands[0].reg) == "edx"
             and instruction.operands[1].type == CS_OP_IMM and instruction.operands[1].imm == item_id]
    assert len(sites) == 1, f"Missing or ambiguous ItemSparse hotfix for {item_id}"
    start = sites[0]
    notify, callback = instructions[start - 2:start]
    assert notify.mnemonic == "mov" and notify.op_str == "r9b, 1", f"No client notice for {item_id}"
    assert callback.mnemonic == "lea" and callback.reg_name(callback.operands[0].reg) == "r8"
    target = callback.operands[1]
    assert target.type == CS_OP_MEM and target.mem.base == X86_REG_RIP
    target_address = callback.address + callback.size + target.mem.disp
    body = disassemble(target_address, target_address + 8)
    assert [instruction.mnemonic for instruction in body] == ["mov", "ret"]
    write = body[0]
    assert write.operands[0].type == CS_OP_MEM and write.operands[0].size == 4
    assert write.reg_name(write.operands[0].mem.base) == "rcx" and write.operands[0].mem.disp == 0x5C
    assert write.operands[1].type == CS_OP_IMM and write.operands[1].imm == limit
    call = next(instruction for instruction in instructions[start + 1:start + 4] if instruction.mnemonic == "call")
    assert native["resolve"](call.operands[0].imm) == native["symbol"](apply_item_hotfix)


check_item(134814, 12)
check_item(128380, 50)

for caller, callee in (
    ("?SetInitialWorldSettings@World@@", "?LoadHotfixData@DB2Manager@@"),
    ("?LoadHotfixData@DB2Manager@@", hotfix_loader),
    (apply_item_hotfix, "?AddClientHotfix@DB2HotfixGeneratorBase@@"),
    ("?AddClientHotfix@DB2HotfixGeneratorBase@@", "?InsertNewHotfix@DB2Manager@@"),
    ("?SendHotfixList@WorldSession@@", "?GetHotfixData@DB2Manager@@"),
    ("?HandleHotfixRequest@WorldSession@@", "?WriteRecord@DB2StorageBase@@"),
):
    assert native["symbol"](callee) in native["calls"](caller), (caller, callee)

print("PASS Release loads and publishes the 134814 carry limit of twelve and retains the 128380 limit of fifty")

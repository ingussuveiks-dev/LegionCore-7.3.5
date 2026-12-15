"""Verify that the deployed login handler calls the earned Shattrath return."""

from pathlib import Path
import runpy


helpers = runpy.run_path(
    str(Path(__file__).with_name("verify_smart_linked_cast_retry_release.py")),
    init_globals={"PE_HELPERS_ONLY": True},
)
calls = helpers["calls"]
symbol = helpers["symbol"]
shattrath = symbol("?ExitCompletedShattrathLogin@Player@@")
admission = symbol("?CheckInstanceLoginValid@Player@@")

login_branches = []
for name in helpers["symbols"]:
    if "HandlePlayerLogin@WorldSession@@" not in name:
        continue
    try:
        login = helpers["instructions"](name)
    except (ValueError, IndexError):
        continue
    sites = {}
    for index, instruction in enumerate(login):
        if instruction.mnemonic != "call" or instruction.operands[0].type != helpers["CS_OP_IMM"]:
            continue
        for target in (admission, shattrath):
            if helpers["resolves_to"](instruction.operands[0].imm, target):
                sites[target] = index
    if shattrath in sites:
        login_branches.append((login, sites))

(login, sites), = login_branches
assert sites[admission] < sites[shattrath]
for index in sites.values():
    assert login[index + 1].mnemonic == "test" and login[index + 1].op_str == "al, al"
    assert login[index + 2].mnemonic == "jne"
assert login[sites[admission] + 2].operands[0].imm == login[sites[shattrath] + 2].operands[0].imm
assert login[sites[shattrath] + 2].operands[0].imm > login[sites[shattrath] + 3].address

recovery = calls("?ExitCompletedShattrathLogin@Player@@")
for required in (
    "?HasPendingShattrathReturn@Player@@",
    "?IsValidMapCoord@MapManager@@",
    "?TeleportTo@Player@@",
):
    assert any(address in recovery for name, address in helpers["symbols"].items() if name.startswith(required)), required
for forbidden in (
    "?KilledMonsterCredit@Player@@",
    "?CompleteQuest@Player@@",
    "?RewardQuest@Player@@",
    "?SetQuestObjectiveData@Player@@",
):
    assert all(address not in recovery for name, address in helpers["symbols"].items() if name.startswith(forbidden)), forbidden

print("PASS linked Shattrath rejected-login recovery uses the earned return guard and native teleport without granting quest credit or reward")

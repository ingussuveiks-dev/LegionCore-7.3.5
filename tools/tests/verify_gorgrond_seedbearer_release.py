"""Check the Seedbearer handlers in the linked x64 release binaries."""

from pathlib import Path
import runpy

helpers = runpy.run_path(
    str(Path(__file__).with_name("verify_smart_linked_cast_retry_release.py")),
    init_globals={"PE_HELPERS_ONLY": True},
)
instructions = helpers["instructions"]
symbol = helpers["symbol"]
calls = helpers["calls"]


def uses_immediate(function, value):
    return any(
        operand.type == helpers["CS_OP_IMM"] and operand.imm == value
        for instruction in instructions(function)
        for operand in instruction.operands
    )


corpse_guard = symbol("?FindCorpse@GorgrondSeedbearerTorch@@")
burn = "?Burn@spell_gorgrond_seedbearer_torch@"
claim = "?ClaimCorpse@spell_gorgrond_seedbearer_burn@"

assert corpse_guard in calls(burn), "Torch impact must resolve the actual Seedbearer corpse"
assert corpse_guard in calls(claim), "Native credit must claim the same available corpse"
assert uses_immediate(burn, 167108), "Torch must relay to native spell 167108"
assert uses_immediate("?DoSpellHitOnUnit@Spell@@", 169216), (
    "Native hit handling must recognize the precise Torch spell 169216"
)
assert b"spell_gorgrond_seedbearer_torch\0" in helpers["binary"]
assert b"spell_gorgrond_seedbearer_burn\0" in helpers["binary"]
print("PASS linked Torch impact, native burn, and shared corpse claim")

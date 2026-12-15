"""Verify the completed scenario's flagship menu and arrival in the linked PE."""

from pathlib import Path
import runpy


helpers = runpy.run_path(
    str(Path(__file__).with_name("verify_smart_linked_cast_retry_release.py")),
    init_globals={"PE_HELPERS_ONLY": True},
)
symbol = helpers["symbol"]
calls = helpers["calls"]

completed = symbol("?IsCompleted@Scenario@@")
earned_return = symbol("?HasPendingShattrathReturn@Player@@")
admission = "?CanBeginTransfer@Finale@ShattrathFlagship@@"

assert {completed, symbol(admission)} <= calls("?MenuFor@Instance@BattleForShattrath@@")
assert {completed, earned_return} <= calls(admission)
assert {completed, symbol("?Update@Transfers@ShattrathShipFlight@@")} <= calls(
    "?Update@Instance@BattleForShattrath@@"
)

print("PASS linked Shattrath menu requires earned victory after completion and retains the native flight update")

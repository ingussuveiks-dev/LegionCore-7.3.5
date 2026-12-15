"""Verify both late Shattrath ship transfers in the linked PE."""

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

pier_admission = "?CanBeginTransfer@Encounter@ShattrathBattleship@@"
can_catch_up = "?CanCatchUp@Encounter@ShattrathBattleship@@"
assert symbol(pier_admission) in calls("?MenuFor@Instance@BattleForShattrath@@")
assert symbol(can_catch_up) in calls(pier_admission)
assert {completed, earned_return} <= calls(can_catch_up)
assert {symbol(can_catch_up), symbol("?Publish@Instance@BattleForShattrath@@")} <= calls(
    "?UpdateFlagship@Instance@BattleForShattrath@@"
)

print("PASS linked outer ship menu and pier guide use the late-rider admission check")

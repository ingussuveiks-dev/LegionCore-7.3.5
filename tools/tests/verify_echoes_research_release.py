"""Verify that the linked GameObject use path contains the Vault admission checks."""
from pathlib import Path
import runpy

native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
calls, symbol = native["calls"], native["symbol"]
use = "?Use@GameObject@@QEAAXPEAVUnit@@I@Z"

for target in (
    "?FindQuestSlot@Player@@",
    "?IsWithinDistInMap@WorldObject@@",
    "?IsWithinLOSInMap@WorldObject@@",
):
    assert symbol(target) in calls(use), f"Missing linked Vault use check {target}"

print("PASS: linked Vault use retains the active quest slot, distance and line-of-sight checks")

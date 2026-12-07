"""Verify the linked Stormheim Basilisk location gate and movement refresh."""
from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
area_check = "?IsInStormheimBasiliskQuestArea@"
admission = "?UpdateWorldQuestAreaTasks@Player@@"
edges = {
    "?Update@Player@@": (area_check, admission),
    admission: (area_check, "?AddQuest@Player@@", "?RemoveActiveQuest@Player@@"),
    area_check: ("?GetQuestPOIVector@QuestDataStoreMgr@@",),
}
for source, targets in edges.items():
    actual = native["calls"](source)
    for target in targets:
        assert native["symbol"](target) in actual, f"Missing linked call {source} -> {target}"

print("PASS Release checks the native Stormheim Basilisk polygon during admission and movement.")

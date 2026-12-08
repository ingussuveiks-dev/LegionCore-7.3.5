"""Verify Cenarius chest publication and loot lookup in the linked executable."""
from pathlib import Path
import runpy


native = runpy.run_path(str(Path(__file__).with_name("verify_scenario_lfg_release.py")))
edges = {
    "?OnGameObjectCreate@instance_the_emerald_nightmare_InstanceMapScript@": (
        "?OnGameObjectCreate@InstanceScript@@",
        "?SetRespawnTime@GameObject@@",
    ),
    "?SetBossState@instance_the_emerald_nightmare_InstanceMapScript@": (
        "?SetBossState@InstanceScript@@",
        "?SetRespawnTime@GameObject@@",
    ),
    "?GeneratePersonalLoot@Unit@@": (
        "?GetGameObjectByEntry@InstanceScript@@",
        "?GetLootId@GameObjectTemplate@@",
    ),
}
for source, targets in edges.items():
    calls = native["calls"](source, ordered=True)
    predecessors = [native["symbol"](target) for target in targets]
    index = -1
    for predecessor in predecessors:
        index = calls.index(predecessor, index + 1)

print("PASS Release registers Cenarius's chest and resolves the original encounter loot table.")

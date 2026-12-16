"""Verify that the linked player update uses the Draenor boundary on both map paths."""

from pathlib import Path
import runpy


helpers = runpy.run_path(
    str(Path(__file__).with_name("verify_smart_linked_cast_retry_release.py")),
    init_globals={"PE_HELPERS_ONLY": True},
)
symbol = helpers["symbol"]
calls = helpers["calls"]

boundary = "?UpdateDraenorGarrisonMap@Player@@"
target = symbol(boundary)
assert target in calls("?Update@Player@@")
assert target in calls("?UpdateArea@Player@@")

destinations = calls(boundary)
for prefix in (
    "?CreateBaseMap@MapManager@@",
    "?GetAreaId@Map@@",
    "?GetAreaIdForTeam@Garrison@@",
    "?CreateMap@MapManager@@",
    "?TeleportTo@Player@@",
):
    assert any(
        helpers["resolve"](address) in destinations
        for name, address in helpers["symbols"].items()
        if name.startswith(prefix)
    ), prefix

print("PASS linked player area and movement updates use the native Draenor garrison transfer")

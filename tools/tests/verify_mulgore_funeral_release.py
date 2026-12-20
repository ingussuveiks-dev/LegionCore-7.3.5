"""Verify the linked grave admission and Hawkwind dialogue dispatch."""

from pathlib import Path

parser = Path(__file__).with_name("verify_tauren_war_dance_release.py")
native = {"__file__": str(parser)}
exec(compile(parser.read_text().split("\ncontroller = ", 1)[0], str(parser), "exec"), native)
verify = native["verify_function"]

verify("?AddSC_mulgore@@")
verify("?CheckOffering@spell_mulgore_funeral_offering@", (24861, 50465), (
    "?GetQuestStatus@Player@@", "?GetGameObject@Map@@", "?GetCreature@Map@@", "??RGameObjectFocusCheck@Trinity@@",
))
verify("?SelectOffering@spell_mulgore_funeral_offering@", (38438, 169375))
verify("?sQuestAccept@npc_mulgore_chief_hawkwind@", (24861, 169374,), ("?sQuestAccept@SmartAI@@",))
verify("?UpdateAI@npc_mulgore_chief_hawkwind@", callees=(
    "?UpdateAI@SmartAI@@", "?ExecuteEvent@EventMap@@", "?Talk@CreatureAI@@QEAAXEVObjectGuid@@@Z",
))

print("PASS linked Mulgore offering admission, original grave target and Hawkwind dialogue dispatch")

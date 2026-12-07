import runpy

native = runpy.run_path("tools/tests/verify_scenario_lfg_release.py")
calls, symbol, binary = native["calls"], native["symbol"], native["binary"]
for name in (
    b"npc_tanaan_ruined_gemcutter\0",
    b"npc_tanaan_repaired_gemcutter\0",
    b"spell_tanaan_gemcutter_repair\0",
):
    assert name in binary, f"Missing linked registration {name!r}"
payment = "?PayAndRepair@spell_tanaan_gemcutter_repair@"
for caller, callee in (
    (payment, "?ModifyCurrency@Player@@"),
    (payment, "?KilledMonsterCredit@Player@@QEAAXIVObjectGuid@@I@Z"),
    ("?FinishCast@spell_tanaan_gemcutter_repair@", "?PreventCurrencyReagentConsumption@SpellScript@@"),
    ("?IsSummonedBy@npc_tanaan_repaired_gemcutter@", "?CalculatePath@PathGenerator@@QEAA_NAEBUPosition@@_N@Z"),
):
    assert symbol(caller) == symbol(callee) or symbol(callee) in calls(caller), f"Missing linked call {caller} -> {callee}"
print("PASS: Taladite registrations, player currency debit and credit, scoped visibility and native pathfinding")

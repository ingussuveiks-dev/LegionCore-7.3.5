#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "TemporarySummon.h"

namespace
{
constexpr uint32 SniperEntry = 111248;
constexpr uint32 SummonSniper = 221448;
constexpr uint32 SniperShot = 221479;
constexpr uint32 FlightRestriction = 221480;
constexpr uint32 DisableFlyingMounts = 91124;
constexpr uint32 GoldenGryphon = 32235;

Position const Start{-8841.648f, 902.295f, 97.82f};

void LoadSniperFixture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", "entry=111248");
    // TDB 735.00 base template. The anchor in this test stands in for an authored rooftop target.
    WorldDatabase.DirectExecute("DELETE FROM creature_template WHERE entry=111248");
    WorldDatabase.DirectExecute("INSERT INTO creature_template (entry,minlevel,maxlevel,faction,unit_flags,PassiveSpells,WorldEffects) "
        "VALUES (111248,1,1,35,1049600,'','')");
    auto const row = WorldDatabase.Query("SELECT faction FROM creature_template WHERE entry=111248");
    Require(row && row->Fetch()[0].GetUInt32() == 35, "The isolated historical sniper template was not loaded");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
}

void CheckSniper(Map& map)
{
    WorldSession riderSession(0, "Imposter sniper rider", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer rider(riderSession, map, 361463, Start, RACE_HUMAN);
    rider.UpdateZone(1519, 5154);
    rider.SetPhaseId({Phase}, false);
    rider.SetSkill(SKILL_RIDING, 1, 300, 300);
    rider.learnSpell(90267, false);
    rider.Accept(true);

    Require(rider.CastSpell(&rider, GoldenGryphon, true) == SPELL_CAST_OK && rider.IsMounted() && rider.CanFly(),
        "The native Golden Gryphon did not enable flight before the test");
    rider.AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    Require(rider.IsFlying(), "The fixture rider did not enter the airborne movement state");

    WorldSession anchorSession(0, "Imposter sniper anchor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    auto anchorPosition = Start;
    anchorPosition.m_positionZ += 8.f;
    RolePlayer anchor(anchorSession, map, 361464, anchorPosition, RACE_HUMAN);
    auto const cast = rider.CastSpell(&anchor, SummonSniper, true);
    auto const* summons = rider.GetSummonList(SniperEntry);
    Require(cast == SPELL_CAST_OK && summons->size() == 1, "The native summon spell did not publish one SI:7 Sniper");
    auto* sniper = map.GetCreature(summons->front());
    Require(sniper && sniper->GetExactDist(&anchor) < 0.1f && sniper->ToTempSummon() &&
        sniper->ToTempSummon()->GetSummonerGUID() == rider.GetGUID(), "The native sniper did not use the isolated anchor and original rider");

    auto shoot = [&]
    {
        Require(sniper->CastSpell(&rider, SniperShot, true) == SPELL_CAST_OK, "The native sniper shot was rejected");
        for (uint32 elapsed = 0; elapsed < 400 && !rider.HasAura(FlightRestriction); elapsed += 20)
        {
            sniper->Unit::Update(20);
            rider.Unit::Update(20);
        }
        Require(rider.HasAura(FlightRestriction) && !anchor.HasAura(FlightRestriction),
            "The native missile did not attach its flight restriction to only the rider");
    };
    shoot();
    if (std::getenv("LEGION_IMPOSTER_SNIPER_BASELINE"))
    {
        Require(rider.CanFly() && rider.IsFlying(), "The old shot did not reproduce the missing flight reevaluation");
        std::cout << "COUNTERFACTUAL the native sniper aura reached the target but the active mount kept flying\n";
    }
    else
    {
        Require(!rider.CanFly() && !rider.IsFlying(), "The native shot did not remove the rider's ability to fly");
        Require(rider.CastSpell(&rider, DisableFlyingMounts, true) == SPELL_CAST_OK && rider.HasAura(DisableFlyingMounts),
            "The separate ground-only mount restriction was not present");
        for (uint32 elapsed = 0; elapsed < 1600; elapsed += 20)
            rider.Unit::Update(20);
        Require(!rider.HasAura(FlightRestriction) && !rider.CanFly(),
            "Sniper-shot expiry bypassed the independent ground-only restriction");
        rider.RemoveAurasDueToSpell(DisableFlyingMounts);
        Require(rider.CanFly() && !rider.IsFlying() && rider.IsMounted(),
            "Removing the last restriction failed to restore capability without forcing takeoff");
        shoot();
        Require(!rider.CanFly(), "A repeated valid sniper shot failed to refresh the mount capability");
        for (uint32 elapsed = 0; elapsed < 1600; elapsed += 20)
            rider.Unit::Update(20);
        Require(!rider.HasAura(FlightRestriction) && rider.CanFly() && !rider.IsFlying() && rider.IsMounted(),
            "Native expiry did not restore the mount's capability without forcing takeoff");
        std::cout << "PASS native sniper summon, individual shot, grounded mount capability and restoration on expiry\n";
    }
    sniper->DespawnOrUnsummon();
    map.RemoveAllObjectsInRemoveList();
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        LoadSniperFixture();
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(Start.GetPositionX(), Start.GetPositionY());
        CheckSniper(map);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}

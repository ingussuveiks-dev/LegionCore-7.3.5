#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "QuestPackets.h"
#include "StormwindImposterSniper.h"
#include "TemporarySummon.h"

void AddSC_stormwind_imposter_snipers();

namespace
{
constexpr uint32 SniperEntry = 111248;
constexpr uint32 SummonSniper = 221448;
constexpr uint32 SniperShot = 221479;
constexpr uint32 FlightRestriction = 221480;
constexpr uint32 DisableFlyingMounts = 91124;
constexpr uint32 GoldenGryphon = 32235;

Position const Start{-8841.648f, 902.295f, 97.82f};

void LoadSniperFixture(bool automatic, char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", automatic ? "entry IN(1976,111248)" : "entry=111248");
    if (automatic)
    {
        ShadowTable("spell_script_names", "spell_id IN(221448,221479)");
        if (migration)
            for (unsigned repeat = 0; repeat < 2; ++repeat)
            {
                std::ifstream input(migration);
                Require(bool(input), "Cannot open the staged sniper migration");
                for (std::string statement; std::getline(input, statement, ';');)
                    if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                        WorldDatabase.DirectExecute(statement.c_str());
            }
    }
    else
    {
        // The retained missile regression supplies an isolated historical sniper template.
        WorldDatabase.DirectExecute("DELETE FROM creature_template WHERE entry=111248");
        WorldDatabase.DirectExecute("INSERT INTO creature_template (entry,minlevel,maxlevel,faction,unit_flags,PassiveSpells,WorldEffects) "
            "VALUES (111248,1,1,35,1049600,'','')");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    if (automatic && migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_stormwind_imposter_snipers();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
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

void Refly(RolePlayer& rider)
{
    rider.RemoveSpellCooldown(SummonSniper, false);
    Require(rider.IsMounted() && rider.CanFly(), "The fixture must restore flight capability before attempting takeoff");
    rider.AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
}

void TickShot(Creature& sniper, RolePlayer& rider, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 20)
    {
        sniper.Unit::Update(20);
        rider.Unit::Update(20);
    }
}

void CheckAutomaticSniper(Map& map, bool repaired)
{
    // Locate the roof around the original Old Town route on the extracted map.
    Position airborne;
    float bestRise = 6.0f;
    for (int dx = -20; dx <= 20; dx += 4)
        for (int dy = -20; dy <= 20; dy += 4)
        {
            float const x = -8759.0f + dx;
            float const y = 381.0f + dy;
            map.LoadGrid(x, y);
            float const roof = map.GetHeight(x, y, 170.0f, true, 100.0f);
            float const terrain = map.GetHeight(x, y, 170.0f, false);
            if (roof - terrain <= bestRise || map.GetZoneId(x, y, roof + 10.0f) != StormwindImposterHay::StormwindZone)
                continue;
            bestRise = roof - terrain;
            airborne.Relocate(x, y, roof + 10.0f);
        }
    Require(bestRise > 6.0f, "The test site's extracted map roof must be higher than its terrain");
    std::cout << "Old Town test flight " << airborne.GetPositionX() << ' ' << airborne.GetPositionY() << ' ' <<
        airborne.GetPositionZ() << " roof rise " << bestRise << '\n';
    WorldSession riderSession(0, "Rooftop sniper rider", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession visitorSession(0, "Rooftop sniper visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer rider(riderSession, map, 361463, airborne, RACE_HUMAN);
    RolePlayer visitor(visitorSession, map, 361464, airborne, RACE_ORC);
    for (auto* player : {&rider, &visitor})
    {
        player->UpdateZone(1519, 5149);
        player->SetSkill(SKILL_RIDING, 1, 300, 300);
        player->learnSpell(90267, false);
        Require(player->CastSpell(player, GoldenGryphon, true) == SPELL_CAST_OK, "The native test mount must enable flight");
        Refly(*player);
    }
    rider.Accept(true);
    auto activeSniper = [&](RolePlayer& player) -> Creature*
    {
        auto const* summons = player.GetSummonList(SniperEntry);
        Require(summons->size() <= 1, "The native player route cannot create two live snipers");
        return summons->empty() ? nullptr : map.GetCreature(summons->front());
    };
    auto launch = [&](RolePlayer& player) { sScriptMgr->OnUpdate(&player, 100); };
    launch(visitor);
    Require(!activeSniper(visitor), "A flying visitor without an accepted quest cannot trigger a sniper");
    launch(rider);
    if (!repaired)
    {
        Require(!activeSniper(rider) && !rider.HasAura(FlightRestriction), "The old rooftop route unexpectedly fired");
        std::cout << "COUNTERFACTUAL the mounted rogue over Old Town has no automatic 221448 summon\n";
        return;
    }
    auto* sniper = activeSniper(rider);
    Require(sniper && sniper->AI() && sniper->GetPositionZ() < rider.GetPositionZ() - 2.0f &&
        sniper->GetExactDist(&rider) < StormwindImposterSniper::ShotDistance &&
        sniper->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonSniper &&
        sniper->HasQuestObjectScope() && !visitor.canSeeOrDetect(sniper) && rider.canSeeOrDetect(sniper),
        "The real summon must be published below the rider and visible only within the accepted attempt");
    rider.RemoveSpellCooldown(SummonSniper, false);
    launch(rider);
    Require(activeSniper(rider) == sniper, "A second update must preserve the original live sniper");
    sniper->CastSpell(&visitor, SniperShot, true);
    TickShot(*sniper, visitor, 300);
    Require(!visitor.HasAura(FlightRestriction) && visitor.IsFlying(), "The native missile must reject an unrelated airborne target");
    sniper->AI()->UpdateAI(100);
    TickShot(*sniper, rider, 300);
    Require(rider.HasAura(FlightRestriction) && !rider.IsFlying() && !rider.CanFly(),
        "The rooftop actor's native missile must ground its eligible owner");
    for (uint32 elapsed = 0; elapsed < 1500; elapsed += 20)
        rider.Unit::Update(20);
    Require(rider.CanFly() && !rider.IsFlying(), "Expiry restores capability without a forced takeoff");
    sniper->DespawnOrUnsummon();
    map.RemoveAllObjectsInRemoveList();
    launch(rider);
    Require(!activeSniper(rider), "A mounted player on the ground cannot call another rooftop sniper");

    Refly(rider);
    rider.UpdateZone(12, 9);
    launch(rider);
    Require(!activeSniper(rider), "Outside Stormwind the route must decline the actual mounted rider");
    rider.UpdateZone(1519, 5149);
    launch(rider);
    sniper = activeSniper(rider);
    Require(sniper, "Re-entering Stormwind on an active attempt must restore rooftop detection");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = rider.FindQuestSlot(Imposter);
    rider.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(sniper->IsQuestObjectExpired() && !rider.HasAura(FlightRestriction), "Abandonment must cancel the scoped actor before it fires");
    sniper->AI()->UpdateAI(100);
    map.RemoveAllObjectsInRemoveList();
    Require(!activeSniper(rider), "The canceled sniper must leave the native owner list");
    rider.Accept(true);
    rider.KilledMonsterCredit(StormwindImposterHay::DefeatCredit);
    Refly(rider);
    launch(rider);
    Require(!activeSniper(rider), "A completed local objective must not start another shot after Detheroc's defeat");

    auto const* underCover = sQuestDataStore->GetQuestTemplate(StormwindImposterSniper::UnderCover);
    Require(underCover, "Missing the earlier native quest");
    visitor.AddQuest(underCover, nullptr);
    launch(visitor);
    Require(!activeSniper(visitor), "The earlier quest alone cannot trigger the rooftop actor before Taoshi's departure");
    visitor.KilledMonsterCredit(StormwindImposterSniper::TaoshiDeparture);
    visitor.KilledMonsterCredit(111046);
    Require(visitor.GetQuestStatus(StormwindImposterSniper::UnderCover) == QUEST_STATUS_COMPLETE,
        "The real travel objectives must leave the preceding quest ready to turn in");
    launch(visitor);
    sniper = activeSniper(visitor);
    Require(sniper && sniper->HasQuestObjectScope() && !rider.canSeeOrDetect(sniper), "The earlier eligible Horde route must get its own private sniper");
    visitor.RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    sniper->AI()->UpdateAI(100);
    TickShot(*sniper, visitor, 300);
    Require(!visitor.HasAura(FlightRestriction), "Landing before the scoped actor fires must cancel the shot");
    sniper->DespawnOrUnsummon();
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS automatic native rooftop summon, private attempt, missile, expiry, retry and departure guards\n";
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
        bool const automatic = std::getenv("LEGION_IMPOSTER_ROOFTOP_MODE") != nullptr;
        auto const* migration = std::getenv("LEGION_IMPOSTER_ROOFTOP_MIGRATION");
        LoadSniperFixture(automatic, migration);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(Start.GetPositionX(), Start.GetPositionY());
        if (automatic)
            CheckAutomaticSniper(map, migration != nullptr);
        else
            CheckSniper(map);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}

#define IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
#include "NativeImposterDetheroc.cpp"
#include "AreaTrigger.h"
#include "MoveSpline.h"
#include "PathGenerator.h"
#include "QuestPackets.h"
#include "SpellPackets.h"
#include "StormwindImposterHay.h"
#include <initializer_list>
#include <thread>

struct ImposterHaySave { using Type = void (Player::*)(CharacterDatabaseTransaction&); friend Type Access(ImposterHaySave); };
struct ImposterHayLoadStatus { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(ImposterHayLoadStatus); };
struct ImposterHayLoadObjectives { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(ImposterHayLoadObjectives); };
template struct FixtureAccess<ImposterHaySave, &Player::_SaveQuestStatus>;
template struct FixtureAccess<ImposterHayLoadStatus, &Player::_LoadQuestStatus>;
template struct FixtureAccess<ImposterHayLoadObjectives, &Player::_LoadQuestStatusObjectives>;

namespace ImposterHayFixture
{
using namespace StormwindImposterHay;

Position const Start{-8841.648f, 902.295f, 97.82f};
constexpr uint32 Stealth = 1784;
constexpr uint32 Patroller = 37944;
constexpr uint64 PatrollerSpawn = 11712098;

struct ShelterPlacement
{
    uint64 Spawn;
    uint32 Area;
    Position StreetStart;
    Position Approach;
    char const* Name;
};

ShelterPlacement const TradeDistrict{FirstBaleSpawn + 3, 5148,
    {-8791.608f, 589.024f, 97.667f}, {-8786.048f, 595.279f, 97.673f}, "Trade District"};
ShelterPlacement const Topper{FirstBaleSpawn + 4, 5148,
    {-8821.146f, 682.849f, 97.683f}, {-8815.817f, 680.764f, 98.417f}, "Topper"};
ShelterPlacement const MageQuarterBridge{FirstBaleSpawn + 5, 5154,
    {-8861.224f, 762.600f, 97.015f}, {-8863.000f, 767.000f, 96.917f}, "Mage Quarter bridge"};
ShelterPlacement const OldTownBridge{FirstBaleSpawn + 6, 5390,
    {-8741.800f, 570.954f, 97.437f}, {-8751.000f, 554.000f, 97.492f}, "Old Town bridge"};
ShelterPlacement const CathedralEntrance{FirstBaleSpawn + 7, 5151,
    {-8649.133f, 923.667f, 97.633f}, {-8658.747f, 902.990f, 98.018f}, "Cathedral entrance"};
ShelterPlacement const StockadeBridge{FirstBaleSpawn + 8, 5151,
    {-8713.000f, 739.000f, 97.824f}, {-8722.000f, 746.000f, 97.978f}, "Stockade bridge"};
ShelterPlacement const NorthOldTown{FirstBaleSpawn + 9, 5149,
    {-8637.000f, 453.500f, 102.342f}, {-8632.000f, 456.000f, 102.338f}, "north Old Town"};
ShelterPlacement const JewelcraftingCanal{FirstBaleSpawn + 10, 5390,
    {-8712.000f, 658.000f, 99.297f}, {-8704.000f, 644.000f, 100.535f}, "Jewelcrafting canal"};
ShelterPlacement const WestCathedralCanal{FirstBaleSpawn + 11, 5390,
    {-8723.000f, 843.000f, 96.198f}, {-8723.000f, 848.000f, 96.673f}, "west Cathedral canal"};
ShelterPlacement const EastCathedralCanal{FirstBaleSpawn + 12, 5390,
    {-8715.000f, 753.000f, 98.740f}, {-8710.000f, 748.000f, 98.039f}, "east Cathedral canal"};
ShelterPlacement const CanalTower{FirstBaleSpawn + 13, 5151,
    {-8655.000f, 655.000f, 101.106f}, {-8644.000f, 655.000f, 101.019f}, "canal tower"};
ShelterPlacement const DwarvenCanal{FirstBaleSpawn + 14, 5390,
    {-8524.000f, 645.000f, 100.084f}, {-8513.000f, 645.000f, 100.326f}, "Dwarven District canal"};

void ReplayMigration(char const* migration)
{
    for (unsigned repeat = 0; repeat < 2; ++repeat)
    {
        std::ifstream input(migration);
        Require(bool(input), "Cannot open the fixture migration");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

void LoadScope(bool baseline, char const* migration, char const* rooftop,
    std::initializer_list<char const*> additionalPlacements, bool currentBindings)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", currentBindings ? "entry IN(1326,98100,37944,106000,106075,111248,111249,111307,111313,111321,111322)" :
        "entry IN(98100,37944,111248,111249,111307,111313)");
    ShadowTable("creature", "guid BETWEEN 11712080 AND 11712094 OR guid=11712098");
    ShadowTable("npc_spellclick_spells", "npc_entry=111249");
    ShadowTable("conditions", "SourceTypeOrReferenceId=18 AND SourceGroup=111249 AND SourceEntry=221481");
    ShadowTable("spell_script_names", "spell_id IN(217003,221311,221448,221479,221481,221482,221776)");
    ShadowTable("areatrigger_template", "entry=8122");
    ShadowTable("areatrigger_data", "entry=8122");
    ShadowTable("areatrigger_actions", "entry=8122");
    ShadowTable("areatrigger_scripts", "entry=12350");
    if (rooftop)
        ReplayMigration(rooftop);
    if (migration)
    {
        ReplayMigration(migration);
        for (auto const* additionalPlacement : additionalPlacements)
            if (additionalPlacement)
                ReplayMigration(additionalPlacement);
        auto const result = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE guid BETWEEN 11712080 AND 11712082 "
            "AND id=111249 AND map=0 AND PhaseId='7434'");
        Require(result && result->Fetch()[0].GetUInt32() == 3, "The three earlier shelters must survive reapplying the migrations");
    }
    else
    {
        WorldDatabase.DirectExecute("INSERT IGNORE INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
            "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ErrorTextId,ScriptName,Comment) "
            "VALUES (18,111249,221481,0,0,9,0,37689,0,0,0,0,'','Imposter hay bale fixture requires the accepted quest')");
        WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation) "
            "VALUES (11712080,111249,0,1519,5154,1,'7434',-8841.648,899.295,97.760,0),"
            "(11712081,111249,0,1519,5154,1,'7434',-8838.648,905.295,97.948,0)");
    }
    if (!baseline)
    {
        if (!migration)
        {
            WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='AggressorAI',ScriptName='' WHERE entry=37944");
            WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,spawnMask,PhaseId,position_x,position_y,position_z,orientation) "
                "VALUES (11712098,37944,0,1519,5154,1,'7434',-8842.8,902.2,97.810,0)");
            WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_stormwind_imposter_hay_bale' WHERE entry=111249");
            WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
                "(221481,'spell_stormwind_imposter_hay_charge'),(221482,'spell_stormwind_imposter_hay_shelter')");
            WorldDatabase.DirectExecute("INSERT INTO areatrigger_scripts (entry,ScriptName) VALUES (12350,'at_stormwind_imposter_hay_shelter')");
        }
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry "
            "WHEN 98100 THEN 'npc_dalaran_imposter_taoshi' WHEN 111307 THEN 'npc_stormwind_imposter_detheroc' "
            "WHEN 111313 THEN 'npc_stormwind_imposter_shaw' END WHERE entry IN(98100,111307,111313)");
        WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES "
            "(217003,'spell_stormwind_imposter_slumber'),(221311,'spell_stormwind_imposter_grapple'),"
            "(221776,'spell_stormwind_imposter_return')");
        if (currentBindings)
            // These released bindings are needed to register the current Stormwind
            // script module. This fixture loads no spawns for the scene actors.
            WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry "
                "WHEN 1326 THEN 'npc_stormwind_imposter_sloan' WHEN 106000 THEN 'npc_stormwind_imposter_jasper' "
                "WHEN 106075 THEN 'npc_stormwind_imposter_arthur' ELSE 'npc_stormwind_imposter_entrance_duel' END "
                "WHERE entry IN(1326,106000,106075,111321,111322)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!baseline)
        AddSC_stormwind_city();
    sScriptMgr->SwapScriptContext(true);
    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sConditionMgr->LoadConditions();
    sObjectMgr->LoadNPCSpellClickSpells();
    sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sObjectMgr->LoadCreatures();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
}

void Click(RolePlayer& player, Creature const& bale)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = bale.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    player.Unit::Update(20);
}

void Advance(RolePlayer& player, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time; elapsed += 20)
    {
        player.Unit::Update(20);
        if (auto* shelter = player.GetAreaObject(Shelter))
            shelter->Update(20);
    }
}

void Abandon(RolePlayer& player)
{
    WorldPackets::Quest::QuestLogRemoveQuest packet{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    packet.Entry = player.FindQuestSlot(QuestId);
    Require(packet.Entry < MAX_QUEST_LOG_SIZE, "The active quest is not in the real quest log");
    player.GetSession()->HandleQuestLogRemoveQuest(packet);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The actual abandon packet did not cancel the quest");
}

void CheckRoute(Map& map, bool baseline, uint8 race, bool cancellation)
{
    WorldSession session(0, "Hay bale fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(session, map, race == RACE_HUMAN ? 361458 : 361459, Start, race);
    player.UpdateZone(1519, 5154);
    player.SetPhaseId({StormwindImposterHay::Phase}, false);
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto* nearBale = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bale, FirstBaleSpawn));
    auto* clickedBale = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bale, FirstBaleSpawn + 1));
    Require(nearBale && clickedBale && player.GetExactDist(nearBale) < player.GetExactDist(clickedBale), "Both actual fixture anchors are required");

    if (!baseline)
    {
        Click(player, *clickedBale);
        Require(player.movespline->Finalized() && !player.canSeeOrDetect(clickedBale), "An unaccepted player could see or use a hay bale");
    }
    player.Accept(true);
    Creature* patroller = nullptr;
    if (!baseline && race == RACE_ORC)
    {
        patroller = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Patroller, PatrollerSpawn));
        Require(patroller, "The isolated Stormwind patroller did not load");
        // Establish combat independently of the still-unrestored city hostility rules.
        patroller->setFaction(14);
        Require(patroller->IsHostileTo(&player) && patroller->Attack(&player, true), "The Stormwind patroller could not engage the Horde Rogue");
        Require(player.isInCombat() && patroller->getVictim() == &player, "The test did not start real guard combat");
    }
    Click(player, *clickedBale);
    Require(!player.movespline->Finalized(), "The selected hay bale did not start a native charge");
    auto const& end = player.movespline->FinalDestination();
    Require(clickedBale->GetExactDist(end.x, end.y, end.z) < Radius && nearBale->GetExactDist(end.x, end.y, end.z) > Radius,
        "The native charge selected a position other than the clicked hay bale");
    Require(!player.HasAura(Hidden) && !player.GetQuestObjectiveData(QuestId, Bale) && !player.GetAreaObject(Shelter),
        "The hay shelter counted or protected the player before arrival");

    if (baseline)
    {
        Abandon(player);
        Advance(player, 1000);
        Require(player.GetAreaObject(Shelter) && !player.HasAura(Hidden), "The counterfactual did not reproduce the inactive indefinite shelter");
        player.RemoveAreaObject(Shelter);
        std::cout << "COUNTERFACTUAL the stock charge published an indefinite shelter after quest cancellation without protection\n";
        return;
    }

    if (cancellation)
    {
        Abandon(player);
        Advance(player, 1000);
        Require(!player.HasAura(Hidden) && !player.GetAreaObject(Shelter), "Abandoning during movement left a shelter");
        player.Move(Start);
        player.Accept(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));
        Click(player, *clickedBale);
        Require(!player.movespline->Finalized(), "A valid new attempt could not launch the selected hay bale charge after abandonment");
        Advance(player, 500);
        Require(player.movespline->Finalized() && !player.GetAreaObject(Shelter), "The test missed the delayed native shelter spell");
        Abandon(player);
        player.Accept(true);
        Advance(player, 2500);
        Require(!player.HasAura(Hidden) && !player.GetAreaObject(Shelter) && !player.GetQuestObjectiveData(QuestId, Bale),
            "The old airborne shelter advanced the new accepted attempt");
        player.Move(Start);
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));
        Click(player, *clickedBale);
    }

    Advance(player, 5000);
    auto* shelter = player.GetAreaObject(Shelter);
    std::cout << "POINT arrival distance=" << player.GetExactDist(clickedBale) << " spline=" << player.movespline->GetId()
        << " finalized=" << player.movespline->Finalized() << " shelter=" << (shelter != nullptr)
        << " protection=" << player.HasAura(Hidden) << " credit=" << player.GetQuestObjectiveData(QuestId, Bale) << '\n';
    Require(shelter && shelter->HasQuestObjectScope() && shelter->GetRealEntry() == ShelterEntry &&
        shelter->GetExactDist(clickedBale) < 0.1f && player.HasAura(Hidden) && player.GetQuestObjectiveData(QuestId, Bale) == 1,
        "The real arrival did not publish the scoped shelter, native protection and once-only objective");
    Require(!player.canSeeOrDetect(clickedBale) && player.canSeeOrDetect(nearBale), "A spent bale hid a different bale or remained visible");
    if (patroller)
    {
        Require(player.IsImmunedToDamage(SPELL_SCHOOL_MASK_NORMAL) && patroller->getVictim() != &player &&
            !patroller->Attack(&player, true), "The Stormwind patroller retained or reacquired the sheltered Rogue");
        Require(!player.Attack(patroller, true) && player.CastSpell(patroller, 193315, false) == SPELL_FAILED_PACIFIED,
            "The Rogue could attack with melee or Saber Slash from the shelter");
    }
    player.Move(Start);
    shelter->Update(20);
    shelter->Update(20);
    Advance(player, 200);
    Require(!player.HasAura(Hidden) && !player.GetAreaObject(Shelter) && player.HasAura(Protected) && player.HasAura(Stealth),
        "Normal exit did not remove the shelter and apply the native protection and stealth");
    if (patroller)
    {
        Require(patroller->getVictim() != &player && player.Attack(patroller, true),
            "The original pursuit survived the shelter or the restriction persisted after exit");
        player.AttackStop();
        std::cout << "PASS the shelter removes patroller pursuit and blocks attacks until exit\n";
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    Click(player, *clickedBale);
    Require(player.movespline->Finalized() && player.GetQuestObjectiveData(QuestId, Bale) == 1,
        "Reusing a spent bale started movement or added credit");
    Click(player, *nearBale);
    Advance(player, 5000);
    Require(player.GetQuestObjectiveData(QuestId, Bale) == 2 && player.HasAura(Hidden), "An independent hay bale did not remain usable");
    Abandon(player);
    if (auto* active = player.GetAreaObject(Shelter))
    {
        active->Update(20);
        active->Update(20);
    }
    Require(!player.HasAura(Hidden) && !player.GetAreaObject(Shelter), "The abandoned route retained its protection or shelter");
    std::cout << "PASS scoped hay bale charge, arrival, protection, exit, one-use and cancellation for race " << unsigned(race) << '\n';
}

void CheckPlacement(Map& map, bool fullRoute)
{
    struct Site
    {
        Position Approach;
        uint32 Area;
    };
    std::vector<Site> sites = {{{-8841.648f, 902.295f, 97.810f}, 5154}, {{-8703.92f, 466.02f, 96.230f}, 5149},
        {{-8752.94f, 376.321f, 100.816f}, 5149}};
    if (fullRoute)
        for (auto const* placement : {&TradeDistrict, &Topper, &MageQuarterBridge, &OldTownBridge, &CathedralEntrance,
            &StockadeBridge, &NorthOldTown, &JewelcraftingCanal, &WestCathedralCanal, &EastCathedralCanal, &CanalTower, &DwarvenCanal})
        {
            Require(placement->Spawn == FirstBaleSpawn + sites.size(), "Full-route fixture sites must match the persisted bale order");
            sites.push_back({placement->Approach, placement->Area});
        }
    WorldSession session(0, "Hay bale placement fixture", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(session, map, 361460, sites[0].Approach, RACE_HUMAN);
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    player.Accept(true);
    for (uint32 slot = 0; slot < std::size(sites); ++slot)
    {
        auto const& site = sites[slot];
        map.LoadGrid(site.Approach.GetPositionX(), site.Approach.GetPositionY());
        player.Move(site.Approach);
        player.UpdateZone(1519, site.Area);
        player.SetPhaseId({StormwindImposterHay::Phase}, false);
        auto* bale = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bale, FirstBaleSpawn + slot));
        Require(bale && bale->IsAlive() && player.canSeeOrDetect(bale) && player.IsWithinLOSInMap(bale), "A candidate hay bale is inaccessible");
        float const floor = map.GetHeight(player.GetPhases(), bale->GetPositionX(), bale->GetPositionY(), bale->GetPositionZ() + 1.f,
            true, 7.f, nullptr, &player);
        std::cout << "POINT placement " << bale->GetDBTableGUIDLow() << " spawn Z=" << bale->GetPositionZ() << " floor=" << floor << '\n';
        Require(std::abs(floor - bale->GetPositionZ()) < 0.3f, "The placed hay bale floats or sinks into the tested ground");
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));
        Click(player, *bale);
        Require(!player.movespline->Finalized(), "A deployed-coordinate hay bale did not start its native charge");
        Advance(player, 5000);
        auto* shelter = player.GetAreaObject(Shelter);
        Require(shelter && shelter->GetTargetGuid() == bale->GetGUID() && player.HasAura(Hidden) &&
            player.GetQuestObjectiveData(QuestId, Bale) == int32(slot + 1) &&
            player.getQuestStatus(QuestId)->SavedScriptData == (1u << (slot + 1)) - 1,
            "The migrated hay bale did not admit its own shelter and record independent credit");
        player.Move(site.Approach);
        Advance(player, 200);
        Require(!player.GetAreaObject(Shelter) && !player.HasAura(Hidden), "The migrated shelter was not removed on exit");
        std::cout << "PASS restored hay bale placement " << (FirstBaleSpawn + slot) << " floor=" << floor << '\n';
    }
    if (fullRoute)
    {
        Require(sites.size() == BaleCount && player.GetQuestObjectiveData(QuestId, Bale) == int32(BaleCount) &&
            player.getQuestStatus(QuestId)->SavedScriptData == AllBales && IsOnRoute(player) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
            "The optional shelter objective must cap at all fifteen credits while the main quest stays active");
        auto* last = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bale, DwarvenCanal.Spawn));
        Require(last && !player.canSeeOrDetect(last), "The final shelter stayed visible after all fifteen credits");
        Click(player, *last);
        Require(player.movespline->Finalized() && player.GetQuestObjectiveData(QuestId, Bale) == int32(BaleCount),
            "Reusing the final shelter changed the complete optional objective");
        std::cout << "PASS all fifteen deployed shelters give independent credit in one accepted attempt\n";
    }
}

void CheckRouteShelter(Map& map, ShelterPlacement const& placement, bool migrated)
{
    map.LoadGrid(placement.Approach.GetPositionX(), placement.Approach.GetPositionY());
    auto* bale = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bale, placement.Spawn));
    if (!migrated)
    {
        Require(!bale, "The isolated baseline already has the selected shelter");
        std::cout << "COUNTERFACTUAL the " << placement.Name << " shelter is missing with only the previous placement migrations\n";
        return;
    }

    Require(bale && bale->IsAlive() && bale->GetPhases().contains(StormwindImposterHay::Phase) &&
        map.GetAreaId(bale->GetPositionX(), bale->GetPositionY(), bale->GetPositionZ() + 0.1f) == placement.Area,
        "The migrated shelter was not loaded at the phased site");
    Require(BaleBit(*bale) == (1u << (placement.Spawn - FirstBaleSpawn)), "The shelter must keep an independent persisted bit");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        WorldSession session(0, placement.Name, {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        RolePlayer player(session, map, 361463 + race, placement.Approach, race);
        player.UpdateZone(1519, placement.Area);
        player.SetPhaseId({StormwindImposterHay::Phase}, false);
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player.SetFloatValue(field, 1.0f);

        Click(player, *bale);
        Require(player.movespline->Finalized() && !player.canSeeOrDetect(bale), "The shelter admitted an unaccepted Rogue");
        player.Accept(true);

        float const floor = map.GetHeight(player.GetPhases(), bale->GetPositionX(), bale->GetPositionY(), bale->GetPositionZ() + 1.f,
            true, 4.f, nullptr, &player);
        PathGenerator path(&player);
        Require(path.CalculatePath(placement.StreetStart, *bale) && path.GetPathType() == PATHFIND_NORMAL,
            "The original street approach cannot reach the shelter through the native mesh");
        auto const& end = path.GetActualEndPosition();
        Require(bale->GetExactDist(end.x, end.y, end.z) < 0.6f && std::abs(floor - bale->GetPositionZ()) < 0.15f &&
            player.canSeeOrDetect(bale) && player.IsWithinLOSInMap(bale), "The curb placement fails ground, reachability or LOS checks");

        Click(player, *bale);
        Require(!player.movespline->Finalized() && !player.GetQuestObjectiveData(QuestId, Bale) && !player.HasAura(Hidden),
            "The actual charge did not defer progression and protection until arrival");
        Advance(player, 5000);
        auto* shelter = player.GetAreaObject(Shelter);
        Require(shelter && shelter->GetTargetGuid() == bale->GetGUID() && player.HasAura(Hidden) &&
            player.GetQuestObjectiveData(QuestId, Bale) == 1 && player.getQuestStatus(QuestId)->SavedScriptData == BaleBit(*bale),
            "The active shelter did not protect and credit the selected bale");

        player.Move(placement.Approach);
        Advance(player, 200);
        Require(!player.GetAreaObject(Shelter) && !player.HasAura(Hidden) && player.HasAura(Protected),
            "The native exit did not remove the shelter and apply its short protection");
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));
        Click(player, *bale);
        Require(player.movespline->Finalized() && player.GetQuestObjectiveData(QuestId, Bale) == 1,
            "The spent shelter could be used again in the same attempt");
        Abandon(player);
        player.Accept(true);
        Require(!player.GetQuestObjectiveData(QuestId, Bale) && player.canSeeOrDetect(bale),
            "The exact bale stayed spent after fresh acceptance");
        std::cout << "PASS " << placement.Name << " shelter " << placement.Spawn << " race=" << unsigned(race)
            << " floor=" << floor << " path=" << path.GetTotalLength() << '\n';
    }
}

template <class Callback>
void Await(Callback& callback)
{
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!callback.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out waiting for fixture quest storage");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void SaveQuestLog(Player& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    (player.*Access(ImposterHaySave{}))(transaction);
    auto receipt = CharacterDatabase.AsyncCommitTransaction(transaction);
    receipt.AfterComplete([](bool saved) { Require(saved, "The native quest transaction did not commit"); });
    Await(receipt);
}

void LoadQuestLog(Player& player)
{
    auto load = [&](CharacterDatabaseStatements id, void (Player::*loader)(PreparedQueryResult))
    {
        auto* statement = CharacterDatabase.GetPreparedStatement(id);
        statement->setUInt32(0, player.GetSession()->GetAccountId());
        statement->setUInt64(1, player.GetGUIDLow());
        auto query = CharacterDatabase.AsyncQuery(statement);
        query.WithPreparedCallback([&](PreparedQueryResult rows)
        {
            Require(bool(rows), "The native quest query did not recover the accepted quest");
            (player.*loader)(rows);
        });
        Await(query);
    };
    load(CHAR_SEL_CHARACTER_QUESTSTATUS, Access(ImposterHayLoadStatus{}));
    load(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES, Access(ImposterHayLoadObjectives{}));
    sScriptMgr->OnPlayerLogin(&player);
}

void CheckPersistence(Map& map, bool unfixedStorage)
{
    Require(sConfigMgr->GetIntDefault("CharacterDatabase.WorkerThreads", 1) == 1 &&
        sConfigMgr->GetIntDefault("CharacterDatabase.SynchThreads", 1) == 1, "The private character fixture requires one worker and one synchronous connection");
    // The verified fixture starts read-only. Only the isolated character connections need writes.
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    constexpr uint32 Character = 361461;
    constexpr uint32 LegacyCharacter = 361462;
    auto* used = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bale, FirstBaleSpawn + 1));
    auto* available = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Bale, FirstBaleSpawn));
    Require(used && available, "The persistence check requires two distinct fixture bales");

    auto prepare = [](RolePlayer& player)
    {
        player.UpdateZone(1519, 5154);
        player.SetPhaseId({StormwindImposterHay::Phase}, false);
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player.SetFloatValue(field, 1.0f);
    };

    {
        WorldSession session(0, "Hay bale logout", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        RolePlayer player(session, map, Character, Start, RACE_HUMAN);
        prepare(player);
        player.Accept(true);
        Click(player, *used);
        Advance(player, 5000);
        Require(player.GetQuestObjectiveData(QuestId, Bale) == 1 && player.HasAura(Hidden) &&
            player.getQuestStatus(QuestId)->SavedScriptData == BaleBit(*used), "The exact bale was not used before saving");
        sScriptMgr->OnPlayerBeforeLogout(&player);
        Require(!player.HasAura(Hidden) && !player.GetAreaObject(Shelter), "Logout retained the live shelter");
        SaveQuestLog(player);
    }

    {
        WorldSession session(0, "Hay bale login", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        RolePlayer player(session, map, Character, Start, RACE_HUMAN);
        prepare(player);
        LoadQuestLog(player);
        Require(player.GetQuestObjectiveData(QuestId, Bale) == 1 && IsOnRoute(player) && !player.HasAura(Hidden) &&
            !player.GetAreaObject(Shelter), "Login lost the real objective or restored a transient shelter");
        if (unfixedStorage)
        {
            Require(!player.getQuestStatus(QuestId)->SavedScriptData && player.canSeeOrDetect(used),
                "The old loader did not reproduce the loss of the used bale");
            std::cout << "COUNTERFACTUAL the native save and login preserved the counter but lost the used bale\n";
            return;
        }

        Require(player.getQuestStatus(QuestId)->SavedScriptData == BaleBit(*used) && !player.canSeeOrDetect(used) &&
            player.canSeeOrDetect(available), "Login did not preserve the exact used bale and the other bale's visibility");
        Click(player, *used);
        Require(player.movespline->Finalized() && player.GetQuestObjectiveData(QuestId, Bale) == 1,
            "The original bale was reusable after login");
        Click(player, *available);
        Advance(player, 5000);
        Require(player.HasAura(Hidden) && player.GetQuestObjectiveData(QuestId, Bale) == 2,
            "An unused bale failed after login");
        Abandon(player);
        player.Move(Start);
        player.Accept(true);
        Require(!player.GetQuestObjectiveData(QuestId, Bale) && !player.getQuestStatus(QuestId)->SavedScriptData &&
            player.canSeeOrDetect(used) && player.canSeeOrDetect(available), "A new quest acceptance inherited used bales");
        std::cout << "PASS persisted exact bale, native counter and fresh acceptance across a new session\n";
    }

    {
        WorldSession session(0, "Legacy hay bale logout", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        RolePlayer player(session, map, LegacyCharacter, Start, RACE_ORC);
        prepare(player);
        player.Accept(true);
        player.KilledMonsterCredit(Bale);
        SaveQuestLog(player);
        CharacterDatabase.DirectExecute("DELETE FROM character_queststatus_objectives WHERE guid=361462 AND quest=37689 AND objective=127");
    }

    {
        WorldSession session(0, "Legacy hay bale login", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
        RolePlayer player(session, map, LegacyCharacter, Start, RACE_ORC);
        prepare(player);
        LoadQuestLog(player);
        Require(player.GetQuestObjectiveData(QuestId, Bale) == 1 && !player.getQuestStatus(QuestId)->SavedScriptData &&
            player.canSeeOrDetect(used) && player.canSeeOrDetect(available),
            "An old count lost progress or the loader invented a used bale");
        Click(player, *available);
        Advance(player, 5000);
        Require(player.HasAura(Hidden) && player.GetQuestObjectiveData(QuestId, Bale) == 2 &&
            player.getQuestStatus(QuestId)->SavedScriptData == BaleBit(*available),
            "An old accepted quest could not gain new per-bale progress");
        Abandon(player);
        sScriptMgr->OnPlayerBeforeLogout(&player);
        std::cout << "PASS legacy counter without a saved bale keeps progress and records later uses\n";
    }
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        bool const baseline = std::getenv("LEGION_TORMMOK_BARRACKS_BASELINE") != nullptr;
        auto const* placement = std::getenv("LEGION_IMPOSTER_RETURN_MIGRATION");
        auto const* tradeDistrict = std::getenv("LEGION_IMPOSTER_HAY_TRADE_MIGRATION");
        auto const* tradeMode = std::getenv("LEGION_IMPOSTER_HAY_TRADE_MODE");
        auto const* topper = std::getenv("LEGION_IMPOSTER_HAY_TOPPER_MIGRATION");
        auto const* topperMode = std::getenv("LEGION_IMPOSTER_HAY_TOPPER_MODE");
        auto const* canals = std::getenv("LEGION_IMPOSTER_HAY_CANALS_MIGRATION");
        auto const* canalsMode = std::getenv("LEGION_IMPOSTER_HAY_CANALS_MODE");
        auto const* cathedral = std::getenv("LEGION_IMPOSTER_HAY_CATHEDRAL_MIGRATION");
        auto const* cathedralMode = std::getenv("LEGION_IMPOSTER_HAY_CATHEDRAL_MODE");
        auto const* stockade = std::getenv("LEGION_IMPOSTER_HAY_STOCKADE_MIGRATION");
        auto const* stockadeMode = std::getenv("LEGION_IMPOSTER_HAY_STOCKADE_MODE");
        auto const* northOldTown = std::getenv("LEGION_IMPOSTER_HAY_NORTH_OLD_TOWN_MIGRATION");
        auto const* northOldTownMode = std::getenv("LEGION_IMPOSTER_HAY_NORTH_OLD_TOWN_MODE");
        auto const* jewelcrafting = std::getenv("LEGION_IMPOSTER_HAY_JEWELCRAFTING_MIGRATION");
        auto const* jewelcraftingMode = std::getenv("LEGION_IMPOSTER_HAY_JEWELCRAFTING_MODE");
        auto const* cathedralCanal = std::getenv("LEGION_IMPOSTER_HAY_CATHEDRAL_CANAL_MIGRATION");
        auto const* cathedralCanalMode = std::getenv("LEGION_IMPOSTER_HAY_CATHEDRAL_CANAL_MODE");
        auto const* canalTower = std::getenv("LEGION_IMPOSTER_HAY_CANAL_TOWER_MIGRATION");
        auto const* canalTowerMode = std::getenv("LEGION_IMPOSTER_HAY_CANAL_TOWER_MODE");
        auto const* dwarvenCanal = std::getenv("LEGION_IMPOSTER_HAY_DWARVEN_CANAL_MIGRATION");
        auto const* dwarvenCanalMode = std::getenv("LEGION_IMPOSTER_HAY_DWARVEN_CANAL_MODE");
        auto const* rooftop = std::getenv("LEGION_IMPOSTER_ROOFTOP_MIGRATION");
        Require(!baseline || !placement, "The expected old behavior must use only isolated fixture placements");
        Require(!tradeMode || (placement && rooftop &&
            ((std::string_view(tradeMode) == "baseline" && !tradeDistrict) ||
             (std::string_view(tradeMode) == "repaired" && tradeDistrict))), "The Trade District check requires matching fixture migrations");
        Require(!topperMode || (placement && rooftop && tradeDistrict &&
            ((std::string_view(topperMode) == "baseline" && !topper) ||
             (std::string_view(topperMode) == "repaired" && topper))), "The Topper shelter requires matching fixture migrations");
        Require(!canalsMode || (placement && rooftop && tradeDistrict && topper &&
            ((std::string_view(canalsMode) == "baseline" && !canals) ||
             (std::string_view(canalsMode) == "repaired" && canals))), "The canal shelters require matching fixture migrations");
        Require(!cathedralMode || (placement && rooftop && tradeDistrict && topper && canals &&
            ((std::string_view(cathedralMode) == "baseline" && !cathedral) ||
             (std::string_view(cathedralMode) == "repaired" && cathedral))), "The Cathedral shelter requires matching fixture migrations");
        Require(!stockadeMode || (placement && rooftop && tradeDistrict && topper && canals && cathedral &&
            ((std::string_view(stockadeMode) == "baseline" && !stockade) ||
             (std::string_view(stockadeMode) == "repaired" && stockade))), "The Stockade shelter requires matching fixture migrations");
        Require(!northOldTownMode || (placement && rooftop && tradeDistrict && topper && canals && cathedral && stockade &&
            ((std::string_view(northOldTownMode) == "baseline" && !northOldTown) ||
             (std::string_view(northOldTownMode) == "repaired" && northOldTown))), "The north Old Town shelter requires matching fixture migrations");
        Require(!jewelcraftingMode || (placement && rooftop && tradeDistrict && topper && canals && cathedral && stockade && northOldTown &&
            ((std::string_view(jewelcraftingMode) == "baseline" && !jewelcrafting) ||
             (std::string_view(jewelcraftingMode) == "repaired" && jewelcrafting))), "The Jewelcrafting canal shelter requires matching fixture migrations");
        Require(!cathedralCanalMode || (placement && rooftop && tradeDistrict && topper && canals && cathedral && stockade && northOldTown && jewelcrafting &&
            ((std::string_view(cathedralCanalMode) == "baseline" && !cathedralCanal) ||
             (std::string_view(cathedralCanalMode) == "repaired" && cathedralCanal))), "The Cathedral canal shelters require matching fixture migrations");
        Require(!canalTowerMode || (placement && rooftop && tradeDistrict && topper && canals && cathedral && stockade && northOldTown &&
            jewelcrafting && cathedralCanal && ((std::string_view(canalTowerMode) == "baseline" && !canalTower) ||
             (std::string_view(canalTowerMode) == "repaired" && canalTower))), "The canal tower shelter requires matching fixture migrations");
        Require(!dwarvenCanalMode || (placement && rooftop && tradeDistrict && topper && canals && cathedral && stockade && northOldTown &&
            jewelcrafting && cathedralCanal && canalTower && ((std::string_view(dwarvenCanalMode) == "baseline" && !dwarvenCanal) ||
             (std::string_view(dwarvenCanalMode) == "repaired" && dwarvenCanal))), "The Dwarven District canal shelter requires matching fixture migrations");
        bool const checkCanalTower = canalTowerMode || dwarvenCanalMode;
        bool const checkCathedralCanal = cathedralCanalMode || checkCanalTower;
        bool const checkJewelcrafting = jewelcraftingMode || checkCathedralCanal;
        bool const checkNorthOldTown = northOldTownMode || checkJewelcrafting;
        ImposterHayFixture::LoadScope(baseline, placement, rooftop,
            {tradeDistrict, topper, canals, cathedral, stockade, northOldTown, jewelcrafting, cathedralCanal, canalTower, dwarvenCanal},
            topperMode || canalsMode || cathedralMode || stockadeMode || checkNorthOldTown);
        auto const& shelterTiming = sSpellMgr->GetSpellInfo(StormwindImposterHay::Shelter)->GetMisc(DIFFICULTY_NONE)->MiscData;
        std::cout << "POINT shelter missile speed=" << shelterTiming.Speed << " launch delay=" << shelterTiming.LaunchDelay << '\n';
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(ImposterHayFixture::Start.GetPositionX(), ImposterHayFixture::Start.GetPositionY());
        if (placement)
        {
            ImposterHayFixture::CheckPlacement(map, dwarvenCanalMode && dwarvenCanal);
            if (tradeMode || topperMode || canalsMode || cathedralMode || stockadeMode || checkNorthOldTown)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::TradeDistrict, tradeDistrict != nullptr);
            if (topperMode || canalsMode || cathedralMode || stockadeMode || checkNorthOldTown)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::Topper, topper != nullptr);
            if (canalsMode || cathedralMode || stockadeMode || checkNorthOldTown)
            {
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::MageQuarterBridge, canals != nullptr);
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::OldTownBridge, canals != nullptr);
            }
            if (cathedralMode || stockadeMode || checkNorthOldTown)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::CathedralEntrance, cathedral != nullptr);
            if (stockadeMode || checkNorthOldTown)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::StockadeBridge, stockade != nullptr);
            if (checkNorthOldTown)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::NorthOldTown, northOldTown != nullptr);
            if (checkJewelcrafting)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::JewelcraftingCanal, jewelcrafting != nullptr);
            if (checkCathedralCanal)
            {
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::WestCathedralCanal, cathedralCanal != nullptr);
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::EastCathedralCanal, cathedralCanal != nullptr);
            }
            if (checkCanalTower)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::CanalTower, canalTower != nullptr);
            if (dwarvenCanalMode)
                ImposterHayFixture::CheckRouteShelter(map, ImposterHayFixture::DwarvenCanal, dwarvenCanal != nullptr);
        }
        else
        {
            bool const unfixedStorage = std::getenv("LEGION_IMPOSTER_HAY_PERSISTENCE_BASELINE") != nullptr;
            if (!unfixedStorage)
            {
                ImposterHayFixture::CheckRoute(map, baseline, RACE_HUMAN, true);
                if (!baseline)
                    ImposterHayFixture::CheckRoute(map, false, RACE_ORC, false);
            }
            if (!baseline)
                ImposterHayFixture::CheckPersistence(map, unfixedStorage);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return status;
}

#define GARRISON_RESOURCE_QUEST_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonResourceQuest.cpp"
#include "AchievementMgr.h"
#include "CreatureTextMgr.h"
#include "GarrisonMgr.h"
#include "SpellPackets.h"

void AddSC_frostwall_olin();

namespace
{
constexpr uint32 FrostwallMap = 1116, FrostwallZone = 6720, OlinQuest = 34462, Army = 34861;
constexpr uint32 Prison = 80578, Captive = 80577, Liberated = 80582, Zog = 79740;
constexpr uint32 GarrisonMapId = 1152, MissionQuest = 34775;
constexpr uint64 PrisonSpawn = 345237, ZogSpawn = 344876;

void LoadOlin(bool baseline)
{
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34861,34462,34775,34461)");
    LoadBarrensQuests(query.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(345237,344876,344918)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34861,34462,34775)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34861,34462,34775)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(80577,80578)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=80578");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6720 AND entry=14");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE mission_quest_link AS SELECT * FROM legion_world.mission_quest_link WHERE QuestID IN(34861,34462,34775,34461)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6720 AND SourceEntry=14) OR (SourceTypeOrReferenceId=18 AND SourceGroup IN(80577,80578))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sGarrisonMgr.Initialize();

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
#ifndef FROSTWALL_OLIN_ORIGINAL_BUILD
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_frostwall_olin();
        sScriptMgr->SwapScriptContext(true);
    }
#endif

    std::unordered_map<uint32, std::vector<uint32>> maps{{FrostwallMap, {}}, {GarrisonMapId, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void EnterQuestMap(LootPlayer& player, Map& destination, Position const& position)
{
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&destination);
    player.Relocate(position);
    destination.LoadGrid(position.GetPositionX(), position.GetPositionY());
    destination.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(position.GetPositionX(), position.GetPositionY())));
    player.Unit::AddToWorld();
    player.GetSession()->SetMap(&destination);
    uint32 zone = 0, area = 0;
    destination.GetZoneAndAreaId(zone, area, player.GetPositionX(), player.GetPositionY(), player.GetPositionZ());
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().NotifyStoresReloaded();
}

void CheckOlin()
{
    bool const baseline = std::getenv("FROSTWALL_OLIN_BASELINE") != nullptr;
    LoadOlin(baseline);
    Map field(FrostwallMap, 0, 0, DIFFICULTY_NONE);
    uint32 const playerId = 344620;
    MapInstanced parent(GarrisonMapId, 0);
    GarrisonMap home(GarrisonMapId, 0, playerId, &parent, ObjectGuid::Create<HighGuid::Player>(playerId));
    Position const origin = SpawnPoint(PrisonSpawn);
    LootPlayer player(KeepSession(field, "Olin's rescuer"), field, playerId, origin);
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(91);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    uint32 zone = 0, area = 0;
    field.GetZoneAndAreaId(zone, area, origin.GetPositionX(), origin.GetPositionY(), origin.GetPositionZ());
    Require(zone == FrostwallZone && area, "Olin's actual cage is outside its original phase zone");
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().NotifyStoresReloaded();

    auto* prison = field.GetCreature(ObjectGuid::Create<HighGuid::Vehicle>(FrostwallMap, Prison, PrisonSpawn));
    Require(prison && prison->GetVehicleKit(), "The original Olin cage did not load");
    for (unsigned tick = 0; tick < 30 && !prison->GetVehicleKit()->GetPassenger(0); ++tick)
    {
        prison->Update(100);
        std::list<Creature*> boarding;
        prison->GetCreatureListWithEntryInGrid(boarding, Captive, 6.f);
        for (Creature* actor : boarding)
            actor->Update(100);
    }
    Unit* captive = prison->GetVehicleKit()->GetPassenger(0);
    Require(captive && captive->GetEntry() == Captive, "The original captive did not board the real cage's accessory seat");
    Require(player.InSamePhase(prison) == baseline, "The unqualified observer sees the wrong cage phase");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL Olin's cage appears without an accepted quest\n";
        return;
    }

    EnterQuestMap(player, home, SpawnPoint(GazloweSpawn));
    ResourceGarrison estate(player);
    player.*Access(ResourceGarrisonTag{}) = &estate;
    struct Detach
    {
        LootPlayer& player;
        ~Detach() { player.*Access(ResourceGarrisonTag{}) = nullptr; player.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    Require(estate.Create(SITE_ID_GARRISON_HORDE, true), "The original level-one Frostwall could not be created");
    player.GetAchievementMgr()->CheckAllAchievementCriteria(&player);
    player.SetRewardedQuest(34461);
    auto& gazlowe = FindActor(player, Receiver, GazloweSpawn);
    Accept(player, gazlowe, Army);
    Move(player, SpawnPoint(ZogSpawn));
    auto& zog = FindActor(player, Zog, ZogSpawn);
    Reward(player, zog, Army);
    Require(player.GetQuestRewardStatus(Army), "We Need An Army did not progress from Gazlowe to Warmaster Zog");

    Accept(player, zog, OlinQuest);
    Require(player.GetQuestStatus(OlinQuest) == QUEST_STATUS_INCOMPLETE, "Warmaster Zog did not admit the rescue");
    EnterQuestMap(player, field, origin);
    Require(player.InSamePhase(prison) && player.InSamePhase(captive), "Accepting the rescue did not reveal the original cage and captive");

    WorldPackets::Spells::SpellClick release{WorldPacket(CMSG_SPELL_CLICK)};
    release.SpellClickUnitGuid = captive->GetGUID();
    Position distant = origin;
    distant.Relocate(origin.GetPositionX() + 25.f, origin.GetPositionY(), origin.GetPositionZ());
    Move(player, distant);
    player.GetSession()->HandleSpellClick(release);
    Advance(player, 200);
    Require(!player.GetQuestObjectiveData(OlinQuest, Captive) && player.GetSummonList(Liberated)->empty(),
        "A distant request released the prisoner");
    Move(player, origin);
    player.GetSession()->HandleSpellClick(release);
    Advance(player, 1500);
    Require(player.GetQuestObjectiveData(OlinQuest, Captive) == 1 && player.GetQuestStatus(OlinQuest) == QUEST_STATUS_COMPLETE,
        "The captive's native rescue spell did not complete the encounter");
    auto* actors = player.GetSummonList(Liberated);
    auto* freed = actors->size() == 1 ? field.GetCreature(actors->front()) : nullptr;
    Require(freed && freed->ToTempSummon() && freed->IsInPersonnalVisibilityList(player.GetGUID()),
        "The original freed Olin did not appear once for the rescuer");
    player.GetSession()->HandleSpellClick(release);
    Advance(player, 1000);
    Require(player.GetQuestObjectiveData(OlinQuest, Captive) == 1 && player.GetSummonList(Liberated)->size() == 1,
        "Another click repeated the already-completed rescue");
    player.GetPhaseMgr().NotifyStoresReloaded();
    Require(!player.InSamePhase(prison), "The completed player still sees the captive phase");
    Require(player.InSamePhase(freed), "The freed Olin shared the captive's departing phase");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(OlinQuest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(player, 500);
    Require(player.GetQuestStatus(OlinQuest) == QUEST_STATUS_NONE, "The quest log did not abandon the completed rescue");
    EnterQuestMap(player, home, SpawnPoint(ZogSpawn));
    Accept(player, zog, OlinQuest);
    EnterQuestMap(player, field, origin);
    Require(player.InSamePhase(prison) && player.canSeeOrDetect(captive),
        "The same player could not see the original prisoner after accepting again");
    if (auto* previous = actors->empty() ? nullptr : field.GetCreature(actors->front()))
    {
        previous->ToTempSummon()->UnSummon();
        field.RemoveAllObjectsInRemoveList();
    }
    std::cout << "CASE Retry before release status=" << +player.GetQuestStatus(OlinQuest)
        << " oldActors=" << actors->size() << " prison=" << player.InSamePhase(prison) << std::endl;
    player.GetSession()->HandleSpellClick(release);
    Advance(player, 1500);
    std::cout << "CASE Retry after release status=" << +player.GetQuestStatus(OlinQuest)
        << " credit=" << player.GetQuestObjectiveData(OlinQuest, Captive) << " actors=" << actors->size() << std::endl;
    Require(player.GetQuestStatus(OlinQuest) == QUEST_STATUS_COMPLETE && player.GetSummonList(Liberated)->size() == 1,
        "The rescue could not be completed again after abandonment");

    EnterQuestMap(player, home, SpawnPoint(ZogSpawn));
    Reward(player, zog, OlinQuest);
    Advance(player, 200);
    auto const& followers = estate.GetFollowers(GARRISON_TYPE_GARRISON);
    Require(player.GetQuestRewardStatus(OlinQuest) && followers.size() == 1 && followers.begin()->second.PacketInfo.GarrFollowerID == 34,
        "Warmaster Zog did not reward the rescue and recruit the actual follower");
    Accept(player, zog, MissionQuest);
    Require(player.GetQuestStatus(MissionQuest) == QUEST_STATUS_INCOMPLETE, "The rescue did not unlock Mission Probable");
    std::cout << "PASS We Need An Army, Olin's native rescue, follower reward and Mission Probable offer\n";
}
}

#ifndef FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOlin, false); }
#endif

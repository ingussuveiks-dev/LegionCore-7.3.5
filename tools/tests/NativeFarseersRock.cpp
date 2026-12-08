#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MapInstanced.h"

void AddSC_frostfire_farseers_rock();

namespace
{
constexpr uint32 Draenor = 1116, Frostwall = 1330, Arrival = 32979, Ritual = 32980;
constexpr uint32 Thrall = 74808, Draka = 72230, DrekThar = 74253;
constexpr uint64 ThrallSpawn = 347897, DrakaSpawn = 25393997, DrekTharSpawn = 25393998;

void LoadArrival()
{
    LoadBarrensQuests(
#include "NativeFarseersRock.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(347897,25393997,25393998)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32979,32980,32983,33444)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(32979,32980,32983,33444)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    if (!std::getenv("FARSEERS_ROCK_BASELINE"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_frostfire_farseers_rock();
        sScriptMgr->SwapScriptContext(true);
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Draenor, {}}, {Frostwall, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void TravelToRock(LootPlayer& player, Map& map, Position const& position)
{
    player.GetMap()->RemovePlayerFromMap(&player, false);
    player.ResetMap();
    player.SetMap(&map);
    player.GetSession()->SetMap(&map);
    player.Relocate(position);
    Require(map.AddPlayerToMap(&player, false), "The player could not enter Frostfire Ridge");
    player.UpdateZone(6720, 6871);
}

void CheckArrival()
{
    LoadArrival();
    Map ridge(Draenor, 0, 0, DIFFICULTY_NONE);
    MapInstanced parent(Frostwall, 300);
    InstanceMap frostwall(Frostwall, 300, 329790, DIFFICULTY_NORMAL, &parent);
    auto const* placement = sObjectMgr->GetCreatureData(ThrallSpawn);
    Require(placement && placement->id == Thrall, "Frostwall lost the original Thrall offer");
    LootPlayer horde(KeepSession(frostwall, "Farseer's Rock visitor"), frostwall, 329790,
        Position(placement->posX, placement->posY, placement->posZ, placement->orientation));
    struct InstanceBinding
    {
        Player& player;
        ~InstanceBinding() { player.UnbindInstance(Frostwall, DIFFICULTY_NORMAL, true); }
    } resetBinding{horde};
    PrepareVisitor(horde, RACE_ORC);
    horde.SetLevel(100);
    std::list<Creature*> sources;
    horde.GetCreatureListWithEntryInGrid(sources, Thrall, 5.f);
    Require(sources.size() == 1 && sources.front()->GetDBTableGUIDLow() == ThrallSpawn, "The original Frostwall giver did not spawn");
    auto& thrall = *sources.front();
    Accept(horde, thrall, Arrival);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_INCOMPLETE, "Thrall's original offer did not activate a travel objective");
    if (std::getenv("FARSEERS_ROCK_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(DrakaSpawn) && !sObjectMgr->GetCreatureData(DrekTharSpawn),
            "The original data already spawned the arrival actors");
        horde.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL: Thrall offers the campaign but neither arrival actor exists\n";
        return;
    }

    auto& draka = *Spawn(ridge, Draka, DrakaSpawn);
    auto& drekThar = *Spawn(ridge, DrekThar, DrekTharSpawn);
    Require(draka.hasInvolvedQuest(Arrival) && draka.hasQuest(Ritual) && drekThar.hasInvolvedQuest(Ritual),
        "The original quest relations were lost");
    auto const& rock = draka.GetPosition();
    Position const distant(rock.GetPositionX() + 40.f, rock.GetPositionY(), rock.GetPositionZ());
    TravelToRock(horde, ridge, distant);
    draka.AI()->MoveInLineOfSight_Safe(&horde);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_INCOMPLETE, "Arrival gave credit from outside the site");
    Require(!horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Ritual), false) &&
        !horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(32983), false) &&
        !horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(33444), false), "A follow-up skipped the ritual prerequisite");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(Arrival);
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_NONE && !horde.canSeeOrDetect(&draka), "Arrival actors leaked after abandonment");

    TravelToRock(horde, frostwall, thrall.GetPosition());
    Accept(horde, thrall, Arrival);
    TravelToRock(horde, ridge, rock);
    LootPlayer alliance(KeepSession(ridge, "Alliance visitor"), ridge, 329791, rock);
    PrepareVisitor(alliance, RACE_HUMAN);
    alliance.SetLevel(100);
    Require(!alliance.canSeeOrDetect(&draka) && !alliance.canSeeOrDetect(&drekThar), "The Horde arrival actors were visible to Alliance");
    draka.AI()->MoveInLineOfSight_Safe(&alliance);
    Require(alliance.GetQuestStatus(Arrival) == QUEST_STATUS_NONE, "An unrelated visitor received arrival credit");
    alliance.GetSession()->SetPlayer(nullptr);

    Require(horde.canSeeOrDetect(&draka) && horde.canSeeOrDetect(&drekThar), "The original arrival pair was hidden");
    draka.AI()->MoveInLineOfSight_Safe(&horde);
    draka.AI()->MoveInLineOfSight_Safe(&horde);
    Require(horde.GetQuestStatus(Arrival) == QUEST_STATUS_COMPLETE && horde.GetQuestObjectiveData(Arrival, Draka) == 1,
        "Arrival did not credit the discovery exactly once");
    Reward(horde, draka, Arrival);
    Require(horde.GetQuestRewardStatus(Arrival), "Draka did not accept the completed travel quest");
    Accept(horde, draka, Ritual);
    Require(horde.GetQuestStatus(Ritual) == QUEST_STATUS_INCOMPLETE &&
        !horde.GetQuestObjectiveData(Ritual, 74359) && !horde.GetQuestObjectiveData(Ritual, 74360) &&
        !horde.GetQuestObjectiveData(Ritual, 74352), "The normal ritual offer did not retain the three objectives");
    horde.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Thrall offers the quest, Draka credits the visit once after reaccepting, and the ritual opens with no free credit\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckArrival, false);
}

#define main ClassWeaponOffersProbeMain
#include "ClassWeaponOffersNative.cpp"
#undef main

#include "LootPackets.h"

namespace
{
struct QuestRoute
{
    uint32 QuestId;
    uint32 OldPredecessor;
    uint32 Giver;
    uint64 Spawn;
    uint32 Item;
    uint32 Amount;
    uint32 FollowUp;
    uint32 Area;
};

constexpr QuestRoute PrerequisiteRoutes[] = {
    {7737, 7722, 14624, 178304, 18945, 100, 0, 0},
    {13662, 7722, 14624, 178304, 18945, 4, 0, 0},
    {24740, 24739, 9270, 177174, 11829, 9, 24690, 490},
    {25021, 27081, 38927, 108321, 52064, 6, 25025, 440}
};

std::map<uint32, std::vector<std::pair<uint32, uint32>>> GatherSpawns;

void LoadRoutes(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeRetiredQuestPrerequisites.inc"
    );
    Require(quests && quests->GetRowCount() == 9, "Current and retired native quest rows are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(27082);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Native quest addon requirements are missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        auto route = std::find_if(std::begin(PrerequisiteRoutes), std::end(PrerequisiteRoutes),
            [quest](QuestRoute const& candidate) { return candidate.QuestId == quest->Id; });
        if (route != std::end(PrerequisiteRoutes))
        {
            if (original)
                quest->PrevQuestID = route->OldPredecessor;
            else
                Require(!quest->PrevQuestID, "An active quest still depends on a retired introduction");
            auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=%u", quest->Id);
            Require(objectives && objectives->GetRowCount() == 1 && objectives->Fetch()[4].GetUInt32() == route->Item &&
                objectives->Fetch()[5].GetUInt32() == route->Amount, "The original item and amount are required");
            quest->LoadQuestObjective(objectives->Fetch());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        }
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
    } while (quests->NextRow());

    auto disabled = WorldDatabase.Query("SELECT COUNT(*) FROM disables WHERE sourceType=1 AND entry IN(7722,24739,27081)");
    Require(disabled && disabled->Fetch()[0].GetUInt32() == 3, "The original three retired quests must remain disabled");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(178304,177174,108321) "
        "OR guid IN(SELECT guid FROM (SELECT guid FROM legion_world.creature WHERE map=1 AND zoneId=490 AND id IN(6520,6521) ORDER BY guid LIMIT 35) AS ash) "
        "OR guid IN(SELECT guid FROM (SELECT guid FROM legion_world.creature WHERE map=1 AND zoneId=440 AND id IN(5645,5646,5647) ORDER BY guid LIMIT 40) AS blood)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(7737,13662,24740,24690,25021,25025)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(7737,13662,24740,25021)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(6520,6521,5645,5646,5647)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto spawns = WorldDatabase.Query("SELECT guid,id,zoneId FROM creature WHERE map=1 AND id IN(6520,6521,5645,5646,5647) ORDER BY guid");
    Require(spawns && spawns->GetRowCount() == 75, "The original ash and blood sources are missing");
    do
    {
        auto row = spawns->Fetch();
        GatherSpawns[row[2].GetUInt32()].emplace_back(row[0].GetUInt32(), row[1].GetUInt32());
    } while (spawns->NextRow());
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 5, "Native combat loot must load");
}

void CheckRoute(QuestRoute const& route, bool original)
{
    auto location = sObjectMgr->GetCreatureData(route.Spawn);
    Require(location && location->id == route.Giver, "Native questgiver must have its actual placement");
    Map map(location->mapid, 300, 0, DIFFICULTY_NONE);
    Position start(location->posX, location->posY, location->posZ, location->orientation);
    auto session = new WorldSession(0, "Quest prerequisites probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, 4022000 + route.QuestId, start);
    player.SetRace(route.QuestId == 25021 ? RACE_BLOODELF : RACE_HUMAN);
    player.setFactionForRace(player.getRace());
    player.SetLevel(50);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), route.Giver, route.Spawn));
    Require(giver && giver->hasQuest(route.QuestId) && giver->hasInvolvedQuest(route.QuestId), "Original offer and end actor must both load");
    Quest const* quest = sQuestDataStore->GetQuestTemplate(route.QuestId);
    auto faction = sFactionStore.LookupEntry(59);
    if (!route.Area)
    {
        player.GetReputationMgr().SetReputation(faction, 2999);
        Require(!player.CanTakeQuest(quest, false), "The original Friendly reputation gate must hold");
        if (route.QuestId == 7737)
        {
            player.GetReputationMgr().SetReputation(faction, 9000);
            Require(!player.CanTakeQuest(quest, false), "The repeatable version must stop at Honored");
        }
        player.GetReputationMgr().SetReputation(faction, 3000);
    }

    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = route.QuestId;
    accept.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    if (original)
    {
        Require(player.GetQuestStatus(route.QuestId) == QUEST_STATUS_NONE, "The original retired prerequisite should block a fresh eligible character");
        std::cout << "EXPECTED_BROKEN " << route.QuestId << " cannot be accepted because the original prerequisite " << route.OldPredecessor << " is retired\n";
        return;
    }

    Require(player.GetQuestStatus(route.QuestId) == QUEST_STATUS_INCOMPLETE, "A fresh qualified character could not accept the repaired offer");
    auto move = [&](Position const& destination)
    {
        map.LoadGrid(destination.GetPositionX(), destination.GetPositionY());
        map.PlayerRelocation(&player, destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(), destination.GetOrientation());
    };
    if (!route.Area)
    {
        ItemPosCountVec slots;
        Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, slots, route.Item, route.Amount) == EQUIP_ERR_OK &&
            player.StoreNewItem(slots, route.Item, true), "The native inventory must accept the prepared ordinary Dark Iron Residue");
    }
    else
    {
        for (auto [guid, entry] : GatherSpawns[route.Area])
        {
            if (player.GetItemCount(route.Item) == route.Amount)
                break;
            auto spawn = sObjectMgr->GetCreatureData(guid);
            move({spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
            Creature* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
            Require(actor && actor->IsAlive(), "The real ore or blood target must be alive at its original placement");
            player.DealDamage(actor, std::max(actor->GetHealth(), actor->GetHealth(&player)));
            Tick(player, 180);
            Require(!actor->IsAlive(), "The underlying target did not really die");
            player.SendLoot(actor->GetGUID(), LOOT_CORPSE);
            for (Loot* loot : {&actor->loot, &player.personalLoot[actor->GetGUID()]})
            {
                WorldPackets::Loot::LootResponse response;
                loot->BuildLootResponse(response, &player, ALL_PERMISSION);
                for (auto const& slot : response.Items)
                    if (slot.Loot.ItemID == route.Item)
                    {
                        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                        take.Loot.emplace_back(loot->GetGUID(), slot.LootListID);
                        session->HandleAutostoreLootItemOpcode(take);
                    }
            }
            session->DoLootRelease(actor->GetGUID());
        }
    }
    Require(player.GetQuestStatus(route.QuestId) == QUEST_STATUS_COMPLETE && player.GetItemCount(route.Item) == route.Amount,
        "The original item quantity did not complete the quest");
    move(start);
    int32 const reputation = player.GetReputationMgr().GetReputation(faction);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.QuestId;
    reward.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(!player.HasItemCount(route.Item, 1) &&
        (quest->IsRepeatable() ? player.GetQuestStatus(route.QuestId) == QUEST_STATUS_NONE : player.GetQuestRewardStatus(route.QuestId)),
        "The native quest turn-in did not consume the real inventory");
    if (!route.Area)
        Require(player.GetReputationMgr().GetReputation(faction) > reputation, "The original hand-in must award Thorium Brotherhood reputation");
    if (route.FollowUp)
    {
        auto next = sQuestDataStore->GetQuestTemplate(route.FollowUp);
        Require(giver->hasQuest(route.FollowUp) && player.GetNextQuest(giver->GetGUID(), quest) == next &&
            player.CanTakeQuest(next, false), "The correctly rewarded quest did not open its original follow-up");
    }
    std::cout << "PASS " << route.QuestId << " original offer, item turn-in and retained gate or follow-up\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native turn-in requires isolated character data");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeRetiredQuestPrerequisites.Baseline", false);
        LoadRoutes(original);
        for (auto const& route : PrerequisiteRoutes)
            CheckRoute(route, original);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

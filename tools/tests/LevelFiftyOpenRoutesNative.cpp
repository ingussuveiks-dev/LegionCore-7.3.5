#define main SharedQuestChestProbeMain
#include "SharedQuestChestNative.cpp"
#undef main

#include "BattlegroundAlteracValley.h"

namespace
{
void LoadOpenRoutes()
{
    auto quests = WorldDatabase.Query(
#include "NativeLevelFiftyOpenRoutes.inc"
    );
    Require(quests && quests->GetRowCount() == 13, "All original routes and their dependencies must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(28783);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "Original addon row is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->PrevQuestID)
            quest->prevQuests.push_back(quest->PrevQuestID);
        if (auto rows = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id))
            do
            {
                auto row = rows->Fetch();
                quest->LoadQuestObjective(row);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
            } while (rows->NextRow());
    } while (quests->NextRow());
    auto retired = WorldDatabase.Query("SELECT COUNT(*) FROM disables WHERE sourceType=1 AND entry IN(7221,7222,8275,9344)");
    Require(retired && retired->Fetch()[0].GetUInt32() == 4, "All four retired introductions must stay disabled");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(131050,130416,167037,11914,104779) "
        "UNION ALL SELECT c.* FROM legion_world.creature c JOIN (SELECT guid,ROW_NUMBER() OVER(PARTITION BY id ORDER BY guid) n FROM legion_world.creature "
        "WHERE (id IN(11740,11741) AND map=1 AND zoneId=1377) OR (id IN(7455,7456,50044) AND map=1 AND zoneId=618)) picks USING(guid) WHERE picks.n<=20");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(7141,7142,8280,8281,9345,10213,28638,28745,28782)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(7141,7142,8280,8281,9345,10213,28638,28745,28782)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(7455,7456,11740,11741,50044)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    auto& loot = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=18233";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original Hellfire Spineleaf loot must load");
    loot = original;
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() >= 5, "Native combat loot must load");
    sQuestDataStore->LoadGameObjectForQuests();
}

Creature* PlacedCreature(Map& map, ObjectGuid::LowType guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->mapid == map.GetId(), "Original creature placement is required");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), spawn->id, guid));
    Require(creature && creature->IsAlive(), "The original creature could not enter its grid");
    return creature;
}

struct RoutePlayer : LootPlayer
{
    RoutePlayer(Map& map, uint64 guid, Position const& position, Races race)
        : LootPlayer(new WorldSession(0, "Level fifty route probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}),
              map, guid, position)
    {
        SetRace(race);
        setFactionForRace(race);
        SetLevel(60);
        InitDisplayIds();
        SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        GetReputationMgr().LoadFromDB({});
    }

    void Accept(Creature& giver, uint32 quest)
    {
        ::Relocate(*this, giver);
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestGiverGUID = giver.GetGUID();
        accept.QuestID = quest;
        GetSession()->HandleQuestGiverAcceptQuest(accept);
    }

    void Reward(uint32 quest, Creature* giver = nullptr)
    {
        if (giver)
            ::Relocate(*this, *giver);
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = giver ? giver->GetGUID() : GetGUID();
        reward.QuestID = quest;
        GetSession()->HandleQuestGiverChooseReward(reward);
    }
};

void CheckAdmission(RoutePlayer& player, Creature& giver, uint32 quest, bool original)
{
    Require(giver.hasQuest(quest), "The original NPC must offer this quest");
    player.Accept(giver, quest);
    Require(player.GetQuestStatus(quest) == (original ? QUEST_STATUS_NONE : QUEST_STATUS_INCOMPLETE),
        "Quest admission disagreed with the current predecessor data");
    if (original)
        std::cout << "EXPECTED_BROKEN " << quest << " locked behind the retired introduction\n";
}

void KillTargets(RoutePlayer& player, uint32 quest, uint32 target, uint32 amount)
{
    auto const objective = sQuestDataStore->GetQuestTemplate(quest)->GetObjectives().front();
    Require(objective.ObjectID == target && objective.Amount == amount, "Original combat target or count changed");
    auto spawns = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=1 AND id=%u ORDER BY guid LIMIT %u", target, amount);
    Require(spawns && spawns->GetRowCount() == amount, "The original combat placements are required");
    uint32 count = 0;
    do
    {
        auto actor = PlacedCreature(*player.GetMap(), spawns->Fetch()[0].GetUInt32());
        Relocate(player, *actor);
        actor->LowerPlayerDamageReq(uint32(actor->GetMaxHealth()));
        actor->SetLootRecipient(&player);
        if (count == 0 && amount > 1)
        {
            LootPet pet(player, *player.GetMap());
            pet.setFaction(player.getFaction());
            pet.Kill(actor, false);
        }
        else
            player.Kill(actor, false);
        player.Kill(actor, false);
        Tick(player, 100);
        Require(!actor->IsAlive() && player.GetQuestObjectiveData(sQuestDataStore->GetQuestTemplate(quest), objective.StorageIndex) == ++count,
            "An original player or pet kill did not award one credit");
        Require(player.GetQuestStatus(quest) == (count == amount ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE),
            "Combat completion must wait for the full count");
    } while (spawns->NextRow());
}

void CheckSilithus(Races race, bool original)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto giver = PlacedCreature(map, 167037);
    RoutePlayer player(map, 4022820 + race, giver->GetPosition(), race);
    CheckAdmission(player, *giver, 8280, original);
    if (original)
        return;
    player.Accept(*giver, 8281);
    Require(player.GetQuestStatus(8281) == QUEST_STATUS_NONE, "Stepping Up Security must wait for the first reward");
    KillTargets(player, 8280, 11740, 15);
    player.Reward(8280, giver);
    Require(player.GetQuestRewardStatus(8280), "Windcaller Proudhorn did not reward the completed quest");
    player.Accept(*giver, 8281);
    Require(player.GetQuestStatus(8281) == QUEST_STATUS_INCOMPLETE, "The original follow-up did not open");
    KillTargets(player, 8281, 11741, 20);
    player.Reward(8281, giver);
    Require(player.GetQuestRewardStatus(8281), "Windcaller Proudhorn did not reward Stepping Up Security");
    std::cout << "PASS 8280 and 8281 native combat and turn-in, race " << int(race) << '\n';
}

void CheckSalve(bool original)
{
    Map map(530, 300, 0, DIFFICULTY_NONE);
    auto giver = PlacedCreature(map, 11914);
    RoutePlayer player(map, 4029345, giver->GetPosition(), RACE_ORC);
    CheckAdmission(player, *giver, 9345, original);
    if (original)
        return;
    auto spawns = WorldDatabase.Query("SELECT guid,id,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE id=181372 AND map=530 AND zoneId=3483 ORDER BY guid LIMIT 13");
    Require(spawns && spawns->GetRowCount() == 13, "The original Hellfire Spineleaf placements are required");
    auto gather = [&](Field* row)
    {
        PlacedObject node(map, row);
        Relocate(player, node);
        Require(node.ActivateToQuest(&player) && node.GetGOInfo()->GetLootId() == 18233 &&
            player.CastSpell(&node, OpenSpell(node.GetGOInfo()->GetLockId()), false) == SPELL_CAST_OK,
            "The original plant could not be opened");
        Tick(player, 6000);
        WorldPackets::Loot::LootResponse response;
        node.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        Require(player.GetLootGUID() == node.GetGUID() && response.Items.size() == 1 && response.Items.front().Loot.ItemID == 23205,
            "The native loot must present one Hellfire Spineleaf");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(node.loot.GetGUID(), response.Items.front().LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->DoLootRelease(node.GetGUID());
    };
    gather(spawns->Fetch());
    Require(player.GetItemCount(23205) == 1, "Exactly one Spineleaf must enter inventory");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(9345);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.HasItemCount(23205) && player.GetQuestStatus(9345) == QUEST_STATUS_NONE, "Abandonment retained quest supplies");
    CheckAdmission(player, *giver, 9345, false);
    while (spawns->NextRow())
        gather(spawns->Fetch());
    Require(player.GetItemCount(23205) == 12 && player.GetQuestStatus(9345) == QUEST_STATUS_COMPLETE, "Twelve plants must complete the quest");
    player.Reward(9345, giver);
    Require(player.GetQuestRewardStatus(9345) && !player.HasItemCount(23205) && giver->hasQuest(10213) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(10213), false), "Grelag did not consume the plants and open the next quest");
    std::cout << "PASS 9345 original gathering, abandonment, reward and Investigate the Crash handoff\n";
}

void CheckOwls(Races race)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto giver = PlacedCreature(map, 104779);
    RoutePlayer player(map, 4028638 + race, giver->GetPosition(), race);
    CheckAdmission(player, *giver, 28638, false);
    player.Reward(28638);
    Require(!player.GetQuestRewardStatus(28638), "An early remote turn-in must fail");
    for (auto [quest, entry] : {std::pair{28638u, 7455u}, std::pair{28745u, 7456u}})
    {
        Require(sQuestDataStore->GetQuestTemplate(quest)->HasFlag(QUEST_FLAGS_AUTOCOMPLETE), "The authored remote turn-in flag is missing");
        KillTargets(player, quest, entry, 15);
        Require(!player.IsWithinDistInMap(giver, INTERACTION_DISTANCE), "Remote turn-in must be exercised away from the NPC");
        WorldPackets::Quest::QuestGiverCompleteQuest complete{WorldPacket(CMSG_QUEST_GIVER_COMPLETE_QUEST)};
        complete.QuestGiverGUID = player.GetGUID();
        complete.QuestID = quest;
        complete.FromScript = true;
        player.GetSession()->HandleQuestgiverCompleteQuest(complete);
        player.Reward(quest);
        Require(player.GetQuestRewardStatus(quest), "The native remote reward did not record quest completion");
    }
    Require(player.GetQuestStatus(28782) == QUEST_STATUS_INCOMPLETE, "A Bird of Legend must be accepted after the second remote reward");
    KillTargets(player, 28782, 50044, 1);
    player.Reward(28782, giver);
    Require(player.GetQuestRewardStatus(28782), "Jeb Guthrie must reward the final quest at camp");
    std::cout << "PASS 28638, 28745 remote rewards and 28782 at Jeb Guthrie, race " << int(race) << '\n';
}

void ChangeMap(RoutePlayer& player, Map& map, Position const& position)
{
    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.Relocate(position);
    player.SetMap(&map);
    map.LoadGrid(position.GetPositionX(), position.GetPositionY());
    map.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(position.GetPositionX(), position.GetPositionY())));
    player.Unit::AddToWorld();
}

void CheckAlterac(bool original)
{
    Map foothills(0, 300, 0, DIFFICULTY_NONE);
    Map valley(30, 300, 0, DIFFICULTY_NONE);
    auto stonehewer = PlacedCreature(foothills, 131050);
    auto vogga = PlacedCreature(foothills, 130416);
    RoutePlayer alliance(foothills, 4027141, stonehewer->GetPosition(), RACE_HUMAN);
    RoutePlayer horde(foothills, 4027142, vogga->GetPosition(), RACE_ORC);
    RoutePlayer outsider(foothills, 4027143, stonehewer->GetPosition(), RACE_HUMAN);
    CheckAdmission(alliance, *stonehewer, 7141, original);
    CheckAdmission(horde, *vogga, 7142, original);
    if (original)
        return;
    Require(!alliance.CanTakeQuest(sQuestDataStore->GetQuestTemplate(7142), false) &&
        !horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(7141), false), "Original opposing faction gates must hold");
    CheckAdmission(outsider, *stonehewer, 7141, false);
    outsider.CastSpell(&outsider, SPELL_AV_QUEST_KILLED_BOSS, true);
    Require(outsider.GetQuestStatus(7141) == QUEST_STATUS_INCOMPLETE, "A self-cast outside Alterac Valley must not complete the quest");
    alliance.Reward(7141, stonehewer);
    Require(!alliance.GetQuestRewardStatus(7141), "Alterac credit must precede reward");
    Position start(722.43f, -10.9982f, 50.7046f, 0);
    ChangeMap(alliance, valley, start);
    ChangeMap(horde, valley, start);

    BattlegroundAlteracValley battleground;
    auto& players = const_cast<std::map<ObjectGuid, BattlegroundPlayer>&>(battleground.GetPlayers());
    players[alliance.GetGUID()].Team = ALLIANCE;
    players[horde.GetGUID()].Team = HORDE;
    battleground.CastSpellOnTeam(SPELL_AV_QUEST_KILLED_BOSS, ALLIANCE);
    battleground.CastSpellOnTeam(SPELL_AV_QUEST_KILLED_BOSS, ALLIANCE);
    Require(alliance.GetQuestStatus(7141) == QUEST_STATUS_COMPLETE && !alliance.GetQuestRewardStatus(7141) &&
        horde.GetQuestStatus(7142) == QUEST_STATUS_INCOMPLETE && outsider.GetQuestStatus(7141) == QUEST_STATUS_INCOMPLETE,
        "Alliance team credit must complete only the eligible log entry");
    battleground.CastSpellOnTeam(SPELL_AV_QUEST_KILLED_BOSS, HORDE);
    Require(horde.GetQuestStatus(7142) == QUEST_STATUS_COMPLETE && !horde.GetQuestRewardStatus(7142),
        "Horde team credit must complete its original log entry");
    players.clear();
    ChangeMap(alliance, foothills, stonehewer->GetPosition());
    ChangeMap(horde, foothills, vogga->GetPosition());
    alliance.Reward(7141, stonehewer);
    horde.Reward(7142, vogga);
    Require(alliance.GetQuestRewardStatus(7141) && horde.GetQuestRewardStatus(7142), "Both original receivers must accept the completed quests");
    std::cout << "PASS 7141 and 7142 admission, original winner-team cast, repeated cast and native turn-in\n";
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
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private collection fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}},{30,{}},{530,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}},{30,{}},{530,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadOpenRoutes();
        bool const original = sConfigMgr->GetBoolDefault("NativeLevelFiftyOpenRoutes.OriginalPrerequisites", false);
        CheckAlterac(original);
        CheckSilithus(RACE_HUMAN, original);
        CheckSilithus(RACE_ORC, original);
        CheckSalve(original);
        if (!original)
        {
            CheckOwls(RACE_HUMAN);
            CheckOwls(RACE_ORC);
        }
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}

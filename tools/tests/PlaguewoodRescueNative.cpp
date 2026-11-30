#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "GossipDef.h"
#include "LootPackets.h"
#include "MiscPackets.h"
#include "MovementPackets.h"
#include "PathGenerator.h"
#include "PlaguewoodRescue.h"
#include "QuestPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_eastern_plaguelands();

namespace
{
constexpr uint32 Missive = 27551;
constexpr uint32 Journey = 27527;
constexpr uint32 QuestId = PlaguewoodRescue::Quest;
constexpr uint32 Camera = PlaguewoodRescue::Camera;
constexpr uint32 Credit = PlaguewoodRescue::Credit;
constexpr uint32 Baroness = 45956;
constexpr uint32 Captive = 45955;
constexpr uint32 GidwinSpawn = 260810;
constexpr uint32 TarenarSpawn = 25190041;
constexpr uint32 ChapelFionaSpawn = 25190042;
Position const Entrance{2999.26f, -3465.67f, 154.395f, 1.4f};

void LoadRescueInputs()
{
    auto quests = WorldDatabase.Query(
#include "NativePlaguewoodRescue.inc"
    );
    Require(quests && quests->GetRowCount() == 5, "The original Plaguewood quests are required");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(27562);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery(
            "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
            "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,RequiredMaxRepFaction,RequiredMaxRepValue,"
            "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        if (addon)
        {
            quest->LoadQuestTemplateAddon(addon->Fetch());
            if (int32 previous = addon->Fetch()[4].GetInt32())
                quest->prevQuests.push_back(previous);
        }
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        if (objectives)
            do
            {
                Field* row = objectives->Fetch();
                quest->LoadQuestObjective(row);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
            } while (objectives->NextRow());
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(125444,25190041,25190042,126095,260810)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27525,27526,27527,27551)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27525,27526,27527,27551)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(45955,45956,45957)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE id IN (85609,85649,85650,85651,85652,85653,85655,85663,85680)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry=6300");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const ordinary = loot;
    loot += " WHERE Entry=45867";
    auto loaded = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = ordinary;
    Require(loaded, "The original guardian loot is required");
}

void Move(Player& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

Creature* Spawn(Map& map, uint32 entry, uint32 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->id == entry, "Missing original Plaguewood placement");
    map.LoadGrid(data->posX, data->posY);
    auto npc = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
    Require(npc && npc->IsAlive(), "The original Plaguewood actor did not load");
    return npc;
}

void Accept(Player& player, Object const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestID = quest;
    request.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
}

void Reward(Player& player, Creature& receiver, uint32 questId)
{
    WorldPackets::Quest::QuestGiverChooseReward request{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    request.QuestID = questId;
    request.QuestGiverGUID = receiver.GetGUID();
    auto quest = sQuestDataStore->GetQuestTemplate(questId);
    if (quest->m_rewChoiceItemsCount)
        request.ItemChoiceID = quest->RewardChoiceItemId[0];
    if (!request.ItemChoiceID)
        if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
            for (auto item : *choices)
                if (player.CanSelectQuestPackageItem(item))
                {
                    request.ItemChoiceID = item->ItemID;
                    break;
                }
    if (!request.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            request.ItemChoiceID = fallback->front()->ItemID;
    player.GetSession()->HandleQuestGiverChooseReward(request);
}

void Trigger(Player& player)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = PlaguewoodRescue::Trigger;
    packet.Entered = true;
    player.GetSession()->HandleAreaTrigger(packet);
}

Creature* Actor(Unit& summoner, uint32 entry)
{
    for (auto const& guid : *summoner.GetSummonList(entry))
        if (auto creature = summoner.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
            return creature;
    return nullptr;
}

void UpdateScene(LootPlayer& player, uint32 duration)
{
    Map& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (auto camera = Actor(player, Camera))
        {
            for (uint32 entry : {45955,45956,45957,45958,45959,45960,45978})
                if (auto actor = Actor(*camera, entry))
                    actor->Update(100);
            camera->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void ObtainMissive(LootPlayer& player, Creature& originalGuardian, Creature& tarenar)
{
    auto session = player.GetSession();
    auto missive = sObjectMgr->GetItemTemplate(61378);
    Require(missive && missive->GetStartQuestID() == Missive, "The original item 61378 has no native quest-start definition");
    for (unsigned attempt = 0; attempt < 20 && player.GetQuestStatus(Missive) == QUEST_STATUS_NONE &&
        !player.GetItemCount(61378); ++attempt)
    {
        Creature* guardian = originalGuardian.IsAlive() ? &originalGuardian :
            player.SummonCreature(originalGuardian.GetEntry(), originalGuardian.GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
        Require(guardian && guardian->IsAlive(), "The next guardian loot source could not load");
        Move(player, guardian->GetPosition());
        player.DealDamage(guardian, uint32(guardian->GetHealth()), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Tick(player, 1000);
        Require(!guardian->IsAlive(), "The loot source did not die from real damage");
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = guardian->GetGUID();
        session->HandleLootUnit(open);
        for (Loot* loot : {&guardian->loot, player.GetPersonalLoot(guardian->GetGUID())})
            if (loot)
            {
                WorldPackets::Loot::LootResponse response;
                loot->BuildLootResponse(response, &player, ALL_PERMISSION);
                for (auto const& item : response.Items)
                    if (item.Loot.ItemID == 61378)
                    {
                        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                        take.Loot.push_back({loot->GetGUID(), item.LootListID});
                        session->HandleAutostoreLootItemOpcode(take);
                    }
            }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = guardian->GetGUID();
        session->HandleLootRelease(close);
        if (guardian != &originalGuardian)
            guardian->DespawnOrUnsummon();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
    Require(player.GetQuestStatus(Missive) == QUEST_STATUS_COMPLETE && player.GetItemCount(61377) == 1 &&
        !player.GetItemCount(61378), "Native guardian loot did not start the quest and provide its turn-in item");
    Move(player, tarenar.GetPosition());
    Reward(player, tarenar, Missive);
    Require(player.GetQuestRewardStatus(Missive) && player.GetItemCount(61377) == 0,
        "Tarenar did not receive the actual Missive");
}

void PreparePlayer(LootPlayer& player, uint8 race)
{
    player.SetRace(race);
    player.setFactionForRace(race);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    player.SetLevel(39);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

void CompleteJourney(LootPlayer& player, Creature& gidwin, Creature& roadsideFiona, Creature& chapelFiona)
{
    Accept(player, gidwin, Journey);
    Require(player.GetQuestStatus(Journey) == QUEST_STATUS_COMPLETE && player.GetItemCount(61379) == 1,
        "Gidwin did not offer Journey's End with its original hearthstone");
    Move(player, roadsideFiona.GetPosition());
    player.PrepareQuestMenu(roadsideFiona.GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(Journey) &&
        player.GetQuestDialogStatus(&roadsideFiona) == QuestGiverStatus::None, "Roadside Fiona still advertises a Chapel reward");
    Reward(player, roadsideFiona, Journey);
    Require(!player.GetQuestRewardStatus(Journey), "The native reward packet could skip the Chapel");

    Tick(player, 6000);
    auto hearthstone = player.GetItemByEntry(61379);
    Require(hearthstone && player.GetUnitBeingMoved() == &player && !player.isInCombat(),
        "The original rider could not use the hearthstone on foot after combat");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = hearthstone->GetBagSlot();
    use.slot = hearthstone->GetSlot();
    use.itemGUID = hearthstone->GetGUID();
    use.Cast.SpellID = 85609;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, 85609, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 15000);
    auto destination = sSpellMgr->GetSpellTargetPosition(85609);
    std::cout << "Journey cast race=" << unsigned(player.getRace()) << " near=" << player.IsBeingTeleportedNear()
        << " hearthstone=" << player.GetItemCount(61379) << " combat=" << player.isInCombat() << '\n';
    Require(player.IsBeingTeleportedNear() && destination && destination->target_mapId == 0 &&
        player.GetTeleportDest().GetExactDist(destination->target_X, destination->target_Y, destination->target_Z) < 0.02f &&
        !player.GetQuestRewardStatus(Journey), "The original item did not cast its native Chapel teleport");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.IsBeingTeleported() && PlaguewoodRescue::IsAtChapel(player), "The native hearthstone arrival was not acknowledged");
    Reward(player, chapelFiona, Journey);
    Require(!player.GetQuestRewardStatus(Journey), "Arrival at the flight master granted a distant Fiona reward");

    PathGenerator path(&player);
    Require(path.CalculatePath(chapelFiona.GetPosition()) && (path.GetPathType() & PATHFIND_NORMAL) &&
        !(path.GetPathType() & PATHFIND_NOT_USING_PATH), "No native ground path reached the Chapel's Fiona");
    for (auto const& point : path.GetPath())
        Move(player, {point.x, point.y, point.z});
    player.PrepareQuestMenu(chapelFiona.GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(Journey), "The Chapel quest menu omitted Journey's End");
    Reward(player, chapelFiona, Journey);
    Require(player.GetQuestRewardStatus(Journey) && !player.GetItemCount(61379), "Chapel Fiona did not close the native Journey's End");
    std::cout << "PASS native hearthstone, Chapel arrival, actual navmesh path and Fiona reward for " << unsigned(player.getRace()) << '\n';
}

void CheckRescue()
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto session = [](char const* name)
    {
        return new WorldSession(0, name, {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    };
    LootPlayer first(session("Plaguewood Alliance"), map, 2752601, Entrance);
    LootPlayer second(session("Plaguewood Horde"), map, 2752602, Entrance);
    PreparePlayer(first, RACE_HUMAN);
    PreparePlayer(second, RACE_ORC);
    auto guardian = Spawn(map, 45867, 126095);
    auto tarenar = Spawn(map, 45729, TarenarSpawn);
    auto gidwin = Spawn(map, 45730, GidwinSpawn);
    auto roadsideFiona = Spawn(map, 45417, 125444);
    auto chapelFiona = Spawn(map, 45417, ChapelFionaSpawn);
    Require(chapelFiona->GetAreaId() == PlaguewoodRescue::Chapel && chapelFiona->hasInvolvedQuest(Journey) &&
        std::abs(chapelFiona->GetHeight(chapelFiona->GetPositionX(), chapelFiona->GetPositionY(),
            chapelFiona->GetPositionZ() + 1.0f, true, 6.0f) - chapelFiona->GetPositionZ()) < 0.1f,
        "Fiona is missing from the original Chapel POI or floats above the floor");
    Require(!first.canSeeOrDetect(gidwin) && !second.canSeeOrDetect(gidwin), "The resolved Gidwin is visible before the rescue");
    Trigger(first);
    UpdateScene(first, 500);
    Require(!Actor(first, Camera), "An unaccepted door trigger published a scenic camera");
    Move(first, tarenar->GetPosition());
    Accept(first, *tarenar, QuestId);
    Require(first.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The Missive requirement was bypassed");
    ObtainMissive(first, *guardian, *tarenar);
    ObtainMissive(second, *guardian, *tarenar);

    for (LootPlayer* player : {&first, &second})
    {
        Accept(*player, *tarenar, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Tarenar did not offer the native rescue");
        Trigger(*player);
        Require(!Actor(*player, Camera), "A trigger packet away from the door published a camera");
        Move(*player, Entrance);
        Tick(*player, 6000);
        Require(PlaguewoodRescue::CanEnter(player), "The native box or player state rejected the verified doorstep");
        Trigger(*player);
        Trigger(*player);
        UpdateScene(*player, 1000);
        auto camera = Actor(*player, Camera);
        Require(camera && camera->HasQuestObjectScope() && camera->GetVehicleKit(), "The original trigger did not publish its scoped camera vehicle");
        Require(camera->GetVehicleKit()->GetPassenger(0) == player, "The original camera spell did not board its owner");
        Require(player->GetSummonList(Camera)->size() == 1, "The repeated native area trigger published a duplicate camera");
        Require(Actor(*camera, Captive) && Actor(*camera, Baroness) && player->GetQuestObjectiveData(QuestId, Credit) == 0,
            "The captured actor pair did not appear or the entry awarded early credit");
    }

    auto firstCamera = Actor(first, Camera);
    auto secondCamera = Actor(second, Camera);
    Require(firstCamera != secondCamera && !second.canSeeOrDetect(Actor(*firstCamera, Baroness)) &&
        !first.canSeeOrDetect(Actor(*secondCamera, Captive)), "Parallel scenes leaked private actors");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = second.FindQuestSlot(QuestId);
    second.GetSession()->HandleQuestLogRemoveQuest(abandon);
    UpdateScene(second, 500);
    Require(!Actor(second, Camera) && !second.GetVehicle() && second.GetUnitBeingMoved() == &second &&
        second.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && Actor(first, Camera) == firstCamera,
        "Abandon leaked the camera, mover or another player's scene");

    for (unsigned elapsed = 5000; elapsed <= 90000 && first.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; elapsed += 5000)
    {
        UpdateScene(first, 5000);
        if (auto camera = Actor(first, Camera))
        {
            std::cout << "Rescue timeline " << elapsed;
            for (uint32 entry : {45956u, 45957u})
                if (auto actor = Actor(*camera, entry))
                    std::cout << " actor=" << entry << " position=" << actor->GetPositionX() << ',' << actor->GetPositionY()
                        << ',' << actor->GetPositionZ() << " health=" << actor->GetHealth()
                        << " victim=" << (actor->getVictim() ? actor->getVictim()->GetEntry() : 0);
            std::cout << '\n';
        }
    }
    Require(first.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        first.GetQuestObjectiveData(QuestId, Credit) == 1 && !first.GetVehicle() && first.GetUnitBeingMoved() == &first,
        "Native caravan combat did not free Gidwin exactly once and restore the mover");
    Require(first.canSeeOrDetect(gidwin) && !second.canSeeOrDetect(gidwin), "Resolved Gidwin visibility escaped its owner");
    Reward(first, *gidwin, QuestId);
    Require(first.GetQuestRewardStatus(QuestId), "Alliance native reward failed");
    CompleteJourney(first, *gidwin, *roadsideFiona, *chapelFiona);

    Move(second, tarenar->GetPosition());
    Accept(second, *tarenar, QuestId);
    Move(second, Entrance);
    Trigger(second);
    UpdateScene(second, 7500);
    Creature* baroness = nullptr;
    for (unsigned attempt = 0; attempt < 150 && (!baroness || !baroness->getVictim()); ++attempt)
    {
        UpdateScene(second, 100);
        auto camera = Actor(second, Camera);
        baroness = camera ? Actor(*camera, Baroness) : nullptr;
    }
    Require(baroness && baroness->IsAlive() && baroness->getVictim(), "The retry did not begin its real combat");
    {
        LootPet pet(second, map);
        pet.setFaction(second.getFaction());
        pet.Kill(baroness, false);
    }
    UpdateScene(second, 3500);
    Require(second.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && second.GetQuestObjectiveData(QuestId, Credit) == 1 &&
        !Actor(second, Camera) && !second.GetVehicle(), "The actual pet final blow did not release its owner after reaccepting");
    Reward(second, *gidwin, QuestId);
    Require(second.GetQuestRewardStatus(QuestId), "Horde native reward failed");
    CompleteJourney(second, *gidwin, *roadsideFiona, *chapelFiona);
    Require(!Actor(second, Camera), "A completed owner retained a camera");
    Move(first, Entrance);
    Trigger(first);
    UpdateScene(first, 500);
    Require(!Actor(first, Camera), "A rewarded owner could restart the rescue");

    // A logout before the final save must restore the actual entrance position.
    LootPlayer loggingOut(session("Plaguewood Logout"), map, 2752603, Entrance);
    PreparePlayer(loggingOut, RACE_HUMAN);
    ObtainMissive(loggingOut, *guardian, *tarenar);
    Accept(loggingOut, *tarenar, QuestId);
    Move(loggingOut, Entrance);
    Tick(loggingOut, 6000);
    Trigger(loggingOut);
    UpdateScene(loggingOut, 1000);
    Require(loggingOut.GetVehicleCreatureBase() && Actor(loggingOut, Camera), "The logout test did not board the camera");
    sScriptMgr->OnPlayerBeforeLogout(&loggingOut);
    UpdateScene(loggingOut, 1000);
    std::cout << "Logout camera=" << bool(Actor(loggingOut, Camera)) << " seat=" << bool(loggingOut.GetVehicle())
        << " entrance distance=" << loggingOut.GetExactDist(&Entrance) << " own mover=" << (loggingOut.GetUnitBeingMoved() == &loggingOut)
        << " credit=" << loggingOut.GetQuestObjectiveData(QuestId, Credit) << '\n';
    Require(!Actor(loggingOut, Camera) && !loggingOut.GetVehicle() && loggingOut.GetExactDist(&Entrance) < 0.1f &&
        loggingOut.GetUnitBeingMoved() == &loggingOut && loggingOut.GetQuestObjectiveData(QuestId, Credit) == 0,
        "Logout retained the scene, moved the save position or awarded credit");
    std::cout << "PASS native Missive loot, parallel private scenes, caravan and pet final blows, abandon/retry, logout and full Journey's End\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_eastern_plaguelands();
        sScriptMgr->SwapScriptContext(true);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Plaguewood fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<Creature>::SetSize(ChapelFionaSpawn + 1);
        GameTime::UpdateGameTimers();
        LoadRescueInputs();
        CheckRescue();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}

#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObject.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "MarleyFlight.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "PathGenerator.h"
#include "QuestPackets.h"
#include "ScriptMgr.h"

void AddSC_the_barrens();

namespace
{
namespace Marley = MarleyFlight;
constexpr uint32 Keg = 202567;
constexpr uint32 Mug = 52491;
constexpr uint32 General = 39118;

void LoadBarrensQuests(char const* query, uint64 expected, uint32 maxQuestId = 45088)
{
    auto quests = WorldDatabase.Query(query);
    Require(quests && quests->GetRowCount() == expected, "The original Barrens quest templates are incomplete");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(maxQuestId + 1); // The shared native player initializes its 44746 task slot.
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        Require(quest->Id < indexed.size(), "The native fixture omitted a quest index");
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto previous = WorldDatabase.PQuery("SELECT PrevQuestID FROM quest_template_addon WHERE ID=%u", quest->Id);
        if (previous && previous->Fetch()[0].GetInt32())
            quest->prevQuests.push_back(previous->Fetch()[0].GetInt32());
        auto objectives = WorldDatabase.PQuery(
            "SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", quest->Id);
        if (objectives)
            do
            {
                Field* row = objectives->Fetch();
                quest->LoadQuestObjective(row);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER || row[2].GetUInt8() == QUEST_OBJECTIVE_GAMEOBJECT)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
                if (row[2].GetUInt8() == QUEST_OBJECTIVE_ITEM)
                    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
            } while (objectives->NextRow());
    } while (quests->NextRow());
}

void LoadMarleyInputs()
{
    auto raidBomb = WorldDatabase.Query("SELECT ScriptName FROM creature_template WHERE entry=39189");
    Require(raidBomb && raidBomb->Fetch()[0].GetString() == "npc_spirit_bomb", "The Lich King's original Spirit Bomb script was lost");
    LoadBarrensQuests(
#include "NativeMarleyFlight.inc"
        , 5);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(91087,90870)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=202567");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25106,25108,25120,25151,25175)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25106,25108,25120,25151,25175)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=39179");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=39179");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry=25120");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    auto largestGameObject = WorldDatabase.Query("SELECT MAX(guid) FROM gameobject");
    Require(bool(largestGameObject), "The Marley gameobject GUID range is missing");
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, largestGameObject->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    auto& table = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = table;
    table += " WHERE Entry=202567";
    auto const loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    table = original;
    Require(loaded == 1, "The real Barkerstout mug loot table is missing");
}

Creature* Spawn(Map& map, uint32 entry, uint64 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->id == entry, "The original Twinbraid actor is missing");
    map.LoadGrid(data->posX, data->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, entry, guid));
    Require(actor && actor->IsAlive(), "The original Twinbraid actor did not load");
    return actor;
}

void Move(Player& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

Creature* Owned(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto actor = player.GetMap()->GetCreature(guid); actor && !actor->IsDespawn())
            return actor;
    return nullptr;
}

void Advance(LootPlayer& player, uint32 duration)
{
    Map& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (player.NeedPhaseRecalculate)
            player.GetPhaseMgr().Recalculate();
        if (player.NeedPhaseUpdate)
            player.GetPhaseMgr().Update();
        sScriptMgr->OnUpdate(&player, 100);
        if (auto controller = Owned(player, Marley::Controller))
        {
            std::list<Creature*> planes;
            controller->GetCreatureListWithEntryInGrid(planes, Marley::Plane, 400.0f);
            for (auto plane : planes)
            {
                if (plane->GetQuestObjectScope().lock() != controller->GetQuestObjectScope().lock())
                    continue;
                std::list<Creature*> pilots;
                plane->GetCreatureListWithEntryInGrid(pilots, Marley::Pilot, 65.0f);
                for (auto pilot : pilots)
                    if (pilot->GetQuestObjectScope().lock() == plane->GetQuestObjectScope().lock())
                        pilot->Update(100);
                plane->Update(100);
            }
            controller->Update(100);
        }
        if (auto wounded = Owned(player, Marley::Wounded))
            wounded->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Accept(Player& player, WorldObject const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    packet.QuestID = quest;
    packet.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(packet);
}

void Reward(Player& player, WorldObject const& giver, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward packet{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    packet.QuestID = quest;
    packet.QuestGiverGUID = giver.GetGUID();
    auto info = sQuestDataStore->GetQuestTemplate(quest);
    if (info->m_rewChoiceItemsCount)
        packet.ItemChoiceID = info->RewardChoiceItemId[0];
    else if (auto choices = sDB2Manager.GetQuestPackageItems(info->PackageID))
        for (auto choice : *choices)
            if (player.CanSelectQuestPackageItem(choice))
            {
                packet.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!packet.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(info->PackageID); fallback && !fallback->empty())
            packet.ItemChoiceID = fallback->front()->ItemID;
    player.GetSession()->HandleQuestGiverChooseReward(packet);
}

bool Speak(Player& player, Creature const& marley)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = marley.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return !menu.GetMenuItems().empty();
}

void Launch(Player& player, Creature const& marley)
{
    Require(Speak(player, marley), "The original Marley did not offer to take off");
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    packet.GossipUnit = marley.GetGUID();
    packet.GossipID = menu.GetMenuId();
    packet.GossipIndex = menu.GetMenuItems().begin()->first;
    player.GetSession()->HandleGossipSelectOption(packet);
}

bool TakeMug(LootPlayer& player, GameObject& keg)
{
    auto lock = sLockStore.LookupEntry(keg.GetGOInfo()->GetLockId());
    Require(lock, "The real Barkerstout keg has no native opening lock");
    bool tinkering = false;
    for (uint8 index = 0; index < MAX_LOCK_CASE; ++index)
        if (lock->Type[index] == LOCK_KEY_SKILL && lock->Index[index] == LOCKTYPE_OPEN_TINKERING)
            tinkering = true;
    Require(tinkering, "The Barkerstout lock no longer supports native tinkering");
    Require(player.CastSpell(&keg, 6477, false) == SPELL_CAST_OK, "The ordinary tinkering cast failed");
    Advance(player, 6000);
    Require(player.GetLootGUID() == keg.GetGUID(), "The original keg did not open its loot");
    WorldPackets::Loot::LootResponse response;
    keg.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == Mug)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({keg.loot.GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            return player.HasItemCount(Mug, 1, false);
        }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = keg.GetGUID();
    player.GetSession()->HandleLootRelease(release);
    return false;
}

void CheckMarley()
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Marley flight probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2512001, Marley::Start);
    player.GetMotionMaster()->Initialize();
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(32);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto marley = Spawn(map, Marley::Marley, Marley::MarleySpawn);
    Move(player, marley->GetPosition());
    Accept(player, *marley, Marley::Quest);
    Require(player.GetQuestStatus(Marley::Quest) == QUEST_STATUS_NONE, "Marley offered his flight with both digsite assignments missing");
    auto& prerequisites = const_cast<RewardedQuestSet&>(player.getRewardedQuests());
    prerequisites.insert(25106);
    Accept(player, *marley, Marley::Quest);
    Require(player.GetQuestStatus(Marley::Quest) == QUEST_STATUS_NONE, "Marley offered his flight with only one assignment rewarded");
    prerequisites.insert(25108);
    Accept(player, *marley, Marley::Quest);
    Require(player.GetQuestStatus(Marley::Quest) == QUEST_STATUS_INCOMPLETE, "Marley did not accept his two rewarded prerequisites");
    player.CastSpell(&player, Marley::CreditSpell, true);
    Require(!player.GetQuestObjectiveData(Marley::Quest, Marley::Tracker), "The unboarded player could award the flight tracker");

    Launch(player, *marley);
    Advance(player, 1000);
    auto controller = Owned(player, Marley::Controller);
    auto candidate = controller ? controller->FindNearestCreature(Marley::Plane, 60.0f) : nullptr;
    auto seats = candidate ? candidate->GetVehicleKit() : nullptr;
    std::cout << "Marley launch controller=" << bool(controller) << " plane=" << bool(candidate) <<
        " pilot=" << (seats && seats->GetPassenger(0) ? seats->GetPassenger(0)->GetEntry() : 0) <<
        " base=" << (player.GetVehicleBase() ? player.GetVehicleBase()->GetEntry() : 0) << '\n';
    Advance(player, 5500);
    auto plane = player.GetVehicleBase();
    std::cout << "Marley first route mover=" << player.GetUnitBeingMoved()->GetEntry() << " base=" <<
        (plane ? plane->GetEntry() : 0) << " pos=" << player.GetPosition().ToString() << '\n';
    Require(plane && Marley::Passenger(plane) == &player && !plane->movespline->Finalized() && player.GetUnitBeingMoved() == &player &&
        plane->GetExactDist(&Marley::Start) > 10.0f, "The owned plane did not fly with its pilot in seat zero and the player behind");
    Require(!player.GetQuestObjectiveData(Marley::Quest, Marley::Tracker), "The unfinished flight awarded landing credit");
    sScriptMgr->OnPlayerBeforeLogout(&player);
    Require(!player.GetVehicle() && player.GetExactDist(&Marley::Start) < 0.1f, "Mid-flight logout would save the player in the air");
    Advance(player, 2500);
    Require(!Owned(player, Marley::Controller) && !Owned(player, Marley::Wounded), "A logged-out flight actor survived its attempt");

    Launch(player, *marley);
    Advance(player, 8500);
    Require(player.GetVehicleBase() && Marley::Passenger(player.GetVehicleBase()) == &player, "Flight retry lost its original seats");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Marley::Quest);
    session->HandleQuestLogRemoveQuest(abandon);
    Advance(player, 20000);
    Require(!player.GetVehicle() && player.GetQuestStatus(Marley::Quest) == QUEST_STATUS_NONE &&
        !Owned(player, Marley::Controller) && !Owned(player, Marley::Wounded), "Abandon leaked a private flight or granted credit");
    Move(player, marley->GetPosition());
    Accept(player, *marley, Marley::Quest);
    Launch(player, *marley);
    Advance(player, 75000);
    Require(!player.GetVehicle() && player.GetExactDist(&Marley::Landing) < 2.0f &&
        player.GetQuestStatus(Marley::Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Marley::Quest, Marley::Tracker) == 1,
        "The actual spline arrival did not complete the flight at Bael'dun Keep");
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    Advance(player, 1000);
    auto wounded = Owned(player, Marley::Wounded);
    Require(wounded && wounded->IsInPersonnalVisibilityList(player.GetGUID()), "The actual arrival did not publish its owned wounded Marley");
    Require((player.GetPhaseMask() & 2) && player.GetPhases().count(170) && wounded->InSamePhase(&player),
        "The active burning-keep phase hid the actual wounded Marley from his owner");
    Require(player.GetSummonList(Marley::Wounded)->size() == 1, "The same arrival summoned more than one owned wounded Marley");
    Require(wounded->getStandState() == UNIT_STAND_STATE_SIT, "Wounded Marley did not use his pre-reward pose");
    Require(player.HasAura(Marley::BurningKeep), "The actual arrival did not apply the keep phase");
    auto otherSession = new WorldSession(0, "Marley second owner probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    otherSession->SetMap(&map);
    {
        LootPlayer other(otherSession, map, 2512002, Marley::Landing);
        other.SetRace(RACE_HUMAN);
        other.setFactionForRace(RACE_HUMAN);
        const_cast<RewardedQuestSet&>(other.getRewardedQuests()).insert(Marley::Quest);
        other.UpdateZone(zone, area);
        Advance(other, 1000);
        Require(Marley::CanSeeWounded(other) && wounded->InSamePhase(&other) &&
            !other.GetNPCIfCanInteractWith(wounded->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
            "An eligible neighboring player can interact with another player's private wounded Marley");
        auto ownWounded = Owned(other, Marley::Wounded);
        Require(ownWounded && ownWounded != wounded && other.GetNPCIfCanInteractWith(ownWounded->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER),
            "The second player did not recover their own phase-compatible Marley");
        ownWounded->DespawnOrUnsummon();
        map.RemoveAllObjectsInRemoveList();
    }
    Reward(player, *wounded, Marley::Quest);
    Require(player.GetQuestRewardStatus(Marley::Quest), "The actual wounded Marley did not accept the completed flight");
    Accept(player, *wounded, Marley::NeedsAle);
    Require(player.GetQuestStatus(Marley::NeedsAle) == QUEST_STATUS_INCOMPLETE, "Wounded Marley did not offer He Needs Ale");

    bool gotMug = false;
    for (uint64 guid : {25190043u, 25190044u})
    {
        auto data = sObjectMgr->GetGOData(guid);
        Require(data && data->id == Keg, "A native Barkerstout keg placement was not loaded");
        map.LoadGrid(data->posX, data->posY);
        auto keg = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Keg, guid));
        Require(keg && keg->GetGoType() == GAMEOBJECT_TYPE_CHEST, "The Barkerstout keg did not enter the real interior");
        Move(player, Marley::Landing);
        PathGenerator path(&player);
        Require(path.CalculatePath(keg->GetPositionX(), keg->GetPositionY(), keg->GetPositionZ(), false) &&
            (path.GetPathType() & PATHFIND_NORMAL), "The interior keg has no navigable path from the crash site");
        if (!gotMug)
        {
            Move(player, keg->GetPosition());
            player.RemoveAurasDueToSpell(Marley::BurningKeep, player.GetGUID());
            Advance(player, 1000);
            Require(player.HasAura(Marley::BurningKeep) && keg->InSamePhase(&player),
                "A player returning inside the keep cannot recover the proper mug phase");
            for (uint8 tick = 0; tick < 30 && keg->getLootState() == GO_NOT_READY; ++tick)
                keg->Update(1000);
            Require(keg->getLootState() == GO_READY, "The loaded Barkerstout keg did not become ready through its world update");
            gotMug = TakeMug(player, *keg);
        }
    }
    Require(gotMug && player.GetQuestStatus(Marley::NeedsAle) == QUEST_STATUS_COMPLETE, "The native keg did not yield a real mug and complete He Needs Ale");
    Move(player, Marley::Landing);
    Advance(player, 1000);
    wounded = Owned(player, Marley::Wounded);
    Require(wounded, "Wounded Marley did not recover when the player returned from the keep");
    Reward(player, *wounded, Marley::NeedsAle);
    Advance(player, 1000);
    Require(player.GetQuestRewardStatus(Marley::NeedsAle) && !player.HasItemCount(Mug, 1, false) &&
        wounded->getStandState() == UNIT_STAND_STATE_DEAD, "Marley's real mug turn-in lost his final state");
    Accept(player, *wounded, Marley::BadNews);
    auto general = Spawn(map, General, 90870);
    Move(player, general->GetPosition());
    Advance(player, 1000);
    Require(!player.HasAura(Marley::BurningKeep) && player.InSamePhase(general), "Leaving the keep retained the burning phase at Twinbraid's Patrol");
    Reward(player, *general, Marley::BadNews);
    Require(player.GetQuestRewardStatus(Marley::BadNews), "General Twinbraid did not accept the actual Bad News handoff");
    std::cout << "PASS Marley prerequisites, real pilot and flight, logout, abandonment, crash, native loot and both follow-ups\n";
}
}

int RunBarrensNativeProbe(int argc, char** argv, void (*check)(), bool registerBarrensScripts = true)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool fixturePoolsConfigured = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        if (registerBarrensScripts)
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_the_barrens();
            sScriptMgr->SwapScriptContext(true);
        }
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Marley fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        fixturePoolsConfigured = true;
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<Creature>::SetSize(150000);
        GameTime::UpdateGameTimers();
        check();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (fixturePoolsConfigured)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
    }
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}

#ifndef MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, []
    {
        LoadMarleyInputs();
        CheckMarley();
    });
}
#endif

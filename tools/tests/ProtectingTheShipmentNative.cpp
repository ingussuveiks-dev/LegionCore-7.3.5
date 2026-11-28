#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_loch_modan();

namespace
{
constexpr uint32 Shipment = 309;
constexpr uint32 HuldarSpawn = 96065;
constexpr uint32 Miran = 1379;
constexpr uint32 MiranSpawn = 96066;
constexpr uint32 Saean = 1380;
constexpr uint32 Ambusher = 1981;

struct Defender : Creature
{
    Defender() : Creature(false) { }
    ~Defender()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

Quest const* LoadShipment()
{
    auto rows = WorldDatabase.Query(
#include "NativeProtectingTheShipment.inc"
    );
    Require(rows && rows->GetRowCount() == 3, "Missing the shipment or arrival quest templates");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto* quest = new Quest(rows->Fetch());
        quests[quest->GetQuestId()] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->GetQuestId(), quest);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
    } while (rows->NextRow());

    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN (273,13639)");
    Require(objective && objective->GetRowCount() == 2, "The related arrival objectives changed");
    do
        quests[objective->Fetch()[1].GetUInt32()]->LoadQuestObjective(objective->Fetch());
    while (objective->NextRow());
    auto shipment = WorldDatabase.Query("SELECT SpecialFlags,PrevQuestID,NextQuestID FROM quest_template_addon WHERE ID=309");
    Require(shipment && shipment->Fetch()[0].GetUInt32() == 2 && shipment->Fetch()[1].GetUInt32() == 454 &&
        shipment->Fetch()[2].GetUInt32() == 13650, "The native event flag or surrounding quest chain changed");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(96065,96066)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(2057,1981)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(2057,1981)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto events = sSmartScriptMgr->GetScript(2057, SMART_SCRIPT_TYPE_CREATURE);
    Require(events.size() == 2 && events[0].action.quest.quest == 273 && events[1].action.quest.quest == 13639,
        "Huldar did not retain both native arrival scripts");
    return quests[Shipment];
}

std::vector<Creature*> LivingAttackers(Creature& defender, uint32 entry)
{
    std::list<Creature*> nearby;
    defender.GetCreatureListWithEntryInGrid(nearby, entry, 60.0f);
    std::vector<Creature*> attackers;
    for (Creature* creature : nearby)
        if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == defender.GetGUID() &&
            !summon->IsDespawn() && summon->IsAlive())
            attackers.push_back(summon);
    return attackers;
}

void CheckShipment(Quest const* quest)
{
    auto spawn = sObjectMgr->GetCreatureData(HuldarSpawn);
    Require(spawn, "Missing Huldar's original placement");
    sObjectMgr->RemoveCreatureFromGrid(HuldarSpawn, spawn);
    Map map(0, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    Defender huldar;
    Require(huldar.LoadCreatureFromDB(HuldarSpawn, &map, true) && huldar.AI(), "Could not load Huldar");
    Creature* miran = huldar.FindNearestCreature(Miran, INTERACTION_DISTANCE);
    Require(miran && miran->GetDBTableGUIDLow() == MiranSpawn && miran->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
        "Missing original Miran questgiver");
    auto const session = [] { return new WorldSession(0, "Shipment native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = huldar.GetNearPosition(2.0f, 0.0f);
    LootPlayer owner(session(), map, 30901, start), member(session(), map, 30902, start),
        bystander(session(), map, 30903, start), distant(session(), map, 30904, start);
    for (auto* player : {&owner, &member, &bystander, &distant})
    {
        player->SetLevel(14);
        player->InitDisplayIds();
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1001, 0);
    for (auto* player : {&owner, &member, &distant})
    {
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        player->SetGroup(&party, 0);
    }
    sGroupMgr->AddGroup(&party);
    map.PlayerRelocation(&distant, start.GetPositionX(), start.GetPositionY() + 100.0f, start.GetPositionZ(), 0.0f);

    auto* ai = huldar.AI();
    auto const advance = [ai](uint32 delay) { ai->UpdateAI(delay); };
    auto const begin = [&]
    {
        ai->sQuestAccept(&owner, quest);
        advance(5000);
        advance(5000);
        auto first = LivingAttackers(huldar, Ambusher);
        Require(first.size() == 2 && LivingAttackers(huldar, Saean).empty(), "Wrong opening wave");
        return first;
    };
    auto const incomplete = [&](Player& player)
    {
        return player.GetQuestStatus(Shipment) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false);
    };

    ai->MoveInLineOfSight_Safe(&owner);
    advance(10000);
    Require(LivingAttackers(huldar, Ambusher).empty(), "An unaccepted quest began the ambush");
    for (auto* player : {&owner, &member, &bystander, &distant})
    {
        player->AddQuestAndCheckCompletion(quest, nullptr);
        Require(incomplete(*player), "The event quest was complete before defense");
    }

    auto first = begin();
    auto miranActors = LivingAttackers(huldar, Miran);
    Require(miranActors.size() == 1, "The legitimate acceptance did not publish the departing Miran");
    Creature* departing = miranActors.front();
    Require(owner.canSeeOrDetect(departing) && member.canSeeOrDetect(departing) && !bystander.canSeeOrDetect(departing) &&
        !owner.canSeeOrDetect(miran) && !member.canSeeOrDetect(miran) && bystander.canSeeOrDetect(miran) &&
        bystander.GetNPCIfCanInteractWith(miran->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == miran &&
        !departing->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
        "Departure did not preserve the shared giver or exact viewer list");

    member.RemoveActiveQuest(Shipment);
    advance(1);
    Require(!member.canSeeOrDetect(departing) && member.canSeeOrDetect(miran) && owner.canSeeOrDetect(departing),
        "A group member canceling the quest did not restore their Miran");
    member.AddQuestAndCheckCompletion(quest, nullptr);

    ObjectGuid const departureGuid = departing->GetGUID();
    float distanceRun = 0.0f;
    for (uint32 time = 0; time < 15000; time += 100)
    {
        Creature* actor = map.GetCreature(departureGuid);
        if (!actor)
            break;
        actor->Update(100);
        map.MoveAllCreaturesInMoveList();
        distanceRun = std::max(distanceRun, actor->GetExactDist2d(miran));
        advance(100);
        map.RemoveAllObjectsInRemoveList();
    }
    Require(distanceRun > 35.0f && LivingAttackers(huldar, Miran).empty() &&
        !owner.canSeeOrDetect(miran) && bystander.canSeeOrDetect(miran),
        "Miran did not run along the route or the original returned early");

    ai->SummonedCreatureDies(first[0], &owner);
    ai->EnterEvadeMode();
    advance(35000);
    Require(LivingAttackers(huldar, Ambusher).size() == 2 && LivingAttackers(huldar, Saean).empty() && incomplete(owner),
        "Evade or an alive actor advanced the wave");
    first[0]->ToTempSummon()->UnSummon();
    map.RemoveAllObjectsInRemoveList();
    Require(LivingAttackers(huldar, Ambusher).empty() && incomplete(owner),
        "Lost attacker did not abort the attempt");
    Require(owner.canSeeOrDetect(miran), "Canceled combat kept the original questgiver hidden");
    huldar.CombatStop(true);

    first = begin();
    miranActors = LivingAttackers(huldar, Miran);
    Require(miranActors.size() == 1, "Retry failed to recreate departing Miran");
    miranActors.front()->DespawnOrUnsummon();
    map.RemoveAllObjectsInRemoveList();
    Require(owner.canSeeOrDetect(miran) && LivingAttackers(huldar, Ambusher).size() == 2,
        "A missing departure actor blocked the defense or left the original hidden");
    owner.Kill(first[0]);
    advance(35000);
    Require(LivingAttackers(huldar, Saean).empty() && incomplete(owner),
        "A partial first wave spawned Saean or gave credit");
    owner.RemoveActiveQuest(Shipment);
    advance(1);
    map.RemoveAllObjectsInRemoveList();
    Require(LivingAttackers(huldar, Ambusher).empty(), "Abandonment left a live attacker");
    huldar.CombatStop(true);

    owner.AddQuestAndCheckCompletion(quest, nullptr);
    ai->MoveInLineOfSight_Safe(&owner);
    advance(5000);
    advance(5000);
    first = LivingAttackers(huldar, Ambusher);
    Require(first.size() == 2, "Returning owner could not retry");
    owner.Kill(first[0]);
    owner.Kill(first[1]);
    advance(34999);
    Require(LivingAttackers(huldar, Saean).empty() && incomplete(owner),
        "One-hit kills skipped the second wave's delay");
    advance(1);
    auto second = LivingAttackers(huldar, Ambusher);
    auto saean = LivingAttackers(huldar, Saean);
    Require(second.size() == 1 && saean.size() == 1 && saean[0]->IsHostileTo(&owner),
        "The actual second wave did not include hostile Saean and one ambusher");
    LootPet pet(owner, map);
    pet.Kill(saean[0]);
    advance(1);
    Require(incomplete(owner), "Saean's one-hit defeat bypassed the surviving ambusher");
    pet.Kill(second[0]);
    advance(1);
    Require(owner.GetQuestStatus(Shipment) == QUEST_STATUS_COMPLETE && owner.CanRewardQuest(quest, false) &&
        member.GetQuestStatus(Shipment) == QUEST_STATUS_COMPLETE && incomplete(bystander) && incomplete(distant),
        "Native pet kill or eligible group completion was wrong");
    Require(owner.canSeeOrDetect(miran) && member.canSeeOrDetect(miran) && LivingAttackers(huldar, Miran).empty(),
        "Completed defense did not restore the original Miran");
    ai->SummonedCreatureDies(second[0], &pet);
    advance(35000);
    Require(LivingAttackers(huldar, Ambusher).empty() && LivingAttackers(huldar, Saean).empty() &&
        incomplete(bystander), "A repeated death or idle update restarted the ambush");

    for (auto* player : {&owner, &member, &distant})
        player->SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&party);
    std::cout << "PASS native Huldar start, Evade/despawn and abandon/retry, both waves, pet kill, eligible group, unrelated/distant exclusion and reward admission.\n";
    std::cout << "PASS native Miran movement, party visibility, shared questgiver, viewer cancellation, missing actor recovery and successful cleanup.\n";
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
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_loch_modan();
        sScriptMgr->SwapScriptContext(true);
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        CheckShipment(LoadShipment());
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

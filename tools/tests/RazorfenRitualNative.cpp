#define SCHOLOMANCE_TOMES_NATIVE_SUPPORT_ONLY
#include "ScholomanceTomesNative.cpp"
#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "LFGMgr.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"

void AddSC_instance_razorfen_downs();
void AddSC_razorfen_downs();

namespace
{
constexpr uint32 Downs = 129;
constexpr uint32 Lieutenants = 33513;
constexpr uint32 Ritual = 33514;
constexpr uint32 Blackthorn = 74875;
constexpr uint32 Phylactery = 74876;
constexpr uint32 Amnennar = 74434;
constexpr uint32 Koristrasza = 74888;
constexpr uint32 KoristraszaDragon = 74889;
constexpr uint32 AmnennarEncounter = 1666;
constexpr uint32 LieutenantSpawns[][2] = {{74412, 378997}, {74347, 379116}, {74435, 378874}};

void RegisterRazorfenProbeScripts()
{
    AddSC_razorfen_downs();
    AddSC_instance_razorfen_downs();
}

void LoadRazorfenRitual()
{
    auto quests = WorldDatabase.Query(
#include "NativeRazorfenRitual.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Missing original Razorfen quests");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(quests->Fetch());
        auto id = quest->GetQuestId();
        auto objectives = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u ORDER BY StorageIndex", id);
        Require(objectives && objectives->GetRowCount() == (id == Lieutenants ? 3 : 1), "Wrong native Razorfen objectives");
        do { quest->LoadQuestObjective(objectives->Fetch()); } while (objectives->NextRow());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
        indexed[id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(id, quest);
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=129 AND id IN(74347,74367,74412,74435,74875,74876,74878,74888)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=129");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE entry BETWEEN 1662 AND 1666");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=129 AND id=224819");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(74347,74367,74412,74434,74435,74875,74888,74889)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(33513,33514)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(33513,33514)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(74347,74367,74412,74434,74435,74875,74876,74888,74889)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons(true);
    Require(sLFGMgr->GetLFGDungeonEntry(20), "Native Razorfen Downs dungeon 20 did not load");
    sObjectMgr->LoadInstanceEncounters();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry IN(74347,74412,74434,74435,74875)";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    HashMapHolder<Pet>::SetSize(1000);
}

Creature* Reach(LootPlayer& player, uint32 entry, uint64 guid)
{
    auto placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == Downs, "Wrong original Razorfen placement");
    auto& map = *player.GetMap();
    Move(map, player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = player.FindNearestCreature(entry, 5.0f);
    Require(actor && actor->GetDBTableGUIDLow() == guid, "Original Razorfen actor is missing");
    return actor;
}

void KillRazorfenBoss(LootPlayer& player, Creature& boss, bool withPet)
{
    auto lethal = [&boss](Unit& attacker)
    {
        uint64 const health = std::max(boss.GetHealth(), boss.GetHealth(&attacker));
        float const scale = std::max(1.0f, boss.GetHealthMultiplierForTarget(&attacker));
        attacker.DealDamage(&boss, uint32(std::ceil(double(health) * scale)) + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (withPet)
    {
        LootPet pet(player, *player.GetMap());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.SetOwnerGUID(player.GetGUID());
        pet.Relocate(boss.GetPosition());
        pet.setFaction(player.getFaction());
        pet.SetLevel(player.getLevel());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Missing true Razorfen pet owner");
        player.DealDamage(&boss, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        lethal(pet);
        player.SetMinion(&pet, false);
    }
    else
        lethal(player);
    Tick(player, 1000);
    Require(!boss.IsAlive(), "Genuine Razorfen boss did not die");
}

void CheckRazorfenFaction(uint8 race)
{
    uint32 const ids = race == RACE_HUMAN ? 0 : 20;
    MapInstanced parent(Downs, 300);
    InstanceMap map(Downs, 300, 9933513 + ids, DIFFICULTY_NORMAL, &parent);
    map.CreateInstanceData(nullptr);
    auto instance = map.GetInstanceScript();
    Require(instance, "Original Razorfen instance is missing");
    auto session = new WorldSession(0, "Razorfen level 40 hunter", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    auto entrance = sObjectMgr->GetCreatureData(378852);
    Require(entrance && entrance->id == 74367, "Native Razorfen entrance dragon is missing");
    Group group;
    LootPlayer player(session, map, 3351301 + ids, {entrance->posX, entrance->posY, entrance->posZ, entrance->orientation});
    auto partySession = new WorldSession(0, "Razorfen party member", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer partner(partySession, map, 3351302 + ids, player.GetPosition());
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Lieutenants + ids, 0);
    for (auto member : {&player, &partner})
    {
        Setup(*member);
        member->SetRace(race);
        member->setFactionForRace(race);
        member->InitDisplayIds();
        member->SetLevel(40);
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    auto giver = Reach(player, 74367, 378852);
    for (uint32 id : {Lieutenants, Ritual})
    {
        WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        accept.QuestID = id;
        accept.QuestGiverGUID = giver->GetGUID();
        session->HandleQuestGiverAcceptQuest(accept);
        partySession->HandleQuestGiverAcceptQuest(accept);
        Require(player.GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE && partner.GetQuestStatus(id) == QUEST_STATUS_INCOMPLETE,
            "The entrance dragon did not admit both at-level quests");
    }
    for (auto const& spawn : LieutenantSpawns)
    {
        auto lieutenant = Reach(player, spawn[0], spawn[1]);
        Move(map, partner, lieutenant->GetPosition());
        KillRazorfenBoss(player, *lieutenant, spawn[0] == 74347);
        Tick(partner, 1000);
        Require(player.GetQuestObjectiveData(Lieutenants, spawn[0]) == 1 && partner.GetQuestObjectiveData(Lieutenants, spawn[0]) == 1,
            "A genuine lieutenant did not grant native group objective credit");
        std::cout << "Razorfen lieutenant " << spawn[0] << " encounter-mask=" << instance->GetCompletedEncounterMask() << '\n';
    }
    Require(player.GetQuestStatus(Lieutenants) == QUEST_STATUS_COMPLETE && player.GetQuestStatus(Ritual) == QUEST_STATUS_INCOMPLETE,
        "Lieutenant deaths granted the wrong quest milestones");
    auto vessel = Reach(player, Phylactery, 378979);
    Require(!player.FindNearestCreature(Amnennar, 45.0f) && !player.FindNearestCreature(KoristraszaDragon, 45.0f),
        "The ritual finale appeared before Blackthorn's death");
    auto blackthorn = Reach(player, Blackthorn, 378961);
    KillRazorfenBoss(player, *blackthorn, false);
    auto amnennar = player.FindNearestCreature(Amnennar, 45.0f);
    Require(amnennar && amnennar->ToTempSummon() && amnennar->ToTempSummon()->GetSummonerGUID() == blackthorn->GetGUID() &&
        amnennar->GetExactDist(vessel) < 10.0f,
        "Blackthorn's genuine death did not raise Amnennar from the placed phylactery");
    auto const pendingMask = instance->GetCompletedEncounterMask();
    auto const pendingData = instance->GetSaveData();
    Move(map, player, amnennar->GetPosition());
    Move(map, partner, amnennar->GetPosition());
    KillRazorfenBoss(player, *amnennar, true);
    Tick(partner, 1000);
    player.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    Require(player.GetQuestStatus(Ritual) == QUEST_STATUS_COMPLETE && partner.GetQuestStatus(Ritual) == QUEST_STATUS_COMPLETE,
        "The actual pet kill did not finish The Ritual for the nearby party");
    for (uint32 id = 1662; id <= AmnennarEncounter; ++id)
    {
        auto encounter = sDungeonEncounterStore.LookupEntry(id);
        Require(encounter && (instance->GetCompletedEncounterMask() & (1u << encounter->Bit)), "A native dungeon encounter was never recorded");
    }
    auto dragon = player.FindNearestCreature(KoristraszaDragon, 70.0f);
    auto receiver = player.FindNearestCreature(Koristrasza, 20.0f);
    std::cout << "Razorfen publication save=" << instance->GetSaveData() << " dragon=" << bool(dragon)
        << " dragon-flight=" << (dragon && dragon->HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY))
        << " dragon-questgiver=" << (dragon && dragon->isQuestGiver()) << " receiver=" << bool(receiver) << '\n';
    Require(dragon && dragon->HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY) && !receiver && !dragon->isQuestGiver(),
        "Only the landing dragon should be present after Amnennar's true death");
    auto flightGuid = dragon->GetGUID();
    instance->OnPlayerEnter(&player);
    Require(!player.FindNearestCreature(Koristrasza, 20.0f), "A re-entry bypassed the active flight");
    uint32 elapsed = 0;
    for (; elapsed < 10000 && !receiver; elapsed += 100)
    {
        if (auto flying = map.GetCreature(flightGuid))
            flying->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
        instance->Update(100);
        receiver = player.FindNearestCreature(Koristrasza, 20.0f);
    }
    std::cout << "Razorfen all encounters recorded, real landing after " << elapsed << " ms, receiver=" << bool(receiver) << '\n';
    Require(receiver && !map.GetCreature(flightGuid) && receiver->isQuestGiver() && !player.GetQuestRewardStatus(Ritual),
        "The real flight failed to publish the normal receiver before the fallback");
    Move(map, player, receiver->GetPosition());
    auto const floor = map.GetHeight({}, receiver->GetPositionX(), receiver->GetPositionY(), receiver->GetPositionZ()+1.0f, true, 3.0f);
    Require(std::abs(floor - receiver->GetPositionZ()) < 0.1f, "The final receiver is not on the ritual platform");
    for (uint32 id : {Lieutenants, Ritual})
    {
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestID = id;
        reward.QuestGiverGUID = receiver->GetGUID();
        auto quest = sQuestDataStore->GetQuestTemplate(id);
        if (id == Ritual)
        {
            session->HandleQuestGiverChooseReward(reward);
            Require(!player.GetQuestRewardStatus(id), "The Ritual incorrectly accepted a missing reward choice");
            if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
                for (auto choice : *choices)
                    if (player.CanSelectQuestPackageItem(choice))
                    {
                        reward.ItemChoiceID = choice->ItemID;
                        break;
                    }
            if (!reward.ItemChoiceID)
                if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
                    reward.ItemChoiceID = fallback->front()->ItemID;
            Require(reward.ItemChoiceID != 0, "The native selectable Razorfen item package is missing");
        }
        session->HandleQuestGiverChooseReward(reward);
        Require(player.GetQuestRewardStatus(id), "Koristrasza did not reward a completed native quest");
    }
    std::cout << "PASS Razorfen faction race=" << unsigned(race) << " at-level party credit, landing and both rewards\n";
    if (race != RACE_HUMAN)
        return;

    auto const save = instance->GetSaveData();
    InstanceMap restored(Downs, 300, 9933514, DIFFICULTY_NORMAL, &parent);
    InstanceSave saved(Downs, restored.GetInstanceId(), DIFFICULTY_NORMAL, instance->GetCompletedEncounterMask(), save, 0, true);
    restored.CreateInstanceData(&saved);
    auto restoredInstance = restored.GetInstanceScript();
    LootPlayer visitor(new WorldSession(0, "Razorfen saved lockout visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}),
        restored, 3351303, receiver->GetPosition());
    Setup(visitor);
    restoredInstance->OnPlayerEnter(&visitor);
    auto restoredReceiver = visitor.FindNearestCreature(Koristrasza, 8.0f);
    Require(restoredReceiver && restoredReceiver->GetMap() == &restored && !visitor.FindNearestCreature(KoristraszaDragon, 40.0f) &&
        !visitor.FindNearestCreature(Blackthorn, 30.0f) && visitor.GetQuestStatus(Ritual) == QUEST_STATUS_NONE,
        "Saved Razorfen victory did not restore the genuine receiver without replaying the encounter");
    restoredInstance->OnPlayerEnter(&visitor);
    Require(visitor.FindNearestCreature(Koristrasza, 8.0f) == restoredReceiver, "Repeated Razorfen re-entry duplicated the receiver");
    uint8 textGroup = 0;
    Require(sCreatureTextMgr->HasBroadCastText(Koristrasza, 78051, textGroup) && textGroup == 0, "The original Koristrasza's closing voice line is missing");

    InstanceMap unfinished(Downs, 300, 9933515, DIFFICULTY_NORMAL, &parent);
    InstanceSave unfinishedSave(Downs, unfinished.GetInstanceId(), DIFFICULTY_NORMAL, pendingMask, pendingData, 0, true);
    unfinished.CreateInstanceData(&unfinishedSave);
    auto unfinishedInstance = unfinished.GetInstanceScript();
    LootPlayer returning(new WorldSession(0, "Razorfen saved pending ritual", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}),
        unfinished, 3351304, vessel->GetPosition());
    Setup(returning);
    returning.SetLevel(40);
    auto restoredVessel = Reach(returning, Phylactery, 378979);
    Require(!returning.FindNearestCreature(Amnennar, 25.0f), "The saved pending fight had a duplicate boss before recovery");
    unfinishedInstance->OnPlayerEnter(&returning);
    auto recoveredBoss = returning.FindNearestCreature(Amnennar, 25.0f);
    std::cout << "Razorfen pending encounter mask=" << pendingMask << " recovered=" << bool(recoveredBoss) << '\n';
    Require(recoveredBoss && recoveredBoss->ToTempSummon() && recoveredBoss->ToTempSummon()->GetSummonerGUID() == restoredVessel->GetGUID() &&
        recoveredBoss->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == 150637 && !returning.FindNearestCreature(Koristrasza, 20.0f),
        "The pending lockout did not resume from the native phylactery spell");
    unfinishedInstance->OnPlayerEnter(&returning);
    Require(returning.FindNearestCreature(Amnennar, 25.0f) == recoveredBoss, "Re-entry resummoned the pending boss twice");
    KillRazorfenBoss(returning, *recoveredBoss, false);
    auto interruptedDragon = returning.FindNearestCreature(KoristraszaDragon, 50.0f);
    Require(interruptedDragon, "Killing the genuinely restored boss did not start the finale");
    interruptedDragon->StopMoving();
    unfinishedInstance->Update(12000);
    unfinished.RemoveAllObjectsInRemoveList();
    Require(returning.FindNearestCreature(Koristrasza, 20.0f) && !returning.FindNearestCreature(KoristraszaDragon, 50.0f) &&
        returning.GetQuestStatus(Ritual) == QUEST_STATUS_NONE, "A failed flight lost the receiver or fabricated quest progress");
    std::cout << "PASS Razorfen active and completed lockout recovery and interrupted landing fallback\n";
}
}

int main(int argc, char** argv)
{
    return RunDungeonQuestProbe(argc, argv, Downs, RegisterRazorfenProbeScripts, []
    {
        LoadRazorfenRitual();
        CheckRazorfenFaction(RACE_HUMAN);
        CheckRazorfenFaction(RACE_ORC);
    });
}

#define SCHOLOMANCE_TOMES_NATIVE_SUPPORT_ONLY
#include "ScholomanceTomesNative.cpp"
#include "CreatureTextMgr.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"

void AddSC_boss_darkmaster_gandling();

namespace
{
constexpr uint32 FinaleQuest = 31447;
constexpr uint32 Gandling = 59080;
constexpr uint32 Spirit = 64660;
constexpr uint32 GandlingSpawn = 200268;
constexpr uint32 GandlingState = 4;
Position const StairLanding{53.0f, 56.0f, 87.245f, 3.14159f};

void LoadFinale()
{
    auto quests = WorldDatabase.Query(
#include "NativeScholomanceFinale.inc"
    );
    Require(quests && quests->GetRowCount() == 1, "Missing native Gandling quest");
    auto quest = new Quest(quests->Fetch());
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(45089);
    indexed[FinaleQuest] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(FinaleQuest, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=31447");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Gandling, "Missing actual Gandling objective");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(200217,200268)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1007");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry=59080 AND difficulty=-1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1007 AND guid IN(72196,72204,72205)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=64660");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31447");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31447");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadInstanceEncounters();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=59080";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    Require(LootTemplates_Creature.HaveLootFor(Gandling), "The actual boss loot could not be loaded");
    HashMapHolder<Pet>::SetSize(1000);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_darkmaster_gandling();
    sScriptMgr->SwapScriptContext(true);
}

WorldSession* FinaleSession(char const* name)
{
    return new WorldSession(0, name, {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
}

Position SpawnPosition(uint64 guid)
{
    auto placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->mapid == MapId, "Original Scholomance actor placement is missing");
    return {placement->posX, placement->posY, placement->posZ, placement->orientation};
}

void AcceptFinale(LootPlayer& player, Creature const& skull)
{
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = FinaleQuest;
    accept.QuestGiverGUID = skull.GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(FinaleQuest) == QUEST_STATUS_INCOMPLETE, "The Talking Skull did not offer the original quest");
}

void CheckFinale()
{
    LoadFinale();
    MapInstanced parent(MapId, 300);
    InstanceMap map(MapId, 300, 9940470, DIFFICULTY_NORMAL, &parent);
    map.CreateInstanceData(nullptr);
    auto instance = map.GetInstanceScript();
    Require(instance, "Original Scholomance instance script is missing");
    Group group;
    LootPlayer player(FinaleSession("Gandling native hunter"), map, 3144701, SpawnPosition(SkullGuid));
    LootPlayer partner(FinaleSession("Gandling native party member"), map, 3144702, player.GetPosition());
    Setup(player);
    Setup(partner);
    player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    auto skull = player.FindNearestCreature(64562, 4.0f);
    Require(skull && skull->GetDBTableGUIDLow() == SkullGuid && skull->hasQuest(FinaleQuest), "Original Talking Skull is missing");
    AcceptFinale(player, *skull);
    AcceptFinale(partner, *skull);
    Move(map, player, StairLanding);
    Require(!player.FindNearestCreature(Spirit, 10.0f), "The Spirit appeared before victory");
    instance->SetBossState(GandlingState, IN_PROGRESS);
    instance->SetBossState(GandlingState, FAIL);
    Require(!player.FindNearestCreature(Spirit, 10.0f), "An interrupted encounter published the Spirit");
    for (uint32 earlier = 0; earlier < GandlingState; ++earlier)
        Require(instance->SetBossState(earlier, DONE), "Prior encounter fixture state could not be established");

    auto bossPosition = SpawnPosition(GandlingSpawn);
    Move(map, player, bossPosition);
    Move(map, partner, bossPosition);
    map.LoadGrid(bossPosition.GetPositionX(), bossPosition.GetPositionY());
    auto boss = player.FindNearestCreature(Gandling, 5.0f);
    Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == GandlingSpawn, "Original Darkmaster Gandling is missing");
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(FinaleQuest, 0);
    for (auto member : {&player, &partner})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        member->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    LootPet pet(player, map);
    pet.SetOwnerGUID(ObjectGuid::Empty);
    player.SetMinion(&pet, true);
    pet.SetOwnerGUID(player.GetGUID());
    pet.Relocate(bossPosition);
    pet.setFaction(player.getFaction());
    pet.SetLevel(player.getLevel());
    Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Native pet has no owner");
    instance->SetBossState(GandlingState, IN_PROGRESS);
    player.DealDamage(boss, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    uint64 health = std::max(boss->GetHealth(), boss->GetHealth(&pet));
    float scale = std::max(1.0f, boss->GetHealthMultiplierForTarget(&pet));
    pet.DealDamage(boss, uint32(std::ceil(double(health) * scale)) + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    player.SetMinion(&pet, false);
    Tick(player, 1000);
    Tick(partner, 1000);
    player.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    Require(!boss->IsAlive() && instance->GetBossState(GandlingState) == DONE &&
        player.GetQuestStatus(FinaleQuest) == QUEST_STATUS_COMPLETE && partner.GetQuestStatus(FinaleQuest) == QUEST_STATUS_COMPLETE,
        "The pet's actual boss death did not complete the encounter and native party objectives");
    Move(map, player, StairLanding);
    auto spirit = player.FindNearestCreature(Spirit, 8.0f);
    std::cout << "Gandling died and objective completed; Spirit at original staircase=" << bool(spirit) << '\n';
    Require(spirit && spirit->isQuestGiver() && spirit->hasInvolvedQuest(FinaleQuest), "The end-of-dungeon Spirit cannot receive the quest");
    Require(std::abs(map.GetHeight({}, 53.0f, 56.0f, 88.0f, true, 4.0f) - spirit->GetPositionZ()) < 0.1f,
        "The Spirit is not standing on the original stair landing");
    instance->OnPlayerEnter(&player);
    Require(player.FindNearestCreature(Spirit, 8.0f) == spirit, "Re-entry replaced the existing Spirit");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = FinaleQuest;
    reward.QuestGiverGUID = spirit->GetGUID();
    auto quest = sQuestDataStore->GetQuestTemplate(FinaleQuest);
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(FinaleQuest), "The genuine Spirit did not grant the native quest reward");

    InstanceMap restored(MapId, 300, 9940471, DIFFICULTY_NORMAL, &parent);
    auto save = instance->GetSaveData();
    InstanceSave savedState(MapId, restored.GetInstanceId(), DIFFICULTY_NORMAL, instance->GetCompletedEncounterMask(), save, 0, true);
    restored.CreateInstanceData(&savedState);
    auto restoredInstance = restored.GetInstanceScript();
    LootPlayer visitor(FinaleSession("Gandling completed lockout visitor"), restored, 3144703, StairLanding);
    Setup(visitor);
    restoredInstance->OnPlayerEnter(&visitor);
    restored.LoadGrid(StairLanding.GetPositionX(), StairLanding.GetPositionY());
    auto restoredSpirit = visitor.FindNearestCreature(Spirit, 8.0f);
    std::cout << "Scholomance restored instance " << restoredInstance->GetSaveData()
        << " source=" << save << " spirit=" << bool(restoredSpirit)
        << " quest=" << unsigned(visitor.GetQuestStatus(FinaleQuest)) << '\n';
    Require(restoredSpirit && restoredSpirit->GetMap() == &restored && visitor.GetQuestStatus(FinaleQuest) == QUEST_STATUS_NONE,
        "Re-entering the saved lockout did not restore the receiver independently of player credit");
    for (uint64 guid : {72196, 72204, 72205})
    {
        auto placement = sObjectMgr->GetGOData(guid);
        Require(placement, "An original passage to the end of Scholomance is missing");
        Move(restored, visitor, {placement->posX, placement->posY, placement->posZ, placement->orientation});
        restored.LoadGrid(placement->posX, placement->posY);
        auto door = visitor.FindNearestGameObject(placement->id, 3.0f);
        std::cout << "Scholomance restored passage " << guid << " map-state=" << save
            << " object-state=" << (door ? int(door->GetGoState()) : -1)
            << " zone-script=" << (door && door->GetZoneScript() == restoredInstance)
            << " spawn=" << (door ? door->GetDBTableGUIDLow() : 0) << '\n';
        Require(door && door->GetGoState() == GO_STATE_ACTIVE, "A completed passage was closed after loading its grid");
    }
    uint8 textGroup = 0;
    Require(sCreatureTextMgr->HasBroadCastText(Spirit, 65225, textGroup) && textGroup == 0, "The native final Barov broadcast is missing");
    std::cout << "PASS Scholomance final boss, owned pet and party credit, staircase quest receiver, reward and saved lockout\n";
}
}

int main(int argc, char** argv)
{
    return RunDungeonQuestProbe(argc, argv, MapId, RegisterScholomanceProbeScripts, CheckFinale);
}

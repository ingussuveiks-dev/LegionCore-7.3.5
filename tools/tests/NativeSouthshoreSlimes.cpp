#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "LootMgr.h"
#include "Memory.h"
#include "QuestPackets.h"

struct SouthshoreKillQueueTag { using Type = FunctionProcessor Unit::*; friend Type Access(SouthshoreKillQueueTag); };
template struct FixtureAccess<SouthshoreKillQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 Bubbles = 28329, Trail = 28330;
constexpr uint32 Slime = 48319, Chet = 48322, Hinott = 2391;

void LoadSouthshoreSlimes()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(28251,28329,28330)");
    LoadBarrensQuests(sql.c_str(), 3);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(130098,130100,130101,130113,130315,130336,130355,130361,130362,130363,130366)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28251,28329,28330)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(28251,28329,28330)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(48319,48322)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LootIdSet used;
    LootTemplates_Creature.LoadAndCollectLootIds(used);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
    AIRegistry::Initialize();

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361199);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 130400);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(130400);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361220000);
    HashMapHolder<Pet>::SetSize(400);
    sObjectMgr->LoadCreatures();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{0, {}}});
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
}

Creature& Actor(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->areaId == 271, "The original Southshore placement is required");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "The live Southshore actor did not publish");
    return *actor;
}

void PrepareSouthshorePlayer(LootPlayer& player, uint8 race, uint8 level)
{
    PrepareVisitor(player, race);
    player.SetLevel(level);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(level));
    player.GetSession()->SetServerControlledPlayer();
}

void Fight(LootPlayer& killer, LootPlayer* member, Map& map, uint32 entry, uint32 spawn, bool petKill)
{
    auto& enemy = Actor(map, entry, spawn);
    auto const position = enemy.GetNearPosition(2.f, 0.f);
    Move(killer, position);
    if (member)
        Move(*member, enemy.GetNearPosition(3.f, 0.f));
    enemy.SetLootRecipient(&killer);
    enemy.LowerPlayerDamageReq(enemy.GetHealth());
    if (petKill)
    {
        LootPet pet(killer, map);
        pet.*Access(CoinPetOwner{}) = true;
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &killer, "The killing pet must resolve to its owner");
        pet.Kill(&enemy, false);
    }
    else
        killer.Kill(&enemy, false);
    Require(!enemy.IsAlive(), "The native kill must defeat the actual Southshore creature");
    (killer.*Access(SouthshoreKillQueueTag{})).Update(100);
    if (member)
        (member->*Access(SouthshoreKillQueueTag{})).Update(100);
}

uint32 TrailRewardItem(LootPlayer& player)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(Trail);
    if (quest->m_rewChoiceItemsCount)
        return quest->RewardChoiceItemId[0];
    if (auto const* choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto const* choice : *choices)
            if (player.CanSelectQuestPackageItem(choice))
                return choice->ItemID;
    if (auto const* choices = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); choices && !choices->empty())
        return choices->front()->ItemID;
    return 0;
}

void RewardSlimeQuest(LootPlayer& player, ObjectGuid receiver, uint32 questId, uint32 rewardItem = 0)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = receiver;
    reward.QuestID = questId;
    reward.ItemChoiceID = rewardItem;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void CheckSouthshoreSlimes()
{
    LoadSouthshoreSlimes();
    bool const baseline = std::getenv("LEGION_SOUTHSHORE_BASELINE");
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& slime = Actor(map, Slime, 130098);
    auto const position = slime.GetNearPosition(2.f, 0.f);
    LootPlayer leader(KeepSession(map, "Southshore leader"), map, 361160, position);
    LootPlayer member(KeepSession(map, "Southshore group member"), map, 361161, position);
    LootPlayer outsider(KeepSession(map, "Southshore outsider"), map, 361162, position);
    LootPlayer alliance(KeepSession(map, "Southshore Alliance visitor"), map, 361163, position);
    PrepareSouthshorePlayer(leader, RACE_ORC, 20);
    PrepareSouthshorePlayer(member, RACE_TROLL, 20);
    PrepareSouthshorePlayer(outsider, RACE_ORC, 19);
    PrepareSouthshorePlayer(alliance, RACE_HUMAN, 20);

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(361160, 0);
    sGroupMgr->AddGroup(&party);
    auto detach = Trinity::make_unique_ptr_with_deleter(&party, [&leader, &member](Group* group) {
        leader.SetGroup(nullptr, 0);
        member.SetGroup(nullptr, 0);
        sGroupMgr->RemoveGroup(group);
    });
    for (auto* player : {&leader, &member})
    {
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    Fight(alliance, nullptr, map, Slime, 130100, false);
    Fight(outsider, nullptr, map, Slime, 130101, false);
    Require(!alliance.IsActiveQuest(Bubbles), "An Alliance visitor received the Horde offer");
    Require(outsider.getLevel() == 19 && !outsider.IsActiveQuest(Bubbles), "A player below the minimum level received the offer");
    outsider.SetLevel(20);
    RewardSlimeQuest(leader, leader.GetGUID(), Bubbles);
    Require(!leader.GetQuestRewardStatus(Bubbles) && !leader.IsActiveQuest(Trail), "A reward request cannot substitute for a real slime kill");
    Fight(leader, &member, map, Slime, 130098, true);
    if (baseline)
    {
        Require(!leader.IsActiveQuest(Bubbles) && !member.IsActiveQuest(Bubbles), "The pinned baseline unexpectedly opened the quest");
        std::cout << "EXPECTED COUNTERFACTUAL the native slime death does not open the first quest" << std::endl;
        return;
    }
    Require(leader.IsActiveQuest(Bubbles) && member.IsActiveQuest(Bubbles) && !outsider.IsActiveQuest(Bubbles) &&
        !leader.GetQuestObjectiveData(Bubbles, Slime) && !member.GetQuestObjectiveData(Bubbles, Slime),
        "The pet's first kill must open empty objectives for the owner and nearby eligible member only");
    Fight(leader, &member, map, Slime, 130113, false);
    Require(leader.GetQuestObjectiveData(Bubbles, Slime) == 1 && member.GetQuestObjectiveData(Bubbles, Slime) == 1,
        "The next kill must advance both active objectives once");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = member.FindQuestSlot(Bubbles);
    member.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!member.IsActiveQuest(Bubbles), "The quest must be abandonable prior to reward");

    uint32 count = 1;
    for (uint32 spawn : {130336u, 130355u, 130361u, 130362u})
    {
        Fight(leader, &member, map, Slime, spawn, count % 2);
        Require(leader.GetQuestObjectiveData(Bubbles, Slime) == ++count && member.IsActiveQuest(Bubbles) &&
            member.GetQuestObjectiveData(Bubbles, Slime) == count - 2, "A fresh attempt must preserve the leader's progress and restart the member's count");
    }
    Require(!leader.GetQuestRewardStatus(Bubbles) && !leader.IsActiveQuest(Trail), "Finishing objectives must keep the original reward action");
    RewardSlimeQuest(leader, leader.GetGUID(), Bubbles);
    Require(leader.GetQuestRewardStatus(Bubbles) && leader.IsActiveQuest(Trail), "The remote slime reward must open the original follow-up");
    RewardSlimeQuest(leader, leader.GetGUID(), Bubbles);
    Fight(leader, &member, map, Slime, 130366, true);
    Require(!leader.IsActiveQuest(Bubbles) && !leader.GetQuestObjectiveData(Trail, Chet), "The rewarded first quest reopened or another slime counted as Chet");

    auto& hinott = Actor(map, Hinott, 130315);
    uint32 const rewardItem = TrailRewardItem(leader);
    Require(rewardItem, "Trail of Filth must have a native selectable item");
    Move(leader, hinott.GetNearPosition(2.f, 0.f));
    RewardSlimeQuest(leader, hinott.GetGUID(), Trail, rewardItem);
    Require(!leader.GetQuestRewardStatus(Trail), "Hinott cannot reward Trail of Filth while Chet lives");
    Fight(leader, &member, map, Chet, 130363, true);
    Require(leader.GetQuestObjectiveData(Trail, Chet) == 1 && !member.IsActiveQuest(Trail), "Only an accepted follow-up may receive Chet's actual death");
    Move(leader, hinott.GetNearPosition(2.f, 0.f));
    RewardSlimeQuest(leader, hinott.GetGUID(), Trail, rewardItem);
    Require(leader.GetQuestRewardStatus(Trail) && leader.GetItemCount(rewardItem) == 1,
        "The original Hinott reward must grant the selected item once");
    RewardSlimeQuest(leader, hinott.GetGUID(), Trail, rewardItem);
    Require(leader.GetItemCount(rewardItem) == 1, "The selected reward must remain exactly once");
    std::cout << "PASS Southshore death offer, player and pet kills, eligible group, faction and level, abandon, remote handoff and original Hinott reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSouthshoreSlimes, false); }

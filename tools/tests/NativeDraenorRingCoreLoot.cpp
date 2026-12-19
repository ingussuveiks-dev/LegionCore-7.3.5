#define main RetainedRingCoreRoutesMain
#include "NativeDraenorRingCoreRoutes.cpp"
#undef main
#include "GroupMgr.h"

void AddSC_instance_bloodmaul_slag_mines();
void AddSC_boss_gugrokk();
void AddSC_instance_the_everbloom();
void AddSC_boss_yalnu();

namespace
{
struct CoreBoss
{
    uint32 Quest, Item, Map, Entry;
    std::array<uint64, 4> Spawns;
};

constexpr CoreBoss Gugrokk{Flame, 113682, 1175, 74790, {146788013, 146789504, 256536, 146789504}};
constexpr CoreBoss Yalnu{Life, 114138, 1279, 83846, {261083, 261083, 261083, 261083}};
constexpr uint32 Crystals = 823;

void LoadBossLoot()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(74790,83846)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters "
        "WHERE entry IN(1651,1652,1653,1654,1746,1751,1752,1756,1757)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sObjectMgr->LoadInstanceEncounters();
    auto chance = WorldDatabase.Query("SELECT Entry,Item,Chance,LootMode,QuestRequired,Reference,GroupId,MinCount,MaxCount FROM "
        "creature_loot_template WHERE Item IN(113682,114138) ORDER BY Entry");
    Require(chance && chance->GetRowCount() == 2, "Expected two original core sources");
    unsigned index = 0;
    do
    {
        auto* row = chance->Fetch();
        auto const& boss = index == 0 ? Gugrokk : Yalnu;
        const float expected = index++ == 0 ? 13.3054f : 14.2451f;
        Require(row[0].GetUInt32() == boss.Entry && row[1].GetUInt32() == boss.Item &&
            std::abs(row[2].GetFloat() - expected) < .0001f && row[3].GetUInt32() == 6 &&
            row[4].GetBool() && !row[5].GetUInt32() && !row[6].GetUInt32() &&
            row[7].GetUInt32() == 1 && row[8].GetUInt32() == 1, "Original quest loot changed");
    } while (chance->NextRow());

    LootIdSet loot;
    LootTemplates_Creature.LoadAndCollectLootIds(loot);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_bloodmaul_slag_mines();
    AddSC_boss_gugrokk();
    AddSC_instance_the_everbloom();
    AddSC_boss_yalnu();
    sScriptMgr->SwapScriptContext(true);
}

bool TakeCore(LootPlayer& traveler, Creature& boss, CoreBoss const& route, bool fullBags)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = boss.GetGUID();
    traveler.GetSession()->HandleLootUnit(open);
    if (traveler.GetLootGUID() != boss.GetGUID())
        return false;
    bool received = false;
    for (auto* loot : {&boss.loot, traveler.GetPersonalLoot(boss.GetGUID())})
    {
        if (!loot)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &traveler, ALL_PERMISSION);
        auto const slot = std::find_if(response.Items.begin(), response.Items.end(),
            [&route](auto const& item) { return item.Loot.ItemID == route.Item; });
        if (slot == response.Items.end())
            continue;
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
        if (fullBags)
        {
            FillCoinBags(traveler);
            traveler.GetSession()->HandleAutostoreLootItemOpcode(take);
            Require(!traveler.GetItemCount(route.Item) && traveler.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
                "A full backpack must leave the rolled core on the corpse");
            traveler.DestroyItemCount(25, traveler.GetItemCount(25), true);
        }
        traveler.GetSession()->HandleAutostoreLootItemOpcode(take);
        traveler.GetSession()->HandleAutostoreLootItemOpcode(take);
        received = true;
        break;
    }
    traveler.GetSession()->DoLootRelease(boss.GetGUID());
    Require(traveler.GetItemCount(route.Item) == (received ? 1u : 0u), "The native loot transfer did not store exactly the rolled core");
    return received;
}

void CheckBoss(Map& tower, Creature& khadgar, CoreBoss const& route, Difficulty difficulty, size_t modeIndex)
{
    bool const eligible = difficulty == DIFFICULTY_HEROIC || difficulty == DIFFICULTY_MYTHIC_DUNGEON;
    auto const* placement = sObjectMgr->GetCreatureData(route.Spawns[modeIndex]);
    Require(placement && placement->mapid == route.Map, "Missing the original boss spawn for this difficulty");
    MapInstanced host(route.Map, 320);
    uint32 const character = 361600 + 10 * modeIndex + (route.Quest == Flame ? 0u : 45u);
    LootPlayer traveler(KeepSession(tower, "Ring core recipient"), tower, character, khadgar.GetPosition());
    Prepare(traveler, modeIndex % 2 ? RACE_ORC : RACE_HUMAN);
    traveler.SetRewardedQuest(modeIndex % 2 ? Task : ReturnOffer);
    Accept(traveler, khadgar, route.Quest);
    Require(traveler.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original core collection did not start");
    LootPlayer member(KeepSession(tower, "Ring core group member"), tower, character + 100, khadgar.GetPosition());
    LootPlayer visitor(KeepSession(tower, "Dungeon visitor without the core quest"), tower, character + 200, khadgar.GetPosition());
    auto const grouped = difficulty == DIFFICULTY_HEROIC;
    Group party;
    struct GroupCleanup
    {
        Group& Party;
        std::array<LootPlayer*, 3> Players;
        bool Grouped;
        ~GroupCleanup()
        {
            if (!Grouped)
                return;
            for (auto* player : Players)
                player->SetGroup(nullptr, 0);
            sGroupMgr->RemoveGroup(&Party);
        }
    } cleanup{party, {&traveler, &member, &visitor}, grouped};
    if (grouped)
    {
        Prepare(member, RACE_ORC);
        Prepare(visitor, RACE_ORC);
        member.SetRewardedQuest(Task);
        Accept(member, khadgar, route.Quest);
        Require(member.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "Missing eligible group member's quest");
        party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(character, 0);
        sGroupMgr->AddGroup(&party);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
        for (auto* player : cleanup.Players)
        {
            player->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
    }

    for (uint32 attempt = 0; attempt < (eligible ? 96u : 12u); ++attempt)
    {
        uint32 const instanceId = character * 100 + attempt;
        InstanceMap dungeon(route.Map, 320, instanceId, difficulty, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(route.Map, instanceId, difficulty, 0, {}, 0, true, true);
        Require(save, "Missing a private dungeon save");
        dungeon.CreateInstanceData(save);
        Visit(traveler, dungeon, Location(*placement));
        if (grouped)
        {
            Visit(member, dungeon, Location(*placement));
            Visit(visitor, dungeon, Location(*placement));
        }
        auto* boss = traveler.FindNearestCreature(route.Entry, 10.0f);
        if (difficulty == DIFFICULTY_MYTHIC_KEYSTONE && route.Quest == Flame && !boss)
        {
            Visit(traveler, tower, khadgar.GetPosition());
            traveler.UnbindInstance(route.Map, difficulty);
            std::cout << "PASS Core of Flame has no Gugrokk spawn on the tested Keystone route\n";
            return;
        }
        Require(boss && boss->IsAIEnabled && boss->GetDBTableGUIDLow() == route.Spawns[modeIndex], "Missing the real boss and its registered AI");
        boss->SetLootRecipient(&traveler);
        boss->LowerPlayerDamageReq(boss->GetHealth());
        if (difficulty == DIFFICULTY_HEROIC)
        {
            LootPet pet(traveler, dungeon);
            pet.*Access(CoinPetOwner{}) = true;
            Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &traveler, "Native pet ownership was lost");
            pet.Kill(boss, false);
        }
        else
            traveler.Kill(boss, false);
        Require(!boss->IsAlive() && !traveler.HasItemCount(route.Item) && !member.HasItemCount(route.Item) &&
            (traveler.GetQuestRewardStatus(route.Quest) || traveler.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE),
            "Boss death bypassed the actual core loot");
        if (grouped)
            Require(!TakeCore(visitor, *boss, route, false), "The core appeared for a group member without the quest");
        for (auto* player : {&traveler, &member})
        {
            if (player == &member && !grouped)
                continue;
            bool const received = TakeCore(*player, *boss, route, eligible);
            Visit(*player, tower, khadgar.GetPosition());
            player->UnbindInstance(route.Map, difficulty);
            if (received)
            {
                Require(eligible && player->GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
                    "A core rolled outside of its native quest loot mode or after turn-in");
                Reward(*player, khadgar, route.Quest);
                Require(player->GetQuestRewardStatus(route.Quest) && !player->HasItemCount(route.Item), "Khadgar did not consume the real core");
            }
        }
        if (grouped)
        {
            Visit(visitor, tower, khadgar.GetPosition());
            visitor.UnbindInstance(route.Map, difficulty);
        }
        if (traveler.GetQuestRewardStatus(route.Quest) && (!grouped || member.GetQuestRewardStatus(route.Quest)))
        {
            std::cout << "PASS original boss " << route.Entry << " quest " << route.Quest << " difficulty=" << unsigned(difficulty)
                << (grouped ? " two group members' loot and reward after " : " loot and reward after ") << attempt + 1 << " rolls\n";
            return;
        }
    }
    Require(!eligible, "No core rolled in 96 independent native corpse loot opportunities");
    std::cout << "PASS original boss " << route.Entry << " excluded from quest loot on difficulty=" << unsigned(difficulty) << '\n';
}

void CheckApexis(Map& tower, Creature& khadgar, uint8 race)
{
    LootPlayer traveler(KeepSession(tower, "Apexis collection"), tower, 361690 + race, khadgar.GetPosition());
    Prepare(traveler, race);
    traveler.SetRewardedQuest(race == RACE_ORC ? ReturnOffer : Task);
    traveler.SetRewardedQuest(Teron);
    auto const* quest = sQuestDataStore->GetQuestTemplate(Apexis);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives().front().ObjectID == Crystals &&
        quest->GetObjectives().front().Amount == 4986, "The original Apexis objective changed");
    traveler.ModifyCurrency(Crystals, 4985, false, true);
    Accept(traveler, khadgar, Apexis);
    Require(traveler.GetQuestStatus(Apexis) == QUEST_STATUS_INCOMPLETE && !CanStart(traveler, Eyes), "Apexis unlocked before 4986 crystals");
    Reward(traveler, khadgar, Apexis);
    Require(!traveler.GetQuestRewardStatus(Apexis) && traveler.GetCurrency(Crystals) == 4985, "An early reward consumed the held crystals");
    traveler.ModifyCurrency(Crystals, 1, false, true);
    Require(traveler.GetQuestStatus(Apexis) == QUEST_STATUS_COMPLETE && !CanStart(traveler, Eyes), "Apexis reached the wrong completion or handoff state");
    Reward(traveler, khadgar, Apexis);
    Require(traveler.GetQuestRewardStatus(Apexis) && !traveler.GetCurrency(Crystals), "Khadgar did not consume the real crystals");
    Accept(traveler, khadgar, Eyes);
    Require(traveler.IsActiveQuest(Eyes), "The rewarded crystal and blood quests did not unlock Eyes");
    std::cout << "PASS 36158 crystal threshold, turn-in and Eyes offer for race " << unsigned(race) << '\n';
}

void CheckCoreLoot()
{
    auto const* update = std::getenv("LEGION_RING_CORE_UPDATE");
    Require(update, "Missing released ring prerequisites migration");
    LoadRingCores(update, true);
    LoadBossLoot();
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing the restored questgiver");
    Map tower(Talador, 320, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, Khadgar, KhadgarSpawn));
    Require(khadgar, "Khadgar did not publish at the original placement");
    CheckApexis(tower, *khadgar, RACE_HUMAN);
    CheckApexis(tower, *khadgar, RACE_ORC);
    for (auto const& route : {Gugrokk, Yalnu})
    {
        size_t mode = 0;
        for (auto const difficulty : {DIFFICULTY_NORMAL, DIFFICULTY_HEROIC, DIFFICULTY_MYTHIC_DUNGEON, DIFFICULTY_MYTHIC_KEYSTONE})
            CheckBoss(tower, *khadgar, route, difficulty, mode++);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCoreLoot, false); }

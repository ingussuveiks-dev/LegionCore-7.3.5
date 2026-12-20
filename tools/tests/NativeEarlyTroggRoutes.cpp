#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "LootMgr.h"
#include "Memory.h"
#include "NPCPackets.h"
#include "QuestPackets.h"

struct EarlyTroggKillQueueTag { using Type = FunctionProcessor Unit::*; friend Type Access(EarlyTroggKillQueueTag); };
template struct FixtureAccess<EarlyTroggKillQueueTag, &Unit::m_Functions>;

namespace
{
constexpr uint32 HoldTheLine = 24469, WhatFor = 24470;
constexpr uint32 SouthGateReport = 13635, DefendTheLands = 26146, DecisiveStrike = 26148, Onward = 26176;
constexpr uint32 Joren = 37081, Rugelfuss = 1092, Kadrell = 1340;
constexpr uint32 RockjawInvader = 37070, RockjawGoon = 37073, Stonesplinter = 1161, Grawmug = 42230;
constexpr uint32 StatusReport = 60495;

void LoadEarlyTroggRoutes()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(13635,24469,24470,24471,26146,26148,26176)");
    LoadBarrensQuests(sql.c_str(), 7);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(84039,83987,83996,83997,84006,84007,84016,83740,83746,83747,95733,95734,95735,95743,95744,95745,95746,95748,95753,95754,95757,95759,95773,95940,96150)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13635,24469,24470,24471,26146,26148,26176)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(13635,24469,24470,24471,26146,26148,26176)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(1161,37070,37073,42230)");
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

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361190);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 96200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(96200);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361160000);
    HashMapHolder<Pet>::SetSize(400);
    sObjectMgr->LoadCreatures();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{0, {}}});
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
}

Creature& TroggActor(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original actor placement must be present");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "The original live actor did not publish");
    return *actor;
}

void OpenTroggOffers(LootPlayer& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void AcceptTroggQuest(LootPlayer& player, Creature const& actor, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestGiverGUID = actor.GetGUID();
    request.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
}

void RewardTroggQuest(LootPlayer& player, Creature const& actor, uint32 questId)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(questId);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = actor.GetGUID();
    reward.QuestID = questId;
    if (quest->m_rewChoiceItemsCount)
        reward.ItemChoiceID = quest->RewardChoiceItemId[0];
    else if (auto const* choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto const* item : *choices)
            if (player.CanSelectQuestPackageItem(item))
            {
                reward.ItemChoiceID = item->ItemID;
                break;
            }
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void FightTrogg(LootPlayer& player, Map& map, uint32 entry, uint32 spawn, bool petKill)
{
    auto& enemy = TroggActor(map, entry, spawn);
    Move(player, enemy.GetNearPosition(2.f, 0.f));
    enemy.SetLootRecipient(&player);
    enemy.LowerPlayerDamageReq(enemy.GetHealth());
    if (petKill)
    {
        LootPet pet(player, map);
        pet.*Access(CoinPetOwner{}) = true;
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "The final pet strike must have an eligible player owner");
        pet.Kill(&enemy, false);
    }
    else
        player.Kill(&enemy, false);
    (player.*Access(EarlyTroggKillQueueTag{})).Update(100);
    Require(!enemy.IsAlive(), "The native final strike did not kill the actual quest target");
}

void CheckColdridge()
{
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& giver = TroggActor(map, Joren, 84039);
    auto const start = giver.GetNearPosition(2.f, 0.f);
    LootPlayer player(KeepSession(map, "Coldridge dwarf"), map, 361150, start);
    PrepareVisitor(player, RACE_DWARF);
    player.SetLevel(1);
    player.GetSession()->SetServerControlledPlayer();
    Move(player, start);
    OpenTroggOffers(player, giver);
    if (!player.IsActiveQuest(HoldTheLine))
        AcceptTroggQuest(player, giver, HoldTheLine);
    AcceptTroggQuest(player, giver, WhatFor);
    Require(player.IsActiveQuest(HoldTheLine) && !player.IsActiveQuest(WhatFor), "Joren must open the first defence before its follow-up");
    auto const invaders = {83987u, 83996u, 83997u, 84006u, 84007u, 84016u};
    uint32 count = 0;
    for (uint32 spawn : invaders)
    {
        FightTrogg(player, map, RockjawInvader, spawn, count % 2);
        Require(player.GetQuestObjectiveData(HoldTheLine, RockjawInvader) == ++count, "Each original invader must count once");
    }
    Move(player, start);
    RewardTroggQuest(player, giver, HoldTheLine);
    RewardTroggQuest(player, giver, HoldTheLine);
    Require(player.GetQuestRewardStatus(HoldTheLine), "Joren must reward the six confirmed invaders");
    OpenTroggOffers(player, giver);
    if (!player.IsActiveQuest(WhatFor))
        AcceptTroggQuest(player, giver, WhatFor);
    Require(player.IsActiveQuest(WhatFor), "The released Goon follow-up did not open after finishing Hold the Line");
    for (uint32 spawn : {83740u, 83746u, 83747u})
        FightTrogg(player, map, RockjawGoon, spawn, true);
    Require(player.GetQuestObjectiveData(WhatFor, RockjawGoon) == 3, "The three native Goon kills must complete the follow-up");
    Move(player, start);
    RewardTroggQuest(player, giver, WhatFor);
    Require(player.GetQuestRewardStatus(WhatFor), "Joren must issue the existing Goon quest reward");
    std::cout << "PASS Coldridge first offer, six invaders, three Goon kills and both original rewards" << std::endl;
}

void CheckLochModan()
{
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& captain = TroggActor(map, Rugelfuss, 95733);
    auto const start = captain.GetNearPosition(2.f, 0.f);
    LootPlayer player(KeepSession(map, "Loch Modan defender"), map, 361151, start);
    PrepareVisitor(player, RACE_DWARF);
    player.SetLevel(10);
    player.GetSession()->SetServerControlledPlayer();
    Move(player, start);
    player.SetRewardedQuest(SouthGateReport);
    AcceptTroggQuest(player, captain, DecisiveStrike);
    Require(!player.IsActiveQuest(DecisiveStrike), "Grawmug's quest cannot bypass the valley defence prerequisite");
    AcceptTroggQuest(player, captain, DefendTheLands);
    Require(player.IsActiveQuest(DefendTheLands), "The original captain must offer the released Stonesplinter quest");
    uint32 count = 0;
    for (uint32 spawn : {95734u, 95735u, 95743u, 95744u, 95745u, 95746u, 95748u, 95753u, 95754u, 95757u, 95759u, 95773u})
    {
        FightTrogg(player, map, Stonesplinter, spawn, count % 2);
        Require(player.GetQuestObjectiveData(DefendTheLands, Stonesplinter) == ++count, "Each of the twelve valley kills must count once");
    }
    Move(player, start);
    RewardTroggQuest(player, captain, DefendTheLands);
    Require(player.GetQuestRewardStatus(DefendTheLands), "The captain must reward the completed valley defence");
    AcceptTroggQuest(player, captain, DecisiveStrike);
    Require(player.IsActiveQuest(DecisiveStrike) && !player.GetQuestObjectiveData(DecisiveStrike, Grawmug), "The current Grawmug objective must begin empty");
    RewardTroggQuest(player, captain, DecisiveStrike);
    Require(!player.GetQuestRewardStatus(DecisiveStrike), "The captain cannot reward the quest before the live Grawmug dies");
    FightTrogg(player, map, Grawmug, 95940, true);
    Require(player.GetQuestObjectiveData(DecisiveStrike, Grawmug) == 1, "The real Grawmug death must credit the player's accepted quest");
    Move(player, start);
    RewardTroggQuest(player, captain, DecisiveStrike);
    RewardTroggQuest(player, captain, DecisiveStrike);
    Require(player.GetQuestRewardStatus(DecisiveStrike), "Captain Rugelfuss must reward A Decisive Strike once");
    AcceptTroggQuest(player, captain, Onward);
    Require(player.IsActiveQuest(Onward) && player.GetItemCount(StatusReport) == 1, "The follow-up must issue the original status report once");
    auto& receiver = TroggActor(map, Kadrell, 96150);
    Move(player, receiver.GetNearPosition(2.f, 0.f));
    RewardTroggQuest(player, receiver, Onward);
    Require(player.GetQuestRewardStatus(Onward) && !player.GetItemCount(StatusReport), "Kadrell must accept and consume the real status report");
    std::cout << "PASS Loch Modan valley defence, actual Grawmug death, native report and Thelsamar handoff" << std::endl;
}

void CheckEarlyTroggRoutes()
{
    LoadEarlyTroggRoutes();
    CheckColdridge();
    CheckLochModan();
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEarlyTroggRoutes, false); }

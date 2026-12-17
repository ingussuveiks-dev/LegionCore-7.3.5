#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 Calen = 45528;
constexpr uint32 Verrall = 46413;
constexpr uint64 CalenSpawn = 14620003;
constexpr uint64 VerrallSpawn = 14620004;

Creature* FindActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    if (!placement || placement->mapid != map.GetId() || placement->id != entry)
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
}

Creature& Receiver(Map& map, uint32 entry, uint64 spawn, uint32 expectedArea)
{
    Creature* actor = FindActor(map, entry, spawn);
    Require(actor && actor->HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER), "Restored receiver did not spawn with questgiver flag");
    uint32 zone, area;
    map.GetZoneAndAreaId(zone, area, actor->GetPositionX(), actor->GetPositionY(), actor->GetPositionZ());
    if (zone != 4922 || area != expectedArea)
        throw std::runtime_error("Receiver position resolves to " + std::to_string(zone) + "/" + std::to_string(area));
    return *actor;
}

void Greet(Player& player, Creature& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckWarmWelcome(Map& map, Creature& calen, uint32 quest, uint32 giverEntry, uint64 giverSpawn, uint8 race)
{
    Creature* giver = FindActor(map, giverEntry, giverSpawn);
    Require(giver, "Faction questgiver did not enter the Twilight Highlands");
    LootPlayer player(KeepSession(map, "Warm Welcome"), map, race, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Original faction offer did not activate");
    Reward(player, calen, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Remote Calen reward accepted an unmet objective");
    Move(player, calen.GetPosition());
    Greet(player, calen);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The original Calen gossip did not apply Lirastrasza credit");
    Greet(player, calen);
    Require(player.GetQuestObjectiveData(quest, 45708) == 1, "Repeated Calen gossip duplicated the objective");
    Reward(player, calen, quest);
    Require(player.GetQuestRewardStatus(quest), "Calen did not reward the original quest");
    Accept(player, calen, 27504);
    Require(player.IsActiveQuest(27504), "Calen did not offer Even Dragons Bleed");
    std::cout << "PASS original Calen gossip, turn-in and follow-up for " << quest << '\n';
}

void CheckDelivery(Map& map, uint32 quest, uint8 race, uint32 giverEntry, uint64 giverSpawn, Creature& receiver, uint32 previous)
{
    Creature* giver = FindActor(map, giverEntry, giverSpawn);
    Require(giver, "The quest's original delivery giver is missing");
    LootPlayer player(KeepSession(map, "Highlands delivery"), map, race, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    if (previous)
    {
        Accept(player, *giver, quest);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "Dispatch bypassed its prerequisite");
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(previous);
    }
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The original quest delivery was not offered");
    Reward(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "Quest was rewarded at its starting point");
    Move(player, receiver.GetPosition());
    Require(player.IsWithinLOSInMap(&receiver), "The restored receiver cannot be reached at its recorded position");
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest), "The original receiver did not award the travel quest");
    std::cout << "PASS original delivery and turn-in quest=" << quest << " race=" << uint32(race) << '\n';
}

void CheckHighlands()
{
    std::string quests =
#include "NativeAshranReportingQuests.inc"
        ;
    quests.replace(quests.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27485,27486,27504,27505,27564,27660)");
    LoadBarrensQuests(quests.c_str(), 6);
    // The full world loader registers incoming NextQuestID rows as OR prerequisites.
    auto incoming = WorldDatabase.Query("SELECT ID FROM quest_template_addon WHERE NextQuestID=27504 ORDER BY ID");
    Require(incoming && incoming->GetRowCount() == 2, "Both faction handoffs to Even Dragons Bleed are required");
    do
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(27504))->prevQuests.push_back(incoming->Fetch()[0].GetUInt32());
    while (incoming->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(153431,153772,154342,192002,14620003,14620004)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27485,27486,27504,27564,27660)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27485,27486,27504,27564,27660)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=45528");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14620100);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0, {}}});
    Map map(0, 301, 0, DIFFICULTY_NONE);
    if (std::getenv("HIGHLANDS_RECEIVERS_BASELINE"))
    {
        Require(!FindActor(map, Calen, CalenSpawn) && !FindActor(map, Verrall, VerrallSpawn), "Baseline already contains the repaired receivers");
        Require(sObjectMgr->GetCreatureTemplate(Calen)->AIName.empty(), "Baseline already enables Calen's SmartAI");
        std::cout << "EXPECTED COUNTERFACTUAL all four original quest relations lack their world receivers\n";
        return;
    }
    Creature& calen = Receiver(map, Calen, CalenSpawn, 5155);
    Require(dynamic_cast<SmartAI*>(calen.AI()), "Restored Calen lost the original SmartAI gossip");
    Creature& verrall = Receiver(map, Verrall, VerrallSpawn, 5563);
    CheckWarmWelcome(map, calen, 27485, 48265, 153772, RACE_HUMAN);
    CheckWarmWelcome(map, calen, 27486, 48264, 153431, RACE_ORC);
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        CheckDelivery(map, 27564, race, 45522, 154342, calen, 27505);
        CheckDelivery(map, 27660, race, 46242, 192002, verrall, 0);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHighlands, false); }
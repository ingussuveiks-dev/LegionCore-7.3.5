#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTriggerData.h"
#include "GroupMgr.h"
#include "MiscPackets.h"
#include <cstdlib>

void AddSC_areatrigger_scripts();

namespace
{
constexpr uint32 OurBoys = 27338, Scout = 27341, Landgrab = 27366, BirdDown = 27514, Roots = 27515;
constexpr uint32 ScoutTrigger = 6245, HordeTrigger = 6304, HordeScout = 27610, Marine = 45175;
constexpr uint32 EarlierReward = 28599;

Creature& PlacedActor(Map& map, uint32 spawn, uint32 entry)
{
    auto* data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->id == entry && data->mapid == 0, "Original Twilight Shores spawn missing");
    map.LoadGrid(data->posX, data->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, spawn));
    Require(actor && actor->IsAlive(), "Original Twilight Shores actor did not publish");
    return *actor;
}

bool MenuHas(Player& player, Creature const& giver, uint32 quest)
{
    player.PrepareQuestMenu(giver.GetGUID());
    return player.PlayerTalkClass->GetQuestMenu().HasItem(quest);
}

void SendArrival(Player& player, uint32 trigger, bool entered)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = trigger;
    packet.Entered = entered;
    player.GetSession()->HandleAreaTrigger(packet);
}

Position AllianceArrival()
{
    auto const* trigger = sAreaTriggerStore.LookupEntry(ScoutTrigger);
    Require(trigger && trigger->ContinentID == 0, "Original Alliance trigger is missing");
    float x = 77.47f;
    float y = 65.24f;
    sDB2Manager.Zone2MapCoordinates(x, y, 4922);
    return {x, y, trigger->Pos.Z + 5.0f};
}

void CheckScouting(LootPlayer& player, Creature& emry, bool retry)
{
    SendArrival(player, ScoutTrigger, true);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "Distant entry awarded scouting");
    Move(player, AllianceArrival());
    Require(player.IsInAreaTriggerRadius(ScoutTrigger) && !player.IsInAreaTriggerRadius(HordeTrigger),
        "The historical Alliance approach must resolve to the original Alliance box");
    SendArrival(player, ScoutTrigger, false);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "A leave packet awarded scouting");
    bool const wasPvp = player.IsPvP();
    player.AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    SendArrival(player, ScoutTrigger, true);
    SendArrival(player, ScoutTrigger, true);
    player.RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_COMPLETE && player.IsPvP() == wasPvp,
        "Actual arrival must finish scouting without changing PvP state");
    Move(player, emry.GetPosition());
    if (retry)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(Scout);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Accept(player, emry, Scout);
        Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "A second attempt inherited the discarded arrival");
        Move(player, AllianceArrival());
        SendArrival(player, ScoutTrigger, true);
        Move(player, emry.GetPosition());
        Require(player.GetQuestStatus(Scout) == QUEST_STATUS_COMPLETE, "Returning did not credit the new attempt");
    }
}

void BeginShore(LootPlayer& player, Creature& kurdran, Creature& emry)
{
    Move(player, emry.GetPosition());
    Require(!MenuHas(player, emry, Scout) && !MenuHas(player, emry, Landgrab), "Emry offered assignments before the handoff");
    Accept(player, emry, Scout);
    Accept(player, emry, Landgrab);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_NONE && player.GetQuestStatus(Landgrab) == QUEST_STATUS_NONE,
        "A direct request bypassed the handoff");

    // The test starts after the Highbank keep handoff.
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(EarlierReward);
    Move(player, kurdran.GetPosition());
    Accept(player, kurdran, OurBoys);
    Require(player.GetQuestStatus(OurBoys) == QUEST_STATUS_COMPLETE, "Kurdran did not offer Our Boys on the Shore");
    Move(player, emry.GetPosition());
    Require(!MenuHas(player, emry, Scout) && !MenuHas(player, emry, Landgrab), "An unclaimed handoff opened Emry's assignments");
    Reward(player, emry, OurBoys);
    Require(player.GetQuestRewardStatus(OurBoys), "Emry did not reward the original handoff");
    Require(MenuHas(player, emry, Scout) && MenuHas(player, emry, Landgrab), "Emry did not offer both parallel assignments");
    Accept(player, emry, Scout);
    Accept(player, emry, Landgrab);
    Require(player.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(Landgrab) == QUEST_STATUS_INCOMPLETE,
        "Emry did not admit both assignments");
}

class ShorePet : public LootPet
{
public:
    ShorePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void FinishLandgrab(Map& map, LootPlayer& killer, LootPlayer* member = nullptr)
{
    Move(killer, PlacedActor(map, 154464, Marine).GetPosition());
    ShorePet pet(killer, map);
    for (uint32 spawn = 154464; spawn <= 154475; ++spawn)
    {
        auto& marine = PlacedActor(map, spawn, Marine);
        Move(killer, marine.GetPosition());
        if (member)
            Move(*member, marine.GetPosition());
        Unit& attacker = spawn % 2 ? static_cast<Unit&>(pet) : static_cast<Unit&>(killer);
        attacker.DealDamage(&marine, std::max(marine.GetHealth(), marine.GetHealth(&attacker)));
        Require(!marine.IsAlive(), "Original Axebite Marine did not die");
        killer.Unit::Update(100);
        if (member)
            member->Unit::Update(100);
        int32 const count = spawn - 154463;
        Require(killer.GetQuestObjectiveData(Landgrab, Marine) == count &&
            (!member || member->GetQuestObjectiveData(Landgrab, Marine) == count),
            "The native player or pet kill did not award marine credit");
    }
}

void CheckBirdDown(LootPlayer& player, Creature& emry, Creature& thordun, uint32 rewarded)
{
    auto* bird = sQuestDataStore->GetQuestTemplate(BirdDown);
    Require(player.GetNextQuest(emry.GetGUID(), sQuestDataStore->GetQuestTemplate(rewarded)) == bird &&
        player.CanTakeQuest(bird, false) && MenuHas(player, emry, BirdDown),
        "The normal reward follow-up and Emry menu must offer Bird Down after either reward");
    Accept(player, emry, BirdDown);
    Require(player.GetQuestStatus(BirdDown) == QUEST_STATUS_COMPLETE, "Emry did not admit the original breadcrumb");
    Reward(player, emry, BirdDown);
    Require(!player.GetQuestRewardStatus(BirdDown), "Emry incorrectly rewarded a quest that ends with Thordun");
    Move(player, thordun.GetPosition());
    Reward(player, thordun, BirdDown);
    Require(player.GetQuestRewardStatus(BirdDown) && MenuHas(player, thordun, Roots),
        "Thordun did not reward Bird Down and offer Roots");
    Accept(player, thordun, Roots);
    Require(player.GetQuestStatus(Roots) == QUEST_STATUS_INCOMPLETE, "Thordun did not admit Roots");
}

void LoadShoreData()
{
    LoadBarrensQuests(
#include "NativeAllianceShore.inc"
        , 9);
    // Replay the live loader's two independent graph fields for the restricted quest set.
    auto rows = WorldDatabase.Query("SELECT a.ID,a.NextQuestID,q.RewardNextQuest,a.SpecialFlags "
        "FROM quest_template_addon a JOIN quest_template q ON q.ID=a.ID "
        "WHERE a.ID IN(27338,27341,27366,27514,27515,27607,27610,28599,28598)");
    Require(rows && rows->GetRowCount() == 9, "Original Twilight Shores addons are missing");
    do
    {
        auto fields = rows->Fetch();
        auto const id = fields[0].GetUInt32();
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[1].GetUInt32())))
            next->prevQuests.push_back(id);
        if (auto* next = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[2].GetUInt32())))
            next->prevChainQuests.push_back(id);
        if (fields[3].GetUInt32() & QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT)
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
    } while (rows->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=0 "
        "AND (guid IN(153766,153773,154498) OR guid BETWEEN 154464 AND 154475)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27338,27341,27366,27514,27515)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(27338,27341,27366,27514,27515)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(6245,6304)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(27338,27341,27366,27514,27515,27610)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_areatrigger_scripts();
    sScriptMgr->SwapScriptContext(true);
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 155000);
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=45175";
    (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    loot = original;
    Require(LootTemplates_Creature.GetLootFor(Marine), "Original marine loot did not load");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

void CheckShore()
{
    LoadShoreData();
    Map map(0, 320, 0, DIFFICULTY_NONE);
    auto& emry = PlacedActor(map, 153773, 45169);
    auto& kurdran = PlacedActor(map, 153766, 45167);
    auto& thordun = PlacedActor(map, 154498, 45172);
    LootPlayer first(KeepSession(map, "Alliance scout"), map, 324, emry.GetPosition());
    PrepareVisitor(first, RACE_HUMAN);
    first.SetLevel(110);
    if (std::getenv("ALLIANCE_SHORE_BASELINE"))
    {
        Accept(first, emry, Scout);
        Accept(first, emry, Landgrab);
        Require(first.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE && first.GetQuestStatus(Landgrab) == QUEST_STATUS_INCOMPLETE,
            "Original data did not reproduce premature offers");
        Move(first, AllianceArrival());
        SendArrival(first, ScoutTrigger, true);
        Require(first.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "Original data did not reproduce missing scouting credit");
        FinishLandgrab(map, first);
        Move(first, emry.GetPosition());
        Reward(first, emry, Landgrab);
        Require(first.GetQuestRewardStatus(Landgrab) && !MenuHas(first, emry, BirdDown),
            "Original binary did not reproduce the sibling quest blocking Bird Down");
        std::cout << "PASS expected counterfactual: premature offers, missing arrival and blocked Bird Down\n";
        return;
    }

    LootPlayer second(KeepSession(map, "Alliance shore fighter"), map, 325, emry.GetPosition());
    LootPlayer horde(KeepSession(map, "Horde scout"), map, 326, emry.GetPosition());
    PrepareVisitor(second, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    second.SetLevel(110);
    horde.SetLevel(110);
    BeginShore(first, kurdran, emry);
    BeginShore(second, kurdran, emry);
    Accept(horde, emry, Scout);
    Require(horde.GetQuestStatus(Scout) == QUEST_STATUS_NONE, "Emry admitted a Horde player");
    horde.AddQuest(sQuestDataStore->GetQuestTemplate(HordeScout), nullptr);
    Move(horde, AllianceArrival());
    SendArrival(horde, ScoutTrigger, true);
    Require(horde.GetQuestStatus(HordeScout) == QUEST_STATUS_INCOMPLETE, "Alliance trigger credited Horde scouting");
    auto const* hordeTrigger = sAreaTriggerStore.LookupEntry(HordeTrigger);
    Require(hordeTrigger && sAreaTriggerDataStore->GetAreaTriggerScriptId(HordeTrigger), "The existing Horde trigger is missing");
    Position const hordeArrival{hordeTrigger->Pos.X, hordeTrigger->Pos.Y, hordeTrigger->Pos.Z};
    Move(horde, hordeArrival);
    SendArrival(horde, HordeTrigger, true);
    Require(horde.GetQuestStatus(HordeScout) == QUEST_STATUS_COMPLETE, "The existing Horde route regressed");
    Move(second, hordeArrival);
    SendArrival(second, HordeTrigger, true);
    Require(second.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE, "Horde trigger credited Alliance scouting");
    Move(second, emry.GetPosition());

    CheckScouting(first, emry, true);
    Require(second.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE && !MenuHas(first, emry, BirdDown),
        "Scouting must be personal and the reward must be claimed before Bird Down");
    Reward(first, emry, Scout);
    Require(first.GetQuestRewardStatus(Scout) && first.GetQuestStatus(Landgrab) == QUEST_STATUS_INCOMPLETE,
        "Emry did not reward scouting independently");
    CheckBirdDown(first, emry, thordun, Scout);

    first.SetName("ShoreScout");
    second.SetName("ShoreFighter");
    for (auto* player : {&first, &second})
        sWorld->AddCharacterInfo(player->GetGUID(), player->GetSession()->GetAccountId(), player->GetName(),
            GENDER_MALE, player->getRace(), player->getClass(), player->getLevel());
    auto group = std::make_unique<Group>();
    Require(group->Create(&second), "The test party did not form");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&first), "The test scout did not join the marine group");
    FinishLandgrab(map, second, &first);
    Move(first, emry.GetPosition());
    Reward(first, emry, Landgrab);
    Require(first.GetQuestRewardStatus(Landgrab), "The retained Landgrab log did not reward after Bird Down");
    Move(second, emry.GetPosition());
    Require(!MenuHas(second, emry, BirdDown), "An unclaimed Landgrab reward opened Bird Down");
    Reward(second, emry, Landgrab);
    Require(second.GetQuestRewardStatus(Landgrab) && second.GetQuestStatus(Scout) == QUEST_STATUS_INCOMPLETE,
        "Emry did not reward Landgrab independently");
    CheckBirdDown(second, emry, thordun, Landgrab);
    Move(second, emry.GetPosition());
    CheckScouting(second, emry, false);
    Reward(second, emry, Scout);
    Require(second.GetQuestRewardStatus(Scout), "The retained scouting log did not reward after Bird Down");
    std::cout << "PASS Emry handoff, faction-specific arrival and both paths to Bird Down and Roots\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckShore, false); }

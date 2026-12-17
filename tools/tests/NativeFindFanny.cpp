#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Config.h"
#include "QuestObjectScope.h"

void AddSC_glopgut_rescue();

namespace
{
constexpr uint32 MapId = 0, Zone = 4922, Area = 5639, Quest = 28378, Credit = 48489;
constexpr uint32 Fanny = 48499, Keegan = 48500, OgreBashin = 28379, Bachelorette = 28407;
Position const Cave{-3255.f, -4292.f, 160.12f, 4.71f};
Position const Outside{-3376.83f, -4443.67f, 171.93f, 0.f};

Creature* CaveActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    if (!spawn || spawn->id != entry || spawn->mapid != MapId)
        return nullptr;
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
}

Creature* PrivateActor(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() &&
            actor->HasQuestObjectScope() && !actor->IsQuestObjectExpired() && actor->ToTempSummon()->GetSummonerGUID() == player.GetGUID())
            return actor;
    return nullptr;
}

void Visit(LootPlayer& player, Creature& fanny)
{
    Move(player, Cave);
    player.UpdateZone(Zone, Area);
    fanny.AI()->MoveInLineOfSight_Safe(&player);
}

void Advance(Creature& actor, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time && !actor.IsDespawn(); elapsed += 100)
        actor.Update(100);
}

void CheckFanny()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(28377,28378,28379,28407)");
    LoadBarrensQuests(sql.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(154287,14620018)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE id=48472 AND quest IN(28378,28379,28407)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE id=48472 AND quest IN(28377,28378,28379)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(28378,28407)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_glopgut_rescue();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146900000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sAchievementMgr->LoadCriteriaList();
    std::unordered_map<uint32, std::vector<uint32>> maps{{MapId,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    auto map = std::make_unique<Map>(MapId, 321, 0, DIFFICULTY_NONE);
    auto colin = CaveActor(*map, 48472, 154287);
    Require(colin, "Glopgut Colin is missing");
    LootPlayer player(KeepSession(*map, "Glopgut visitor"), *map, 81, Outside);
    LootPlayer partner(KeepSession(*map, "Glopgut partner"), *map, 82, Outside);
    LootPlayer horde(KeepSession(*map, "Glopgut Horde"), *map, 83, Outside);
    PrepareVisitor(player, RACE_HUMAN);
    PrepareVisitor(partner, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    for (auto visitor : {&player, &partner, &horde})
        visitor->SetLevel(90);

    auto fanny = CaveActor(*map, Fanny, 14620018);
    if (baseline)
    {
        Accept(player, *colin, Quest);
        Require(player.IsActiveQuest(Quest) && !fanny && !PrivateActor(player, Fanny),
            "The original acceptance and missing cave rescue were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Colin offered Find Fanny before its predecessor and there was no Fanny in the cave\n";
        return;
    }

    Accept(player, *colin, Quest);
    Require(!player.IsActiveQuest(Quest), "Colin admitted a player before Rescue at Glopgut Hollow");
    for (auto visitor : {&player, &partner, &horde})
    {
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(28377);
        Accept(*visitor, *colin, Quest);
    }
    Require(player.IsActiveQuest(Quest) && partner.IsActiveQuest(Quest) && !horde.IsActiveQuest(Quest), "The original admission failed");
    Require(fanny && fanny->IsAIEnabled, "Fanny's original cave actor was absent");
    fanny->AI()->MoveInLineOfSight_Safe(&player);
    Require(!PrivateActor(player, Fanny), "A player outside the cave started the rescue");
    Visit(horde, *fanny);
    Require(!PrivateActor(horde, Fanny), "A Horde visitor triggered the rescue");
    Visit(player, *fanny);
    auto story = PrivateActor(player, Fanny);
    auto keegan = PrivateActor(player, Keegan);
    Require(story && keegan && !horde.canSeeOrDetect(story), "The matching private story actors were not present");
    Visit(player, *fanny);
    Require(PrivateActor(player, Fanny) == story && player.GetSummonList(Fanny)->size() == 1, "Re-entry duplicated Fanny");
    Visit(partner, *fanny);
    auto interrupted = PrivateActor(partner, Fanny);
    Require(interrupted && interrupted != story && !partner.canSeeOrDetect(story), "A second player inherited the first rescue");
    Move(partner, Outside);
    Advance(*interrupted, 1000);
    Require(!PrivateActor(partner, Fanny) && !partner.GetQuestObjectiveData(Quest,Credit), "Leaving the cave awarded or retained the rescue");
    Visit(partner, *fanny);
    auto retry = PrivateActor(partner, Fanny);
    Require(retry && retry != interrupted, "Re-entry did not start a fresh rescue");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = partner.FindQuestSlot(Quest);
    partner.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!partner.IsActiveQuest(Quest) && !PrivateActor(partner, Fanny), "Abandoning left a private rescue active");
    Move(partner, Outside);
    Accept(partner, *colin, Quest);
    Visit(partner, *fanny);
    auto partnerStory = PrivateActor(partner, Fanny);
    Require(partnerStory && partnerStory != retry, "Reaccepting inherited the prior quest attempt");

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(28378, 0);
    for (auto member : {&player, &partner})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        member->SetGroup(&party, 0);
    }
    sGroupMgr->AddGroup(&party);

    Advance(*story, 3000);
    Require(!player.GetQuestObjectiveData(Quest,Credit), "Approaching Fanny credited the rescue before the conversation finished");
    Advance(*story, 14000);
    Tick(player, 400);
    bool const firstWitnessOnly = !partner.GetQuestObjectiveData(Quest,Credit) && !horde.GetQuestObjectiveData(Quest,Credit);
    Advance(*partnerStory, 17000);
    Tick(partner, 400);
    for (auto member : {&player, &partner})
        member->SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&party);
    Require(player.GetQuestObjectiveData(Quest,Credit) == 1 && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE,
        "Fanny's actual cave departure did not record the rescue");
    Require(firstWitnessOnly && partner.GetQuestObjectiveData(Quest,Credit) == 1,
        "Party proximity replaced an individual rescue or prevented its completion");
    Advance(*story, 4000);
    Require(!PrivateActor(player,Fanny) && !PrivateActor(player,Keegan), "The rescue actors remained after their departure");
    Move(player, Outside);
    Reward(player, *colin, Quest);
    Accept(player, *colin, Bachelorette);
    Require(player.GetQuestRewardStatus(Quest) && !player.IsActiveQuest(Bachelorette),
        "The original turn-in or the follow-up's second prerequisite was lost");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(OgreBashin);
    Accept(player, *colin, Bachelorette);
    Require(player.IsActiveQuest(Bachelorette), "Colin did not offer The Bachelorette after both prerequisites");
    std::cout << "PASS original rescue admission, private cave scene, interruption and reacceptance, individual credit in a party, reward and next offer\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFanny, false); }

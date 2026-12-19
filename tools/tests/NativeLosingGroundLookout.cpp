#define main ClutchLootProbeMain
#include "NativeClutchAndRavasaurLoot.cpp"
#undef main
#include "CreatureTextMgr.h"
#include "GroupMgr.h"
#include "../../src/server/scripts/EasternKingdoms/vashjir_losing_ground.h"

namespace
{
void LoadLosingGroundLookouts(char const* migration)
{
    std::string const quests = "(25755,25892,25893,25966,25967,25968)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(160842,161002,161003,161693,161905,161907)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE entry IN(39881,40642,40917,40919,41160,41436,41484,41562,41779)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=13 AND SourceEntry=77292)").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(41562,41779)");
    if (migration)
    {
        for (char const* table : {"creature_template", "creature_text"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The lookout regression only writes to connection-local fixtures");
        }
        WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID,Text(64))");
        std::ifstream contents(migration);
        Require(bool(contents), "The lookout migration could not be opened");
        for (std::string statement; std::getline(contents, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        RegisterCreatureAI(npc_vashjir_injured_lookout);
        sScriptMgr->SwapScriptContext(true);
    }
}

void ApproachLookout(LootPlayer& player, Creature& lookout, float east = 0.f)
{
    auto place = lookout.GetPosition();
    place.m_positionZ += 1.f;
    place.m_positionX += east;
    Move(player, place);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    lookout.AI()->MoveInLineOfSight_Safe(&player);
}

void CheckLosingGroundLookouts()
{
    char const* migration = std::getenv("LEGION_LOSING_GROUND_LOOKOUT_MIGRATION");
    LoadLosingGroundLookouts(migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    uint32 const quest = horde ? 25967 : 25892;
    uint32 const vision = horde ? 25966 : 25755;
    uint32 const next = horde ? 25968 : 25893;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& speaker = horde ? Actor(map, 40919, 161907) : Actor(map, 39881, 161905);
    auto& alliance = Actor(map, 41562, 161002);
    auto& hordeLookout = Actor(map, 41779, 161003);
    Creature& lookout = horde ? hordeLookout : alliance;
    Creature& wrong = horde ? alliance : hordeLookout;
    auto& end = horde ? Actor(map, 40917, 161693) : Actor(map, 40642, 160842);
    LootPlayer player(KeepSession(map, "Vashj'ir forward lookout"), map, 6601996, speaker.GetPosition());
    auto const race = horde ? RACE_ORC : RACE_HUMAN;
    PrepareVisitor(player, race);
    player.SetLevel(82);
    Accept(player, speaker, quest);
    Require(!player.IsActiveQuest(quest), "The current native quest started before the real second vision reward");
    player.SetRewardedQuest(vision);
    Accept(player, speaker, quest);
    Require(player.IsActiveQuest(quest), "The current native quest did not start after the second vision reward state");

    if (!migration)
    {
        ApproachLookout(player, lookout);
        Require(lookout.IsWithinLOSInMap(&player) && !player.GetQuestObjectiveData(quest, lookout.GetEntry()),
            "The baseline needs the absent forward post report from its authentic lookout");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL the reachable original injured lookout did not report the attack or give progress\n";
        return;
    }

    ApproachLookout(player, wrong);
    ApproachLookout(player, lookout, 55.f);
    Require(!player.GetQuestObjectiveData(quest, lookout.GetEntry()), "The wrong actor or distant approach advanced Losing Ground");
    {
        CollectionPet scout(player, map);
        scout.Relocate(lookout.GetPosition());
        lookout.AI()->MoveInLineOfSight_Safe(&scout);
        Require(!player.GetQuestObjectiveData(quest, lookout.GetEntry()), "A pet triggered the personal lookout report for its absent owner");
    }

    LootPlayer companion(KeepSession(map, "Vashj'ir lookout group member"), map, 6601997, speaker.GetPosition());
    PrepareVisitor(companion, race);
    companion.SetLevel(82);
    companion.SetRewardedQuest(vision);
    Accept(companion, speaker, quest);
    Require(companion.IsActiveQuest(quest), "The companion is not eligible for their separate report");
    ApproachLookout(companion, lookout, 55.f);

    auto removeGroup = [&player, &companion](Group* group)
    {
        player.SetGroup(nullptr);
        companion.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
    for (LootPlayer* member : {&player, &companion})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        member->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());

    ApproachLookout(player, lookout);
    ApproachLookout(player, lookout);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, lookout.GetEntry()) == 1 &&
        !companion.GetQuestObjectiveData(quest, lookout.GetEntry()), "The native lookout report was missing, repeated, or leaked to the distant companion");
    ApproachLookout(companion, lookout);
    Require(companion.GetQuestObjectiveData(quest, lookout.GetEntry()) == 1, "The shared lookout consumed another player's chance to hear their own report");
    Move(player, end.GetPosition());
    Reward(player, end, quest);
    Accept(player, end, next);
    Require(player.GetQuestRewardStatus(quest) && player.IsActiveQuest(next), "The routed lookout did not lead to the real faction reward and Desperate Plan");
    player.GetSession()->SetPlayer(nullptr);
    companion.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS real faction lookout, foot approach, exact private progress and faction reward before Desperate Plan\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLosingGroundLookouts, false); }

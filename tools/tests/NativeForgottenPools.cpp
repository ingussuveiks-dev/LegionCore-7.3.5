#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTriggerData.h"
#include "MiscPackets.h"
#include <fstream>

void AddSC_areatrigger_scripts();

namespace
{
constexpr uint32 Explore = 870;
constexpr uint32 FollowUp = 13988;
constexpr uint32 PoolTrigger = 216;

void LoadPools(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(870,886,13988)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry=886");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=87126");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE id=3448 AND quest IN(870,13988)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE id=3448 AND quest=870");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_questender SELECT * FROM legion_world.areatrigger_questender WHERE id=216 AND quest=870");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry=216");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=216 AND source_type=2");
    if (!baseline)
    {
        auto migration = std::getenv("LEGION_FORGOTTEN_POOLS_MIGRATION");
        Require(migration, "A staged Forgotten Pools migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the Forgotten Pools migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(870,886,13988)");
    LoadBarrensQuests(query.c_str(), 3);
    auto links = WorldDatabase.Query("SELECT ID,NextQuestID,SpecialFlags FROM quest_template_addon WHERE ID IN(870,886,13988)");
    Require(links && links->GetRowCount() == 3, "The original pools route is required");
    do
    {
        auto* fields = links->Fetch();
        uint32 const id = fields[0].GetUInt32();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->SetSpecialFlag(fields[2].GetUInt32());
        if (uint32 next = fields[1].GetUInt32(); next == Explore || next == FollowUp)
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(next))->prevQuests.push_back(int32(id));
    } while (links->NextRow());

    auto scripts = WorldDatabase.Query("SELECT ScriptName FROM areatrigger_scripts WHERE entry=216");
    Require(scripts && scripts->Fetch()[0].GetString() == (baseline ? "SmartTrigger" : "at_quest_arrival"), "Unexpected original trigger binding");
    auto legacy = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=216 AND source_type=2 AND action_type=15");
    Require(legacy && legacy->Fetch()[0].GetUInt64() == (baseline ? 1u : 0u), "The legacy credit must only remain in the baseline");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 87127);
    sObjectMgr->LoadCreatures();
    sAreaTriggerDataStore->LoadQuestAreaTriggers();
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_areatrigger_scripts();
        sScriptMgr->SwapScriptContext(true);
        sAreaTriggerDataStore->LoadAreaTriggerScripts();
        uint32 const scriptId = sObjectMgr->GetScriptId("at_quest_arrival");
        Require(scriptId && sAreaTriggerDataStore->GetAreaTriggerScriptId(PoolTrigger) == scriptId,
            "The authored trigger did not load the native arrival script");
    }
}

void CheckPools()
{
    bool const baseline = std::getenv("LEGION_FORGOTTEN_POOLS_BASELINE") != nullptr;
    LoadPools(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* tonga = Spawn(map, 3448, 87126);
    LootPlayer player(KeepSession(map, "Forgotten Pools native probe"), map, 6601500, tonga->GetPosition());
    PrepareVisitor(player, RACE_TAUREN);
    player.SetLevel(18);
    Accept(player, *tonga, Explore);
    if (baseline)
    {
        Require(!player.IsActiveQuest(Explore), "The original pool exploration admission block did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL Tonga still requires retired 886\n";
    }
    else
    {
        auto* quest = sQuestDataStore->GetQuestTemplate(Explore);
        Require(quest->GetObjectives().size() == 1, "Expected one exploration objective");
        auto const& objective = quest->GetObjectives().front();
        Require(objective.ID == 254343 && objective.Type == QUEST_OBJECTIVE_AREATRIGGER &&
            player.GetQuestStatus(Explore) == QUEST_STATUS_INCOMPLETE && !player.HasQuestObjectiveComplete(quest, objective),
            "Acceptance must wait for actual exploration");
        auto const* trigger = sAreaTriggerStore.LookupEntry(PoolTrigger);
        Require(trigger && trigger->ContinentID == map.GetId(), "The original Barrens exploration volume is missing");
        LootPlayer legacy(KeepSession(map, "Forgotten Pools old complete record"), map, 6601501, tonga->GetPosition());
        PrepareVisitor(legacy, RACE_TAUREN);
        legacy.SetLevel(18);
        Accept(legacy, *tonga, Explore);
        legacy.CompleteQuest(Explore);
        Reward(legacy, *tonga, Explore);
        Require(legacy.GetQuestStatus(Explore) == QUEST_STATUS_COMPLETE && !legacy.GetQuestRewardStatus(Explore) &&
            !legacy.HasQuestObjectiveComplete(quest, objective), "A legacy complete slot without exploration must not reward");
        auto traverse = [&](bool entered)
        {
            WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
            packet.AreaTriggerID = PoolTrigger;
            packet.Entered = entered;
            player.GetSession()->HandleAreaTrigger(packet);
        };
        traverse(true);
        Require(player.GetQuestStatus(Explore) == QUEST_STATUS_INCOMPLETE, "Tonga's location cannot satisfy the pools exploration");
        Move(player, Position(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z));
        Require(player.IsInAreaTriggerRadius(trigger), "Could not reach the native exploration volume");
        traverse(false);
        Require(player.GetQuestStatus(Explore) == QUEST_STATUS_INCOMPLETE, "Leaving the pools must not award first exploration");
        traverse(true);
        traverse(true);
        Require(player.GetQuestStatus(Explore) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, objective.StorageIndex) == 1,
            "The authored pool entry must award exactly one exploration objective");
        Move(player, tonga->GetPosition());
        Reward(player, *tonga, Explore);
        Require(player.GetQuestRewardStatus(Explore), "Tonga did not reward real exploration");
        Accept(player, *tonga, FollowUp);
        Require(player.GetQuestStatus(FollowUp) == QUEST_STATUS_INCOMPLETE, "A Growing Problem was unavailable after the exploration reward");
        Move(legacy, Position(trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z));
        WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
        packet.AreaTriggerID = PoolTrigger;
        packet.Entered = true;
        legacy.GetSession()->HandleAreaTrigger(packet);
        Move(legacy, tonga->GetPosition());
        Reward(legacy, *tonga, Explore);
        Require(legacy.GetQuestRewardStatus(Explore), "A real arrival must recover an old complete slot");
        legacy.GetSession()->SetPlayer(nullptr);
        std::cout << "PASS Tonga offer, real pools volume, one exploration objective, reward and follow-up\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPools, false); }

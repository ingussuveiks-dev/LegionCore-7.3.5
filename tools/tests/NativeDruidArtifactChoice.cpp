#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MiscPackets.h"
#include "SmartScriptMgr.h"

void AddSC_class_hall_artifact_onboarding();

namespace
{
constexpr uint32 Legion = 1220, Hall = 7846, Circle = 8076, Rensar = 101195, Menu = 19156;
constexpr uint32 Dreamgrove = 40645, Legend = 40646, Choice = 247;

struct Route { uint32 Response, Chosen, Start, Finale, Item; uint8 Race; };
constexpr Route Routes[] = {
    {529, 40781, 40783, 40838, 128858, RACE_NIGHTELF},
    {530, 40701, 42428, 42430, 128860, RACE_TAUREN},
    {531, 40702, 41468, 40647, 128821, RACE_WORGEN},
    {545, 40703, 40649, 41689, 128306, RACE_TROLL}
};

void LoadChoice(bool baseline)
{
    LoadBarrensQuests(
#include "NativeDruidArtifactChoice.inc"
        , 14);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=340039");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=40646");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=40646");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuId=19156");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuId=19156");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=101195 AND source_type=0 AND id IN(4,5)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=15 AND SourceGroup=19156) OR (SourceTypeOrReferenceId=32 AND SourceEntry=247) OR "
        "(SourceTypeOrReferenceId=33 AND SourceEntry IN(529,530,531,545))");
    if (baseline)
    {
        WorldDatabase.DirectExecute("DELETE FROM conditions");
        WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,"
            "ConditionTypeOrReference,ConditionValue1,Comment) VALUES (15,19156,0,8,40646,'Original rewarded-only review')");
    }
    for (char const* table : {"playerchoice", "playerchoice_response", "playerchoice_response_reward",
        "playerchoice_response_reward_item", "playerchoice_response_reward_currency", "playerchoice_response_reward_faction"})
        WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ChoiceId=247", table, table).c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadDisplayChoiceData();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_class_hall_artifact_onboarding();
    sScriptMgr->SwapScriptContext(true);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

bool Review(LootPlayer& player, Creature& rensar)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = rensar.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& gossip = player.PlayerTalkClass->GetGossipMenu();
    if (gossip.GetMenuId() != Menu || !gossip.GetItem(0))
        return false;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = rensar.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 400);
    return true;
}

bool Allowed(Player& player, uint32 response)
{
    return sConditionMgr->IsObjectMeetToConditions(&player,
        sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_PLAYER_CHOICE, Choice)) &&
        sConditionMgr->IsObjectMeetToConditions(&player,
            sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_PLAYER_CHOICE_RESPONS, response));
}

void Select(LootPlayer& player, uint32 response)
{
    WorldPackets::Misc::ChoiceResponse packet{WorldPacket(CMSG_CHOICE_RESPONSE)};
    packet.ChoiceID = Choice;
    packet.ResponseID = response;
    player.GetSession()->HandleChoiceResponse(packet);
    Advance(player, 500);
}

void CheckChoice()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeDruidArtifactChoice.Baseline", false);
    LoadChoice(baseline);
    for (auto const& route : Routes)
    {
        Map map(Legion, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(3969.63f, 7393.94f);
        auto rensar = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, Rensar, 340039));
        Require(rensar && rensar->GetDBTableGUIDLow() == 340039, "The original Rensar did not publish");
        LootPlayer player(KeepSession(map, "Druid weapons choice"), map, 406700 + route.Response, rensar->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
        PrepareVisitor(player, route.Race);
        player.SetLevel(98);
        player.UpdateZone(Hall, Circle);
        player.SetPhaseId(rensar->GetPhases(), false);
        player.SetRewardedQuest(Dreamgrove);
        Require(!Review(player, *rensar), "Rensar offered a choice before Weapons of Legend was accepted");
        if (!baseline)
        {
            Select(player, route.Response);
            Require(!player.GetQuestRewardStatus(route.Chosen) && player.GetQuestStatus(route.Start) == QUEST_STATUS_NONE,
                "A choice response without Weapons of Legend started the acquisition");
        }
        Accept(player, *rensar, Legend);
        Advance(player, 400);
        Require(player.GetQuestStatus(Legend) == QUEST_STATUS_INCOMPLETE, "Weapons of Legend did not start at the real Rensar");
        if (baseline)
        {
            Require(!Review(player, *rensar), "The original rewarded-only condition did not reproduce the missing review");
            continue;
        }
        Require(Review(player, *rensar), "Rensar could not reopen the initial choice after the popup was closed");
        for (auto const& candidate : Routes)
            Require(Allowed(player, candidate.Response), "A native initial Druid response was hidden");
        Select(player, route.Response);
        Require(player.GetQuestStatus(Legend) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Legend, 101296) == 1,
            "The native choice did not give precisely one quest objective");
        for (auto const& candidate : Routes)
        {
            bool const selected = candidate.Response == route.Response;
            Require(player.GetQuestRewardStatus(candidate.Chosen) == selected &&
                (player.GetQuestStatus(candidate.Start) != QUEST_STATUS_NONE) == selected && !player.HasItemCount(candidate.Item),
                "A choice started the wrong acquisition or granted an artifact");
        }
        Reward(player, *rensar, Legend);
        Require(player.GetQuestRewardStatus(Legend) && Allowed(player, route.Response), "Rensar did not reward the selection or permit recovery of that route");
        auto const& other = route.Response == Routes[0].Response ? Routes[1] : Routes[0];
        Require(!Allowed(player, other.Response), "Selecting a different weapon was available before the additional choice");
        Select(player, other.Response);
        Require(!player.GetQuestRewardStatus(other.Chosen) && player.GetQuestStatus(other.Start) == QUEST_STATUS_NONE,
            "An ineligible choice response started a second acquisition");
        player.SetLevel(102);
        Require(!Allowed(player, other.Response), "Level alone opened another route before a real acquisition");
        player.SetQuestStatus(route.Finale, QUEST_STATUS_COMPLETE);
        Require(!Allowed(player, route.Response) && !Allowed(player, other.Response), "An acquisition awaiting turn-in reopened a choice prematurely");
        player.RemoveActiveQuest(route.Finale);
        player.SetRewardedQuest(route.Finale);
        Require(!Allowed(player, route.Response) && Allowed(player, other.Response), "A rewarded acquisition did not hide its card and leave the next route available");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Rensar could not reopen an active Weapons of Legend selection\n" :
        "PASS Druid Weapons of Legend: real Rensar review, all four initial routes, native reward and subsequent-choice admission\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckChoice, false); }

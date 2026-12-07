#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AchievementMgr.h"
#include "MiscPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 Maxwell = 90259, MaxwellSpawn = 11317977, Menu = 20308;
constexpr uint32 GrowingPower = 42844, WeaponsOfLegend = 40408;
constexpr uint32 SecondQuest = 44063, ThirdQuest = 44370;
constexpr uint32 SecondChoice = 283, ThirdChoice = 286;

struct Route
{
    uint32 Finale, Start, FirstReceipt, SecondReceipt, ThirdReceipt, SecondResponse, ThirdResponse, Item;
};

constexpr Route Routes[] = {
    {42120, 42231, 40410, 44064, 44371, 630, 639, 128823},
    {42017, 42000, 40411, 44065, 44372, 631, 640, 128866},
    {38376, 42770, 40409, 44066, 44373, 632, 641, 120978}
};

void LoadArsenal(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    char const* data = baseline ? "legion_world" : "codex_paladin_arsenal_1207";
    for (auto const* table : {"quest_template_addon", "quest_objectives", "gossip_menu_option", "smart_scripts",
        "conditions", "creature_queststarter", "creature_questender", "playerchoice", "playerchoice_response",
        "playerchoice_response_reward", "playerchoice_response_reward_item", "playerchoice_response_reward_currency",
        "playerchoice_response_reward_faction"})
    {
        std::string where;
        if (std::string(table).find("reward_") != std::string::npos)
        {
            WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ChoiceId IN (235,283,286)", table, table).c_str());
            continue;
        }
        if (baseline)
        {
            if (std::string(table) == "conditions")
                where = " WHERE SourceTypeOrReferenceId=15 AND SourceGroup=20308";
            else if (std::string(table) == "smart_scripts")
                where = " WHERE entryorguid=90259 AND source_type=0";
            else if (std::string(table) == "gossip_menu_option")
                where = " WHERE MenuId=20308";
            else if (std::string(table).find("creature_quest") == 0)
                where = " WHERE quest IN (40408,44063,44370)";
            else if (std::string(table).find("playerchoice") == 0)
                where = " WHERE ChoiceId IN (235,283,286)";
            else if (std::string(table) == "quest_objectives")
                where = " WHERE QuestID IN (43541,44063,44370)";
            else
                where = " WHERE ID IN (38376,40408,40409,40410,40411,42000,42017,42120,42231,42770,42844,42919,43424,43541,43697,44063,44064,44065,44066,44370,44371,44372,44373)";
        }
        else if (std::string(table) == "playerchoice_response")
            where = " WHERE ChoiceId IN (235,283,286)";
        WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE %s AS SELECT * FROM %s.%s%s", table, data, table, where.c_str()).c_str());
    }
    // The existing recruiting dialogue requires campaign objectives outside this fixture.
    WorldDatabase.DirectExecute("DELETE FROM smart_scripts WHERE entryorguid=90259 AND id=3");
    WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=22 AND SourceEntry=90259 AND SourceGroup=4");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=11317977");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuId=20308");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    LoadBarrensQuests(
#include "NativePaladinArsenal.inc"
        , 23);
    if (auto prerequisites = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE ID IN (44064,44065,44066,44371,44372,44373) AND NextQuestID<>0"))
        do
        {
            auto fields = prerequisites->Fetch();
            auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[1].GetUInt32()));
            Require(quest, "An additional choice references a missing native acquisition quest");
            quest->prevQuests.push_back(fields[0].GetUInt32());
        } while (prerequisites->NextRow());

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
    sAchievementMgr->LoadCriteriaList();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11546478);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

bool Allowed(Player& player, uint32 choice, uint32 response)
{
    return sConditionMgr->IsObjectMeetToConditions(&player,
        sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_PLAYER_CHOICE, choice)) &&
        sConditionMgr->IsObjectMeetToConditions(&player,
        sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_PLAYER_CHOICE_RESPONS, response));
}

void Choose(LootPlayer& player, uint32 choice, uint32 response)
{
    WorldPackets::Misc::ChoiceResponse packet{WorldPacket(CMSG_CHOICE_RESPONSE)};
    packet.ChoiceID = choice;
    packet.ResponseID = response;
    player.GetSession()->HandleChoiceResponse(packet);
    Advance(player, 400);
}

void Review(LootPlayer& player, Creature& maxwell, uint32 option)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = maxwell.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& gossip = player.PlayerTalkClass->GetGossipMenu();
    Require(gossip.GetMenuId() == Menu && gossip.GetItem(option), "Maxwell did not offer to reopen the active selection");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = maxwell.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 400);
}

void CheckArsenal()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativePaladinArsenal.Baseline", false);
    LoadArsenal(baseline);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(2351.59f, -5374.42f);
    auto maxwell = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Maxwell, MaxwellSpawn));
    Require(maxwell && maxwell->GetDBTableGUIDLow() == MaxwellSpawn, "Maxwell's original Sanctum spawn did not load");

    uint32 counter = 0;
    for (auto const& first : Routes)
        for (auto const& second : Routes)
        {
            if (&first == &second)
                continue;
            LootPlayer player(KeepSession(map, "Paladin Arsenal"), map, 440630 + ++counter, maxwell->GetPosition());
            player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);
            PrepareVisitor(player, counter % 2 ? RACE_HUMAN : RACE_BLOODELF);
            player.SetLevel(102);
            player.UpdateZone(139, 2268);
            player.SetRewardedQuest(WeaponsOfLegend);
            player.SetRewardedQuest(first.FirstReceipt);
            player.SetRewardedQuest(first.Start);
            player.SetRewardedQuest(first.Finale);

            auto secondQuest = sQuestDataStore->GetQuestTemplate(SecondQuest);
            auto thirdQuest = sQuestDataStore->GetQuestTemplate(ThirdQuest);
            if (!baseline)
                Require(!player.CanTakeQuest(secondQuest, false), "Second choice opened before Growing Power");
            player.SetRewardedQuest(GrowingPower);
            if (!baseline)
            {
                player.SetLevel(101);
                Require(!player.CanTakeQuest(secondQuest, false), "Second choice opened before level 102");
                player.SetLevel(102);
            }
            Accept(player, *maxwell, SecondQuest);
            Advance(player, 400);
            if (baseline)
            {
                Require(player.GetQuestStatus(SecondQuest) == QUEST_STATUS_NONE, "Baseline did not reproduce the missing offer");
                break;
            }

            Require(!player.CanTakeQuest(thirdQuest, false), "Third choice opened with only one earned artifact");
            Require(player.GetQuestStatus(SecondQuest) == QUEST_STATUS_INCOMPLETE, "Second selection did not start or skipped the native objective");
            Require(!Allowed(player, 235, 488), "Original all-three choice still available after acquisition");
            Review(player, *maxwell, 1);
            for (auto const& route : Routes)
                Require(Allowed(player, SecondChoice, route.SecondResponse) == (&route != &first), "Second choice did not show exactly the two unearned weapons");
            Choose(player, SecondChoice, first.SecondResponse);
            Require(!player.GetQuestRewardStatus(first.SecondReceipt), "An already earned weapon was accepted by the response handler");
            Choose(player, SecondChoice, second.SecondResponse);
            Require(player.GetQuestRewardStatus(second.SecondReceipt) && player.GetQuestStatus(SecondQuest) == QUEST_STATUS_COMPLETE &&
                player.GetQuestObjectiveData(SecondQuest, 112452) == 1, "Second choice missed its native receipt or credit");
            for (auto const& route : Routes)
                if (&route != &first && &route != &second)
                {
                    Choose(player, SecondChoice, route.SecondResponse);
                    Require(!player.GetQuestRewardStatus(route.SecondReceipt) && player.GetQuestRewardStatus(second.SecondReceipt),
                        "A stale selection frame replaced the recorded weapon choice");
                }
            Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(second.Start), false), "Acquisition offered before turning in the weapon choice");
            Reward(player, *maxwell, SecondQuest);
            Require(player.GetQuestRewardStatus(SecondQuest) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(second.Start), false),
                "Selected acquisition did not unlock after the real turn-in");
            Accept(player, *maxwell, second.Start);
            Require(player.GetQuestStatus(second.Start) != QUEST_STATUS_NONE && !player.HasItemCount(second.Item),
                "Maxwell did not start the chosen quest or granted its weapon at selection");
            player.RemoveActiveQuest(second.Start);
            player.SetRewardedQuest(second.Start);
            player.SetRewardedQuest(second.Finale);
            Accept(player, *maxwell, ThirdQuest);
            Review(player, *maxwell, 2);
            for (auto const& third : Routes)
            {
                bool const remaining = &third != &first && &third != &second;
                Require(Allowed(player, ThirdChoice, third.ThirdResponse) == remaining, "Third choice did not show only the remaining weapon");
                if (!remaining)
                {
                    Choose(player, ThirdChoice, third.ThirdResponse);
                    Require(!player.GetQuestRewardStatus(third.ThirdReceipt), "Third choice accepted an already earned weapon");
                    continue;
                }
            }
            for (auto const& third : Routes)
                if (&third != &first && &third != &second)
                {
                    Choose(player, ThirdChoice, third.ThirdResponse);
                    Require(player.GetQuestRewardStatus(third.ThirdReceipt) && player.GetQuestStatus(ThirdQuest) == QUEST_STATUS_COMPLETE &&
                        player.GetQuestObjectiveData(ThirdQuest, 113747) == 1, "Third choice missed its native receipt or credit");
                    Reward(player, *maxwell, ThirdQuest);
                    Require(player.GetQuestRewardStatus(ThirdQuest) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(third.Start), false),
                        "Last acquisition did not unlock after the real turn-in");
                }
        }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Sanctum Maxwell did not offer Bolstering Your Arsenal\n" :
        "PASS all six weapon orders: Maxwell's second and third offers, display/response filters, native choice credit and acquisition admission\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckArsenal, false); }

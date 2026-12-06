#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MiscPackets.h"

void AddSC_warden_prison();

namespace
{
constexpr uint32 Prison = 1468, Zone = 7814, Court = 7865;
constexpr uint32 Direction = 40373, Pool = 39687, Korvas = 97644, Menu = 19012, Choice = 234;
constexpr uint32 Kayn = 486, Altruis = 487, KaynMarker = 40374, AltruisMarker = 40375;
constexpr uint64 KorvasSpawn = 366930;

void LoadDirection()
{
    LoadBarrensQuests(
#include "NativeWardensLeaderChoice.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=366930");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=40373");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=40373");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuId=19012");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuId=19012");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions "
        "WHERE zoneId=7814 AND entry IN(11,100)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=15 AND SourceGroup=19012) OR "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=7814 AND SourceEntry=11)");
    for (char const* table : {"playerchoice", "playerchoice_response", "playerchoice_response_reward",
        "playerchoice_response_reward_item", "playerchoice_response_reward_currency", "playerchoice_response_reward_faction"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ChoiceId=234", table, table).c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPhaseDefinitions();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadDisplayChoiceData();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_warden_prison();
    sScriptMgr->SwapScriptContext(true);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Prison, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Prison, {}}});
}

bool HasReview(LootPlayer& player, Creature const& korvas)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = korvas.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    return menu.GetMenuId() == Menu && menu.GetItem(0);
}

void Review(LootPlayer& player, Creature const& korvas, uint32 menu)
{
    WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    packet.GossipUnit = korvas.GetGUID();
    packet.GossipID = menu;
    packet.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(packet);
}

void ChooseLeader(LootPlayer& player, uint32 response)
{
    WorldPackets::Misc::ChoiceResponse packet{WorldPacket(CMSG_CHOICE_RESPONSE)};
    packet.ChoiceID = Choice;
    packet.ResponseID = response;
    player.GetSession()->HandleChoiceResponse(packet);
    Advance(player, 150);
}

void CheckDirection()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeWardensLeaderChoice.Baseline", false);
    LoadDirection();
    for (uint8 race : {RACE_NIGHTELF, RACE_BLOODELF})
    {
        Map map(Prison, 97300 + race, 0, DIFFICULTY_NONE);
        auto placement = sObjectMgr->GetCreatureData(KorvasSpawn);
        Require(placement && placement->id == Korvas, "The original Kor'vas placement was missing");
        map.LoadGrid(placement->posX, placement->posY);
        auto korvas = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Prison, Korvas, KorvasSpawn));
        Require(korvas && korvas->AI() && korvas->IsAlive(), "The original Kor'vas was not published");
        Position const approach{placement->posX + 2.0f, placement->posY, placement->posZ, 0.0f};
        LootPlayer player(KeepSession(map, "A New Direction participant"), map, 403730 + race, approach);
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
        PrepareVisitor(player, race);
        player.SetLevel(100);
        player.UpdateZone(Zone, Court);
        player.SetRewardedQuest(Pool);
        Advance(player, 150);
        Require(player.InSamePhase(korvas), "The Vault phase did not expose Kor'vas");
        Require(!HasReview(player, *korvas), "The review was visible before acceptance");
        if (!baseline)
        {
            ChooseLeader(player, Kayn);
            Require(!player.GetQuestRewardStatus(KaynMarker), "A branch changed before acceptance");
        }
        Accept(player, *korvas, Direction);
        Advance(player, 150);
        Require(player.GetQuestStatus(Direction) == QUEST_STATUS_INCOMPLETE, "Kor'vas did not start A New Direction");
        Require(HasReview(player, *korvas), "The authored review option was missing");
        Review(player, *korvas, Menu + 1);
        Require(player.PlayerTalkClass->GetGossipMenu().GetItem(0), "A different menu opened the choice");
        Require(player.GetNPCIfCanInteractWith(korvas->GetGUID(), UNIT_NPC_FLAG_GOSSIP) == korvas &&
            player.IsWithinLOSInMap(korvas), "The participant is outside Kor'vas's gossip range or line of sight");
        Require(sObjectMgr->GetScriptName(korvas->GetScriptId()) == "npc_dh_questgiver_97644" &&
            std::string(typeid(*korvas->AI()).name()).find("npc_dh_questgiver_97644") != std::string::npos,
            "The original Kor'vas AI is missing from the fixture");
        Review(player, *korvas, Menu);
        Require(bool(player.PlayerTalkClass->GetGossipMenu().GetItem(0)) == baseline,
            "Selecting the original option did not close the gossip and reopen the decision");
        if (baseline)
            continue;

        uint32 const first = race == RACE_NIGHTELF ? Kayn : Altruis;
        uint32 const second = race == RACE_NIGHTELF ? Altruis : Kayn;
        uint32 const firstMarker = first == Kayn ? KaynMarker : AltruisMarker;
        uint32 const secondMarker = second == Kayn ? KaynMarker : AltruisMarker;
        ChooseLeader(player, first);
        Require(player.GetQuestStatus(Direction) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Direction, 99278) == 1 &&
            player.GetQuestRewardStatus(firstMarker) && !player.GetQuestRewardStatus(secondMarker),
            "The original spell did not complete exactly one choice branch");
        ChooseLeader(player, second);
        Require(!player.GetQuestRewardStatus(secondMarker) && !HasReview(player, *korvas),
            "The completed quest still allowed changing the leader");

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(Direction);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(player.GetQuestStatus(Direction) == QUEST_STATUS_NONE, "The quest could not be abandoned before reward");
        Accept(player, *korvas, Direction);
        Require(HasReview(player, *korvas), "The review did not return after reaccepting");
        Review(player, *korvas, Menu);
        ChooseLeader(player, second);
        Require(player.GetQuestStatus(Direction) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Direction, 99278) == 1 &&
            !player.GetQuestRewardStatus(firstMarker) && player.GetQuestRewardStatus(secondMarker),
            "Retry selected the new branch but kept the previous branch active");
        Reward(player, *korvas, Direction);
        Require(player.GetQuestRewardStatus(Direction), "Kor'vas did not award A New Direction");
        ChooseLeader(player, first);
        Require(!player.GetQuestRewardStatus(firstMarker) && player.GetQuestRewardStatus(secondMarker) &&
            !HasReview(player, *korvas), "The rewarded branch could still be changed");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Kor'vas's original choice gossip could not reopen the decision\n" :
        "PASS: native Kor'vas gossip, both leaders and factions, abandon/reaccept, exclusive branch and reward\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDirection, false); }

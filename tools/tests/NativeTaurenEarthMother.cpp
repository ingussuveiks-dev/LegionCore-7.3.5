#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include <fstream>

namespace
{
constexpr uint32 WarDance = 24540, EarthMother = 26397, Mark = 58366;
constexpr uint32 Baine = 36648, Tal = 2995, Saurfang = 14720;
constexpr uint32 FlightSpell = 80231, FlightPath = 387, FlightOption = 1;

void LoadEarthMother(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(24540,26397,48066,48067,48079,49756,46089)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(24540,26397)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(94317,94350,264165)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24540,26397)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(24540,26397)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(4326,6022)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(4326,6022)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid=2995 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=1638");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=1638) OR (SourceTypeOrReferenceId=15 AND SourceGroup=4326) OR (SourceTypeOrReferenceId=22 AND SourceEntry=2995)");
    if (migration)
    {
        for (auto const* name : {"quest_template", "quest_template_addon", "gossip_menu_option", "smart_scripts", "conditions"})
        {
            auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
            Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The local migration requires temporary shadow tables");
        }
        std::ifstream input(migration);
        Require(bool(input), "The staged Earth Mother migration is missing");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24540,26397,48066,48067,48079,49756,46089)");
    LoadBarrensQuests(sql.c_str(), 7, 50000);
    auto info = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=26397");
    Require(bool(info), "The original provided Mark count must be available");
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(EarthMother));
    quest->LoadQuestTemplateAddon(info->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPlayerInfo();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSmartScriptMgr->LoadSmartAIFromDB();
    AIRegistry::Initialize();

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361199);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 264200);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(264200);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361220000);
    sObjectMgr->LoadCreatures();
    auto const* ride = sTaxiPathStore.LookupEntry(FlightPath);
    auto const* spell = sSpellMgr->GetSpellInfo(FlightSpell);
    Require(ride && ride->FromTaxiNode == 22 && ride->ToTaxiNode == 23 && spell &&
        spell->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_SEND_TAXI && spell->GetEffect(EFFECT_0)->MiscValue == FlightPath,
        "Expected the original Thunder Bluff to Orgrimmar taxi spell and nodes");
}

void AtEarthMotherActor(LootPlayer& player, Creature& actor)
{
    Move(player, actor.GetNearPosition(2.f, 0.f));
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void AcceptEarthMother(LootPlayer& player, Creature const& baine)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestGiverGUID = baine.GetGUID();
    request.QuestID = EarthMother;
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
}

void OpenTal(LootPlayer& player, Creature const& tal)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = tal.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void ChooseTalFlight(LootPlayer& player, Creature const& tal)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = tal.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = FlightOption;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckEarthMother()
{
    char const* migration = std::getenv("LEGION_EARTH_MOTHER_UPDATE");
    LoadEarthMother(migration);
    Map kalimdor(1, 320, 0, DIFFICULTY_NONE);
    Creature& baine = *Spawn(kalimdor, Baine, 94350);
    Creature& tal = *Spawn(kalimdor, Tal, 94317);
    Creature& saurfang = *Spawn(kalimdor, Saurfang, 264165);
    auto const origin = baine.GetNearPosition(2.f, 0.f);
    LootPlayer tauren(KeepSession(kalimdor, "Thunder Bluff Tauren"), kalimdor, 361170, origin);
    LootPlayer orc(KeepSession(kalimdor, "Thunder Bluff visitor"), kalimdor, 361171, origin);
    PrepareVisitor(tauren, RACE_TAUREN);
    PrepareVisitor(orc, RACE_ORC);
    tauren.SetLevel(10);
    orc.SetLevel(10);
    tauren.GetSession()->SetServerControlledPlayer();
    orc.GetSession()->SetServerControlledPlayer();
    tauren.m_taxi.SetTaximaskNode(22);
    orc.m_taxi.SetTaximaskNode(22);
    tauren.SetMoney(1000);
    AtEarthMotherActor(tauren, baine);
    AtEarthMotherActor(orc, baine);
    Require(tauren.InSamePhase(&baine), "Baine must be visible to the original Tauren route using the native phase definitions");
    AcceptEarthMother(tauren, baine);
    Require(tauren.IsActiveQuest(EarthMother) != bool(migration), "The old Baine offer must bypass War Dance and the repaired offer must require it");
    if (migration)
    {
        AtEarthMotherActor(tauren, tal);
        OpenTal(tauren, tal);
        Require(!tauren.PlayerTalkClass->GetGossipMenu().GetItem(FlightOption), "Tal must not offer quest travel with no accepted quest");
        AtEarthMotherActor(tauren, baine);
        tauren.SetRewardedQuest(WarDance);
        orc.SetRewardedQuest(WarDance);
        AcceptEarthMother(tauren, baine);
        AcceptEarthMother(orc, baine);
        Require(!orc.IsActiveQuest(EarthMother), "Another Horde race must not receive the Tauren handoff");
    }
    Require(tauren.IsActiveQuest(EarthMother), "Baine must accept the eligible Tauren quest");
    Require(tauren.GetItemCount(Mark) == 1, "Baine must issue one original Mark");
    Require(tauren.GetQuestStatus(EarthMother) == QUEST_STATUS_COMPLETE, "The provided Mark must make the delivery ready");

    AtEarthMotherActor(tauren, tal);
    OpenTal(tauren, tal);
    auto const& menu = tauren.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetItem(0), "Tal's regular flight service must remain present");
    Require(bool(menu.GetItem(FlightOption)) == bool(migration), "The quest flight option must be present only with the restored menu");
    if (!migration)
    {
        std::cout << "EXPECTED COUNTERFACTUAL War Dance was skipped and Tal lacked the quest flight" << std::endl;
        return;
    }

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = tauren.FindQuestSlot(EarthMother);
    tauren.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!tauren.IsActiveQuest(EarthMother) && !tauren.GetItemCount(Mark), "Abandonment must remove the provided Mark");
    OpenTal(tauren, tal);
    Require(!menu.GetItem(FlightOption), "Abandonment must remove the travel option");
    AtEarthMotherActor(tauren, baine);
    AcceptEarthMother(tauren, baine);
    Require(tauren.IsActiveQuest(EarthMother) && tauren.GetItemCount(Mark) == 1, "A new attempt must receive one replacement Mark");
    AtEarthMotherActor(tauren, tal);
    OpenTal(tauren, tal);
    Require(menu.GetItem(FlightOption), "The reaccepted quest must offer the same route");

    ChooseTalFlight(tauren, tal);
    Require(tauren.isInFlight() && tauren.m_taxi.GetTaxiSource() == 22 && tauren.m_taxi.GetTaxiDestination() == 23 &&
        tauren.GetMoney() == 995, "Selecting Tal's quest option must start the native flight with the published fare");
    for (uint32 tick = 0; tick < 600 && tauren.isInFlight(); ++tick)
        tauren.Unit::Update(1000);
    auto const* arrival = sTaxiNodesStore.LookupEntry(23);
    Require(!tauren.isInFlight() && tauren.IsWithinDist3d(arrival->Pos.X, arrival->Pos.Y, arrival->Pos.Z, 15.f),
        "The original route must land in Orgrimmar and restore player control");
    AtEarthMotherActor(tauren, saurfang);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = saurfang.GetGUID();
    reward.QuestID = EarthMother;
    tauren.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(tauren.GetQuestRewardStatus(EarthMother) && !tauren.GetItemCount(Mark), "Saurfang must reward the delivery and consume the real Mark");
    AtEarthMotherActor(tauren, tal);
    OpenTal(tauren, tal);
    Require(menu.GetItem(0) && !menu.GetItem(FlightOption), "Tal must retain ordinary flights after the quest flight closes");
    std::cout << "PASS original Baine prerequisite, Mark delivery, native Tal flight and Saurfang reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEarthMother, false); }

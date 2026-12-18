#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "NordrassilSummit.h"
#include <fstream>

void AddSC_nordrassil_summit();

namespace
{
using namespace NordrassilSummit;
constexpr uint32 AllianceCall = 29439;
constexpr uint32 HordeCall = 29440;
constexpr uint32 IntoSlashingWinds = 29335;
constexpr uint32 EarthenRing = 1135;
constexpr std::array<uint32, 16> SceneActors{
    54168, 54171, 54172, 54174, 54175, 54176, 52796, 54241, 54245, 54243, 54297, 54300, 54301, 54302, 54309, 54310
};

void LoadSummitInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(77381,362779,146894661)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN (29326,29335,29439,29440)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN (29326,29335,29439,29440)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID=54313");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=54313");

    char const* migration = std::getenv("LEGION_NORDRASSIL_UPDATE");
    Require(migration, "Set the staged Nordrassil migration path");
    std::ifstream update(migration);
    Require(bool(update), "The staged Nordrassil migration is missing");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29326,29335,29439,29440)");
    LoadBarrensQuests(query.c_str(), 4);
    // Load the alternate incoming link the same way as QuestData::LoadQuests.
    auto alternative = WorldDatabase.Query("SELECT NextQuestID FROM quest_template_addon WHERE ID=29440");
    Require(alternative && alternative->Fetch()[0].GetInt32() == QuestId, "The Horde prerequisite no longer leads to the Summit");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId))->prevQuests.push_back(HordeCall);
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_nordrassil_summit();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenuItems();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 150000000);
    sObjectMgr->LoadCreatures();
    Require(!sObjectMgr->GetCreatureData(362779), "The duplicate Thrall survived the migration");
}

Creature& PublicSummitActor(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == MapId, "The original Nordrassil questgiver is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(actor && actor->IsAlive(), "The original Nordrassil questgiver did not load");
    return *actor;
}

bool BeginSummit(Player& player, Creature const& thrall)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = thrall.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    if (menu.GetMenuId() != 54313 || !menu.GetItem(0))
        return false;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = thrall.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    return player.GetViewpoint() && player.GetViewpoint()->GetEntry() == Camera;
}

void TickSummit(Player& owner)
{
    auto& map = *owner.GetMap();
    owner.Unit::Update(100);
    for (auto entry : SceneActors)
    {
        auto const actors = *owner.GetSummonList(entry);
        for (auto guid : actors)
            if (auto* creature = map.GetCreature(guid))
                creature->Update(100);
    }
    map.MoveAllCreaturesInMoveList();
    map.RemoveAllObjectsInRemoveList();
}

void CheckSummit(uint8 race, uint32 call)
{
    Map map(MapId, 500 + race, 0, DIFFICULTY_NONE);
    auto& thrall = PublicSummitActor(map, Thrall, ThrallSpawn);
    auto& aggra = PublicSummitActor(map, Aggra, AggraSpawn);
    LootPlayer player(KeepSession(map, "Nordrassil Summit witness"), map, 2932600 + race, thrall.GetPosition());
    LootPlayer spectator(KeepSession(map, "Nordrassil Summit neighbor"), map, 2932620 + race, thrall.GetPosition());
    for (auto* visitor : {&player, &spectator})
    {
        PrepareVisitor(*visitor, race);
        visitor->SetLevel(85);
        visitor->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(visitor->getLevel()));
        visitor->UpdateZone(ZoneId, 5038);
    }

    Require(!BeginSummit(player, thrall), "A visitor without the quest started the ceremony");
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(!player.CanTakeQuest(quest, false), "The call preceding the Summit is optional");
    player.AddQuest(sQuestDataStore->GetQuestTemplate(call), nullptr);
    player.CompleteQuest(call);
    Reward(player, thrall, call);
    Require(player.GetQuestRewardStatus(call), "Thrall did not accept the faction's call to Hyjal");
    Accept(player, thrall, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetViewpoint() &&
        !player.CanRewardQuest(quest, false), "Accepting the Summit started the camera or unlocked its reward");
    Require(BeginSummit(player, thrall), "The ready option did not start the private ceremony camera");
    auto* oldCamera = player.GetViewpoint();
    auto const oldGuid = oldCamera->GetGUID();
    Require(oldCamera->HasQuestObjectScope() && !spectator.canSeeOrDetect(oldCamera) &&
        spectator.canSeeOrDetect(&thrall) && !player.canSeeOrDetect(&thrall), "The private camera leaked or the public questgivers overlapped it");
    BeginSummit(player, thrall);
    Require(player.GetViewpoint() == oldCamera, "A second start replaced the current camera");

    if (race == RACE_HUMAN)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(QuestId);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        TickSummit(player);
        Require(!player.GetViewpoint() && player.m_seer == &player && !map.GetCreature(oldGuid) &&
            player.canSeeOrDetect(&thrall), "Abandoning left the camera, actors or NPC visibility behind");
        Accept(player, thrall, QuestId);
    }
    else
    {
        Move(player, aggra.GetPosition());
        for (uint32 delay = 0; delay < 2000 && player.GetViewpoint(); delay += 100)
            TickSummit(player);
        Require(!player.GetViewpoint() && !player.GetQuestObjectiveData(QuestId, WitnessCredit),
            "Leaving the ceremony granted credit or kept the private camera");
        Move(player, thrall.GetPosition());
    }
    Require(BeginSummit(player, thrall) && oldGuid != player.GetViewpoint()->GetGUID(), "The interrupted ceremony did not restart");

    bool sawArrival = false, sawAmbush = false, sawFourElements = false, sawReveal = false;
    uint32 elapsed = 0;
    for (; elapsed < 320000 && player.GetViewpoint(); elapsed += 100)
    {
        TickSummit(player);
        auto* druid = Owned(player, 52796);
        auto* villain = Owned(player, 54241);
        sawArrival |= druid && druid->HasAura(100953);
        sawAmbush |= villain && villain->HasAura(101028);
        sawFourElements |= Owned(player, 54297) && Owned(player, 54300) && Owned(player, 54301) && Owned(player, 54302);
        sawReveal |= villain && villain->HasAura(101014);
        if (player.GetViewpoint())
            Require(!player.GetQuestObjectiveData(QuestId, WitnessCredit), "The ceremony credited before finishing");
    }
    std::cout << "SITE race=" << unsigned(race) << " elapsed=" << elapsed << " arrival=" << sawArrival <<
        " ambush=" << sawAmbush << " elements=" << sawFourElements << " reveal=" << sawReveal <<
        " credit=" << player.GetQuestObjectiveData(QuestId, WitnessCredit) << '\n';
    Require(sawArrival && sawAmbush && sawFourElements && sawReveal && !player.GetViewpoint() && player.m_seer == &player &&
        player.GetQuestObjectiveData(QuestId, WitnessCredit) == 1 && player.CanRewardQuest(quest, false),
        "The real ceremony did not unlock Aggra's turn-in and restore the camera");
    Require(!spectator.GetQuestObjectiveData(QuestId, WitnessCredit), "A player outside the scene received the ceremony credit");
    for (auto entry : SceneActors)
        Require(!Owned(player, entry), "The completed scene left an active personal actor");

    Move(player, aggra.GetPosition());
    auto const money = player.GetMoney();
    auto const reputation = player.GetReputationMgr().GetReputation(EarthenRing);
    Reward(player, aggra, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetMoney() > money &&
        player.GetReputationMgr().GetReputation(EarthenRing) > reputation &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(IntoSlashingWinds), false),
        "Aggra did not reward the completed Summit or unlock the next quest");
    auto const after = player.GetMoney();
    Reward(player, aggra, QuestId);
    Require(player.GetMoney() == after, "The Summit rewarded twice");
    player.GetSession()->SetPlayer(nullptr);
    spectator.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS faction call, native Summit camera, four elements, retry and Aggra reward for race " << unsigned(race) << '\n';
}

void Check()
{
    LoadSummitInputs();
    CheckSummit(RACE_HUMAN, AllianceCall);
    CheckSummit(RACE_ORC, HordeCall);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Check, false); }

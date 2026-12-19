#define LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "NativeVashjirDesperatePlan.cpp"
#undef LEGION_VASHJIR_RESCUE_FIXTURE_ONLY
#include "MovementPackets.h"
#include "VashjirDisguise.h"

void AddSC_vashjir_disguise();

namespace
{
constexpr uint32 Avatar = 41814;
constexpr uint32 Screen = 78004;
constexpr uint32 Mirror = 77996;

void LoadDisguise(char const* migration)
{
    std::string const quests = "(25981,25982,25983,25984,25987,25988)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(159235,159236,159239)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID IN(77986,78112)");
    auto const* cavern = std::getenv("LEGION_VASHJIR_CAVERN_MIGRATION");
    Require(cavern && *cavern, "The disguise probe needs the cavern engineer placement repair");
    auto const spawnShadow = WorldDatabase.Query("SHOW CREATE TABLE creature");
    Require(spawnShadow && spawnShadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
        "The cavern engineer migration needs a connection-local creature table");
    ApplyRescueMigration(cavern);
    if (migration && *migration)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
        for (auto const* table : {"creature_template", "quest_template_addon", "spell_target_position"})
        {
            auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The disguise probe needs connection-local creature, quest and travel tables");
        }
        ApplyRescueMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 6);
    if (auto rows = WorldDatabase.Query("SELECT ID,SpecialFlags FROM quest_template_addon WHERE ID IN(25987,25988)"))
        do
        {
            auto const row = rows->Fetch();
            if (row[1].GetUInt32() & QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT)
                const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(row[0].GetUInt32()))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
        } while (rows->NextRow());
    sObjectMgr->LoadScriptNames();
    if (migration && *migration)
        sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::DynamicObject, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    if (migration && *migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_vashjir_disguise();
        sScriptMgr->SwapScriptContext(true);
    }
}

void Acknowledge(LootPlayer& player)
{
    Require(player.IsBeingTeleportedNear(), "The real scene did not request same-map travel");
    WorldPackets::Movement::MoveTeleportAck packet{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    packet.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(packet);
    Require(!player.HasPendingTeleport(), "Native same-map acknowledgement did not arrive");
}

void AdvanceDisguise(LootPlayer& player, uint32 duration)
{
    Map& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (player.NeedPhaseRecalculate)
            player.GetPhaseMgr().Recalculate();
        if (player.NeedPhaseUpdate)
            player.GetPhaseMgr().Update();
        for (uint32 entry : {41814, 41840, 41837, 41852, 41884, 41886, 41889, 41887, 47090, 47094, 47107, 47108, 47111})
            if (auto* creature = Owned(player, entry))
                creature->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckDisguise()
{
    auto const* migration = std::getenv("LEGION_VASHJIR_DISGUISE_MIGRATION");
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    LoadDisguise(migration);
    uint32 const quest = horde ? VashjirDisguise::HordeQuest : VashjirDisguise::AllianceQuest;
    uint32 const prerequisite = horde ? 25982 : 25981;
    uint32 const followup = horde ? 25984 : 25983;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    Creature& giver = horde ? Actor(map, 41669, 159239) : Actor(map, 41666, 159236);
    LootPlayer player(KeepSession(map, "Vashj'ir disguise owner"), map, 6601996, giver.GetPosition());
    LootPlayer bystander(KeepSession(map, "Vashj'ir disguise bystander"), map, 6601997, giver.GetPosition());
    for (auto* visitor : {&player, &bystander})
    {
        PrepareVisitor(*visitor, horde ? RACE_ORC : RACE_HUMAN);
        visitor->SetLevel(82);
        Accept(*visitor, giver, quest);
        Require(!visitor->IsActiveQuest(quest) && !visitor->HasPendingTeleport(),
            "The faction engineer admitted Put It On before the real prerequisite");
        visitor->SetRewardedQuest(prerequisite);
    }
    Accept(player, giver, quest);
    auto const* info = sQuestDataStore->GetQuestTemplate(quest);
    auto const* next = sQuestDataStore->GetQuestTemplate(followup);
    if (!migration || !*migration)
    {
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && !player.HasPendingTeleport() &&
            player.CanRewardQuest(info, false) && !Owned(player, Avatar), "The original scene omission did not reproduce");
        Reward(player, giver, quest);
        Require(player.GetQuestRewardStatus(quest) && player.CanTakeQuest(next, false), "The original false turn-in did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the native faction quest reaches its reward without the disguise scene\n";
    }
    else
    {
        Require(info->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) &&
            player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(info, false) &&
            !player.CanTakeQuest(next, false), "Acceptance granted an early reward or follow-up");
        Require(player.HasPendingTeleport() && !player.HasAura(Screen), "The original destination cast was not pending");
        std::cout << "POINT after accept combat=" << player.isInCombat() << " timer=" << player.GetCombatTimer() << '\n';
        AdvanceDisguise(player, 400);
        Require(!player.HasAura(Screen), "The private camera was enabled before actual arrival");
        Acknowledge(player);
        std::cout << "POINT after entry acknowledge combat=" << player.isInCombat() << " timer=" << player.GetCombatTimer() << '\n';
        AdvanceDisguise(player, 500);
        std::cout << "POINT after camera combat=" << player.isInCombat() << " timer=" << player.GetCombatTimer() << '\n';
        Move(bystander, player.GetPosition());
        auto* avatar = Owned(player, Avatar);
        Require(avatar && avatar->HasAura(Mirror) && player.HasAura(Screen) && player.GetViewpoint() &&
            player.canSeeOrDetect(avatar) && !bystander.canSeeOrDetect(avatar) && !bystander.HasAura(Screen),
            "The native mirror, private presentation or actual player camera did not load");

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(quest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        AdvanceDisguise(player, 500);
        std::cout << "POINT after abandon combat=" << player.isInCombat() << " timer=" << player.GetCombatTimer() << '\n';
        Require(!player.IsActiveQuest(quest) && !Owned(player, Avatar) && !player.HasAura(Screen) && !player.GetViewpoint(),
            "Abandonment retained the private presentation");
        Acknowledge(player);
        std::cout << "POINT after return acknowledge combat=" << player.isInCombat() << " timer=" << player.GetCombatTimer() << '\n';
        for (auto const* attacker : *player.getAttackers())
            std::cout << "POINT current attacker " << attacker->GetEntry() << ' ' << attacker->GetGUID().ToString() << '\n';
        Require(player.GetExactDist(&giver) < 0.1f, "Abandonment did not restore the engineer location");

        Accept(player, giver, quest);
        std::cout << "POINT reaccept status=" << uint32(player.GetQuestStatus(quest)) << " pending=" << player.HasPendingTeleport()
            << " distance=" << player.GetExactDist(&giver) << " alive=" << player.IsAlive() << " los=" << player.IsWithinLOSInMap(&giver)
            << " combat=" << player.isInCombat() << " camera=" << bool(player.GetViewpoint()) << " avatar=" << bool(Owned(player, Avatar)) << '\n';
        Require(player.IsActiveQuest(quest) && player.HasPendingTeleport(), "A fresh acceptance could not restart the actual scene");
        Acknowledge(player);
        AdvanceDisguise(player, 8000);
        Require(player.HasAura(Screen) && player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
            "The replacement scene did not remain incomplete during the story");
        AdvanceDisguise(player, 31000);
        Require(player.HasPendingTeleport() && !player.HasAura(Screen) && !player.GetViewpoint() &&
            player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The real charge did not clear the presentation or credited before return");
        Acknowledge(player);
        AdvanceDisguise(player, 500);
        Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.CanRewardQuest(info, false) &&
            player.GetExactDist(&giver) < 0.1f && !Owned(player, Avatar), "The real return did not release the quest to its own engineer");
        Reward(player, giver, quest);
        Require(player.GetQuestRewardStatus(quest) && player.CanTakeQuest(next, false), "The native reward did not admit Promontory Point");

        Require(Speak(player, giver), "The genuine engineer no longer has the replay option");
        auto const& menu = player.PlayerTalkClass->GetGossipMenu();
        WorldPackets::NPC::GossipSelectOption replay{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        replay.GossipUnit = giver.GetGUID();
        replay.GossipID = menu.GetMenuId();
        replay.GossipIndex = menu.GetMenuItems().begin()->first;
        player.GetSession()->HandleGossipSelectOption(replay);
        Acknowledge(player);
        AdvanceDisguise(player, 800);
        Require(player.HasAura(Screen) && player.GetQuestRewardStatus(quest), "The optional replay did not use the already rewarded quest");
        sScriptMgr->OnPlayerBeforeLogout(&player);
        AdvanceDisguise(player, 500);
        Require(!player.HasAura(Screen) && !Owned(player, Avatar) && !player.GetViewpoint() &&
            player.GetExactDist(&giver) < 0.1f && player.GetQuestRewardStatus(quest), "Logout left a replay camera or a bad saved return position");

        Move(bystander, giver.GetPosition());
        Accept(bystander, giver, quest);
        Acknowledge(bystander);
        sScriptMgr->OnPlayerBeforeLogout(&bystander);
        AdvanceDisguise(bystander, 100);
        bystander.CompleteQuest(quest);
        Require(!bystander.CanRewardQuest(info, false) && bystander.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
            "An old COMPLETE entry without the story could still be rewarded");
        std::cout << "PASS native faction scene, private camera, fresh acceptance, charge and return acknowledgement, reward, replay, logout and legacy recovery\n";
    }
    player.GetSession()->SetPlayer(nullptr);
    bystander.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDisguise, false); }

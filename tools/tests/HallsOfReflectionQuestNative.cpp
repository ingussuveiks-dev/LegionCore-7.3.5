#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "InstanceSaveMgr.h"
#include "InstanceScript.h"
#include "MapInstanced.h"
#include "MiscPackets.h"
#include "NPCPackets.h"
#include "TemporarySummon.h"
#include "../../src/server/scripts/Northrend/FrozenHalls/HallsOfReflection/halls_of_reflection.h"

void AddSC_instance_halls_of_reflection();
void AddSC_instance_pit_of_saron();
void AddSC_halls_of_reflection();
void AddSC_boss_falric();
void AddSC_boss_marwyn();

struct HallMoveQueueTag { using Type = void (Map::*)(); friend Type Access(HallMoveQueueTag); };
template struct FixtureAccess<HallMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

namespace
{
constexpr uint32 MapId = 668, General = 36723, Throne = 5605, Intro = 5632, Restart = 5697;
constexpr uint32 WaveEntries[] = {NPC_WAVE_MERCENARY, NPC_WAVE_FOOTMAN, NPC_WAVE_RIFLEMAN, NPC_WAVE_PRIEST, NPC_WAVE_MAGE};

void LoadHalls()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(24500,24711,24712,24713,24802,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(24711,24712,24713)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID IN(24711,24712,24713)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(24500,24711,24712,24713,24802,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(132733,245892,245904,245905)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=668");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24500,24802)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(24500,24802)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry IN(36723,36940,36941,36954,36955,37014,37068,37069,37221,37223,37225,37226,37554,37582,37779,38112,38113,38172,38173,38175,38176,38177)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36723,36940,36941,36954,36955,37069,37221,37223,37225,37226,37554,38112,38113,38172,38175,38176)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map IN(658,668)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry IN(38112,38113,71352,72830,36954)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry IN(5605,5632,5697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(69708,69768,69784,70194)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(10860,10909,10950,11031)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(10860,10909,10950,11031)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=1 OR ID IN(SELECT TextID FROM legion_world.gossip_menu WHERE MenuID IN(10860,10909,10950,11031))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(36723,38112,38113,38172,38173,38175,38176,38177)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadInstanceEncounters();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original General loot must load");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_pit_of_saron();
    AddSC_instance_halls_of_reflection();
    AddSC_halls_of_reflection();
    AddSC_boss_falric();
    AddSC_boss_marwyn();
    sScriptMgr->SwapScriptContext(true);
}

Position AtSpawn(uint32 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement, "The original creature placement must load");
    return {placement->posX, placement->posY, placement->posZ, placement->orientation};
}

Position TriggerPosition(uint32 id)
{
    auto const* trigger = sAreaTriggerStore.LookupEntry(id);
    Require(trigger && trigger->ContinentID == MapId, "The original area trigger must load");
    return {trigger->Pos.X, trigger->Pos.Y, trigger->Pos.Z};
}

void EnterTrigger(LootPlayer& player, uint32 id, bool entered = true)
{
    Position const pos = TriggerPosition(id);
    player.GetMap()->PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), 0.0f);
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = id;
    packet.Entered = entered;
    player.GetSession()->HandleAreaTrigger(packet);
}

void CheckSavedGauntlet(InstanceMap& original, MapInstanced& parent)
{
    uint32 const instanceId = original.GetInstanceId() + 4;
    InstanceMap checkpoint(MapId, 300, instanceId, DIFFICULTY_NORMAL, &parent);
    checkpoint.CreateInstanceData(nullptr);
    auto* instance = checkpoint.GetInstanceScript();
    Require(instance, "The saved gauntlet must load through its real controller");
    instance->Load(original.GetInstanceScript()->GetSaveData().c_str());
    Require(instance->GetBossState(DATA_FALRIC_EVENT) == DONE && instance->GetBossState(DATA_MARWYN_EVENT) == NOT_STARTED,
        "The checkpoint save must include Falric's genuine death");

    LootPlayer player(Session(), checkpoint, instanceId, TriggerPosition(Restart));
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(80);
    instance->OnPlayerEnter(&player);
    PlacePlayer(player, checkpoint, TriggerPosition(Restart));
    instance->Update(62000);
    Require(!instance->GetData(DATA_WAVE_COUNT), "A loaded Falric checkpoint must wait for the real restart trigger");
    EnterTrigger(player, Restart);
    Require(instance->GetBossState(DATA_FALRIC_EVENT) == DONE && instance->GetData(DATA_WAVE_COUNT) == 6,
        "Loading the original boss grids must retain Falric's saved defeat and restart at wave six");
    instance->Update(5000);
    auto* falric = checkpoint.GetCreature(instance->GetGuidData(DATA_FALRIC_EVENT));
    Require(falric && !falric->IsVisible(), "A previously defeated Falric must stay unavailable after reload");
    player.GetMapRef().unlink();
    std::cout << "PASS saved Falric checkpoint waits for re-entry and starts the Marwyn waves\n";
}

void CheckGauntlet(InstanceMap& halls, MapInstanced& parent, LootPlayer& player, LootPlayer& member, bool alliance, Difficulty difficulty)
{
    InstanceScript* instance = halls.GetInstanceScript();
    EnterTrigger(player, Intro, false);
    Require(instance->GetData(DATA_INTRO_EVENT) == NOT_STARTED, "Leaving the entrance trigger must not start the introduction");
    EnterTrigger(player, Intro);
    EnterTrigger(member, Intro);
    uint32 const guideEntry = alliance ? NPC_JAINA_PART1 : NPC_SYLVANAS_PART1;
    Creature* guide = player.FindNearestCreature(guideEntry, 60.0f);
    Require(guide && guide->ToTempSummon() && instance->GetData(DATA_INTRO_EVENT) == IN_PROGRESS,
        "The original entrance packet must summon the matching faction guide");

    Position const center = {5304.5f, 2001.35f, 709.341f};
    halls.LoadGrid(center.GetPositionX(), center.GetPositionY());
    Position const generalPosition = AtSpawn(245892);
    halls.LoadGrid(generalPosition.GetPositionX(), generalPosition.GetPositionY());
    auto* falric = halls.GetCreature(instance->GetGuidData(DATA_FALRIC_EVENT));
    auto* marwyn = halls.GetCreature(instance->GetGuidData(DATA_MARWYN_EVENT));
    Require(falric && falric->GetDBTableGUIDLow() == 245905 && marwyn && marwyn->GetDBTableGUIDLow() == 245904,
        "Both bosses must be the actual DB placements");
    Require(falric->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && marwyn->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC),
        "Both bosses must be unavailable during the introduction");
    auto* general = halls.GetCreature(instance->GetGuidData(DATA_FROSWORN_EVENT));
    Require(general && !general->IsVisible() && general->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC),
        "The original General must remain unavailable until Marwyn dies");

    GuidSet introActors;
    ObjectGuid const guideGuid = guide->GetGUID();
    auto step = [&]()
    {
        if (auto* activeGuide = halls.GetCreature(guideGuid))
        {
            std::list<Creature*> actors;
            for (auto entry : {NPC_UTHER, NPC_LICH_KING_PART1})
                activeGuide->GetCreatureListWithEntryInGrid(actors, entry, 185.0f);
            for (Creature* actor : actors)
            {
                introActors.insert(actor->GetGUID());
                actor->Update(100);
            }
            activeGuide->Update(100);
        }
        falric->Update(100);
        marwyn->Update(100);
        std::list<Creature*> trash;
        for (auto entry : WaveEntries)
            player.GetCreatureListWithEntryInGrid(trash, entry, 100.0f);
        for (Creature* creature : trash)
            creature->Update(100);
        Tick(player, 100);
        Tick(member, 100);
        (halls.*Access(HallMoveQueueTag{}))();
        instance->Update(100);
        halls.RemoveAllObjectsInRemoveList();
    };

    for (unsigned elapsed = 0; elapsed < 20000 && !guide->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP); elapsed += 100)
        step();
    MovePlayer(player, *guide);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guideGuid;
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetItem(0) && menu.GetItem(1), "The original full and abbreviated intro choices must appear");
    bool const skipIntro = difficulty == DIFFICULTY_HEROIC;
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guideGuid;
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = skipIntro ? 1 : 0;
    player.GetSession()->HandleGossipSelectOption(select);
    player.GetSession()->HandleGossipSelectOption(select);

    halls.PlayerRelocation(&player, center.GetPositionX(), center.GetPositionY(), center.GetPositionZ(), 0.0f);
    halls.PlayerRelocation(&member, center.GetPositionX() + 1.0f, center.GetPositionY(), center.GetPositionZ(), 0.0f);
    for (unsigned elapsed = 0; elapsed < 400000 && instance->GetData(DATA_INTRO_EVENT) != DONE; elapsed += 100)
        step();
    std::cout << "GAUNTLET intro=" << instance->GetData(DATA_INTRO_EVENT) << " actors=" << introActors.size()
        << " wave=" << instance->GetData(DATA_WAVE_COUNT) << " guide=" << (halls.GetCreature(guideGuid) != nullptr) << std::endl;
    Require(instance->GetData(DATA_INTRO_EVENT) == DONE && introActors.size() == (skipIntro ? 1 : 2),
        "The intro must finish with the actual story actors and no duplicates");
    auto* entrance = player.FindNearestGameObject(GO_ENTRANCE_DOOR, 120.0f);
    auto* passage = player.FindNearestGameObject(GO_FROSTWORN_DOOR, 120.0f);
    Require(entrance && passage && entrance->GetGoState() == GO_STATE_READY,
        "The active gauntlet must close the original entrance door");

    unsigned const counts[] = {3, 4, 4, 5, 0, 4, 4, 5, 5};
    auto activeWave = [&]()
    {
        std::list<Creature*> creatures;
        for (auto entry : WaveEntries)
            player.GetCreatureListWithEntryInGrid(creatures, entry, 100.0f);
        creatures.remove_if([](Creature* creature)
        {
            return !creature->IsAlive() || creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        });
        return creatures;
    };
    unsigned killed = 0;
    auto kill = [&](Creature& creature)
    {
        MovePlayer(player, creature);
        if (killed % 2 == 0)
            player.DealDamage(&creature, std::max(creature.GetHealth(), creature.GetHealth(&player)));
        else
        {
            ResearchPet pet(player, halls);
            pet.setFaction(player.getFaction());
            pet.DealDamage(&creature, std::max(creature.GetHealth(), creature.GetHealth(&pet)));
        }
        Require(!creature.IsAlive(), "The active gauntlet enemy must die through native combat");
        ++killed;
    };

    for (uint32 wave = 1; wave <= 10; ++wave)
    {
        if (wave % 5 == 0)
        {
            Creature* boss = wave == 5 ? falric : marwyn;
            uint32 const bossId = wave == 5 ? DATA_FALRIC_EVENT : DATA_MARWYN_EVENT;
            MovePlayer(player, *boss);
            for (unsigned elapsed = 0; elapsed < 75000 && boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC); elapsed += 100)
                step();
            Require(!boss->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC) && instance->GetData(DATA_WAVE_COUNT) == wave,
                "The actual boss must activate at its own wave");
            kill(*boss);
            Require(instance->GetBossState(bossId) == DONE, "The boss death must commit the real encounter state");
            if (wave == 5 && !alliance && difficulty == DIFFICULTY_NORMAL)
                CheckSavedGauntlet(halls, parent);
            halls.PlayerRelocation(&player, center.GetPositionX(), center.GetPositionY(), center.GetPositionZ(), 0.0f);
            continue;
        }

        for (unsigned elapsed = 0; elapsed < 75000 && activeWave().empty(); elapsed += 100)
            step();
        auto adds = activeWave();
        if (wave == 6 && !alliance && difficulty == DIFFICULTY_NORMAL)
        {
            Require(!adds.empty(), "The first Marwyn wave must be live before the wipe");
            adds.front()->AI()->EnterEvadeMode();
            step();
            Require(instance->GetData(DATA_WAVE_COUNT) == 0 && activeWave().empty() && entrance->GetGoState() == GO_STATE_ACTIVE,
                "A genuine wave evade must clean up the attempt and open the entrance");
            EnterTrigger(player, Restart, false);
            Require(instance->GetData(DATA_WAVE_COUNT) == 0, "Leaving the restarter must keep the gauntlet idle");
            EnterTrigger(player, Restart);
            std::cout << "GAUNTLET restart following Falric wave=" << instance->GetData(DATA_WAVE_COUNT) << std::endl;
            Require(instance->GetData(DATA_WAVE_COUNT) == 6 && instance->GetBossState(DATA_FALRIC_EVENT) == DONE,
                "The original restarter must keep Falric defeated and start on the Marwyn side");
            halls.PlayerRelocation(&player, center.GetPositionX(), center.GetPositionY(), center.GetPositionZ(), 0.0f);
            for (unsigned elapsed = 0; elapsed < 10000 && activeWave().empty(); elapsed += 100)
                step();
            adds = activeWave();
        }
        std::cout << "GAUNTLET wave=" << wave << " live=" << adds.size() << " instanceWave=" << instance->GetData(DATA_WAVE_COUNT) << std::endl;
        Require(adds.size() == counts[wave - 1] && instance->GetData(DATA_WAVE_COUNT) == wave,
            "The original wave must activate exactly once with its own membership");
        unsigned remaining = adds.size();
        for (Creature* add : adds)
        {
            kill(*add);
            --remaining;
            if (remaining)
                Require(instance->GetData(DATA_WAVE_COUNT) == wave,
                    "A living member of the active wave must keep the next wave closed");
        }
        Require(instance->GetData(DATA_WAVE_COUNT) == wave + 1,
            "Only the last real death may advance the gauntlet");
        halls.PlayerRelocation(&player, center.GetPositionX(), center.GetPositionY(), center.GetPositionZ(), 0.0f);
    }

    Require(killed == 36 && entrance->GetGoState() == GO_STATE_ACTIVE && passage->GetGoState() == GO_STATE_ACTIVE &&
        general->IsVisible() && !general->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC),
        "Both bosses and 34 trash enemies must die before the original gates reopen");
    EnterTrigger(player, Restart);
    Require(instance->GetBossState(DATA_MARWYN_EVENT) == DONE && activeWave().empty(),
        "Crossing the restarter after Marwyn must not create another wave");
    std::cout << "PASS " << (alliance ? "Alliance" : "Horde") << (skipIntro ? " Heroic abbreviated" : " Normal full")
        << " entrance, original intro, eight waves, Falric, Marwyn and open General passage\n";
}

void CheckEscape(bool alliance, Difficulty difficulty)
{
    uint32 const quest = alliance ? 24500 : 24802;
    uint32 const previous = alliance ? 24711 : 24713;
    uint32 const leaderEntry = alliance ? NPC_JAINA_PART2 : NPC_SYLVANAS_PART2;
    uint32 const instanceId = quest * 100 + difficulty * 10;
    MapInstanced pitParent(658, 300);
    InstanceMap arrival(658, 300, instanceId + 3, difficulty, &pitParent);
    arrival.CreateInstanceData(nullptr);
    InstanceMap pit(658, 300, instanceId + 1, difficulty, &pitParent);
    pit.CreateInstanceData(nullptr);
    MapInstanced parent(MapId, 300);
    InstanceMap halls(MapId, 300, instanceId, difficulty, &parent);
    InstanceMap restored(MapId, 300, instanceId + 2, difficulty, &parent);
    halls.CreateInstanceData(nullptr);
    auto* instance = halls.GetInstanceScript();
    Require(instance && pit.GetInstanceScript() && sInstanceSaveMgr->AddInstanceSave(MapId, instanceId, difficulty, 0, {}, 0, true, true),
        "The official Halls of Reflection controller must load with a private save");
    Group group;
    LootPlayer player(Session(), arrival, instanceId, AtSpawn(132733));
    InitializePlayer(player, alliance ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(80);
    pit.GetInstanceScript()->OnPlayerEnter(&player);
    PlacePlayer(player, pit, AtSpawn(132733));
    auto* giver = player.FindNearestCreature(alliance ? NPC_KORELN : NPC_LORALEN, 20.0f);
    Require(giver && giver->GetDBTableGUIDLow() == 132733, "The Pit must publish the original faction questgiver");
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_NONE, "The original preceding quest must still be required");
    player.SetRewardedQuest(previous);
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The faction questgiver must accept the escape quest");
    Abandon(player, quest);
    Accept(player, *giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Abandoning before the escape must permit ordinary reacceptance");

    LootPlayer member(Session(), pit, instanceId + 1, AtSpawn(132733));
    struct InstanceBindings
    {
        Group& Party;
        LootPlayer& Player;
        LootPlayer& Member;
        Difficulty Mode;
        ~InstanceBindings()
        {
            Player.SetGroup(nullptr);
            Member.SetGroup(nullptr);
            Party.UnbindInstance(MapId, Mode, true);
            Player.UnbindInstance(MapId, Mode, true);
            Member.UnbindInstance(MapId, Mode, true);
        }
    } bindings{group, player, member, difficulty};
    InitializePlayer(member, alliance ? RACE_HUMAN : RACE_ORC);
    member.SetLevel(80);
    member.SetRewardedQuest(previous);
    Accept(member, *giver, quest);
    Require(member.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The nearby group member must accept the same quest");
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, quest);
    for (auto participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
    }

    PlacePlayer(player, halls, TriggerPosition(Intro));
    PlacePlayer(member, halls, TriggerPosition(Intro));
    instance->OnPlayerEnter(&player);
    instance->OnPlayerEnter(&member);
    CheckGauntlet(halls, parent, player, member, alliance, difficulty);
    auto enterThrone = [&](bool entered)
    {
        EnterTrigger(player, Throne, entered);
    };
    enterThrone(true);
    Require(instance->GetData(DATA_ESCAPE_EVENT) == NOT_STARTED && !instance->GetGuidData(DATA_ESCAPE_LEADER),
        "The original trigger must wait for the real General's death");
    auto const generalSpawn = AtSpawn(245892);
    halls.PlayerRelocation(&player, generalSpawn.GetPositionX(), generalSpawn.GetPositionY(), generalSpawn.GetPositionZ(), generalSpawn.GetOrientation());
    auto* general = player.FindNearestCreature(General, 20.0f);
    Require(general && general->GetDBTableGUIDLow() == 245892, "The genuine Frostworn General must be present");
    player.DealDamage(general, std::max(general->GetHealth(), general->GetHealth(&player)));
    auto* leader = halls.GetCreature(instance->GetGuidData(DATA_ESCAPE_LEADER));
    Require(!general->IsAlive() && leader && leader->GetEntry() == leaderEntry && leader->ToTempSummon(),
        "The actual General's death must summon the faction leader for the escape");

    enterThrone(false);
    Require(instance->GetData(DATA_ESCAPE_EVENT) == NOT_STARTED, "Exiting the trigger must not start the scene");
    enterThrone(true);
    enterThrone(true);
    Require(instance->GetData(DATA_ESCAPE_EVENT) == IN_PROGRESS, "The original area trigger must begin the escape scene");

    ObjectGuid lichKingGuid;
    auto step = [&]()
    {
        leader->Update(100);
        if (!lichKingGuid)
            if (auto* lichKing = leader->FindNearestCreature(NPC_LICH_KING_PART2, 130.0f))
                lichKingGuid = lichKing->GetGUID();
        if (auto* lichKing = halls.GetCreature(lichKingGuid))
            lichKing->Update(100);
        std::list<Creature*> targets;
        leader->GetCreatureListWithEntryInGrid(targets, NPC_ICE_WALL, 100.0f);
        for (Creature* target : targets)
            target->Update(100);
        (halls.*Access(HallMoveQueueTag{}))();
        if (player.GetExactDist(leader) > 8.0f)
            MovePlayer(player, *leader);
        if (member.GetExactDist(leader) > 8.0f)
            MovePlayer(member, *leader);
        Tick(player, 100);
        Tick(member, 100);
        instance->Update(100);
        halls.RemoveAllObjectsInRemoveList();
    };

    auto meetLeader = [&]()
    {
        for (unsigned elapsed = 0; elapsed < 30000 && !leader->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP); elapsed += 100)
            step();
        for (unsigned elapsed = 0; elapsed < 1500; elapsed += 100)
            step();
        for (auto participant : {&player, &member})
            Require(participant->GetQuestObjectiveData(quest, leaderEntry) == 1 && participant->GetQuestObjectiveData(quest, 38211) == 0,
                "Meeting the leader must supply exactly one first objective to each eligible participant");
    };
    meetLeader();

    if (!alliance && difficulty == DIFFICULTY_NORMAL)
    {
        ObjectGuid const oldLeader = leader->GetGUID();
        ObjectGuid const oldKing = lichKingGuid;
        auto* lichKing = halls.GetCreature(oldKing);
        Require(lichKing, "The first attempt must have the genuine pursuer");
        lichKing->DealDamage(leader, leader->GetHealth());
        Require(instance->GetData(DATA_ESCAPE_EVENT) == FAIL && !player.GetQuestObjectiveData(quest, 38211),
            "The leader's ordinary death must fail the escape without credit");
        halls.RemoveAllObjectsInRemoveList();
        enterThrone(true);
        leader = halls.GetCreature(instance->GetGuidData(DATA_ESCAPE_LEADER));
        Require(leader && leader->GetGUID() != oldLeader && !halls.GetCreature(oldKing),
            "Re-entry must recreate the leader and remove the failed attempt's pursuer");
        lichKingGuid.Clear();
        meetLeader();
        Require(lichKingGuid && lichKingGuid != oldKing, "Retry must publish a new pursuer");
    }

    MovePlayer(player, *leader);
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = leader->GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    Require(!player.PlayerTalkClass->GetGossipMenu().Empty(), "The real escape gossip must be available");
    WorldPackets::NPC::GossipSelectOption start{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    start.GossipUnit = leader->GetGUID();
    start.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    start.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(start);
    player.GetSession()->HandleGossipSelectOption(start);

    unsigned killed = 0;
    std::map<ObjectGuid, uint32> closedWalls;
    for (unsigned elapsed = 0; elapsed < 320000 && instance->GetData(DATA_ESCAPE_EVENT) != DONE; elapsed += 100)
    {
        step();
        std::list<GameObject*> walls;
        leader->GetGameObjectListWithEntryInGrid(walls, GO_ICE_WALL, 55.0f);
        for (GameObject* wall : walls)
        {
            if (wall->GetGoState() != GO_STATE_READY || closedWalls.count(wall->GetGUID()))
                continue;
            for (uint32 placement = 103096; placement <= 103099; ++placement)
            {
                auto* data = sObjectMgr->GetGOData(placement);
                Require(data && data->id == GO_ICE_WALL, "The original ice wall placement must load");
                if (wall->GetExactDist(data->posX, data->posY, data->posZ) < 25.0f)
                    closedWalls.emplace(wall->GetGUID(), placement);
            }
        }

        GuidList pursuers;
        if (auto* lichKing = halls.GetCreature(lichKingGuid))
            for (auto entry : {NPC_RAGING_GNOUL, NPC_RISEN_WITCH_DOCTOR, NPC_ABON})
                for (ObjectGuid const& guid : *lichKing->GetSummonList(entry))
                    pursuers.push_back(guid);
        for (ObjectGuid const& guid : pursuers)
        {
            auto* pursuer = halls.GetCreature(guid);
            if (!pursuer || !pursuer->IsAlive())
                continue;
            pursuer->Update(100);
            if (elapsed % 1000 == 0 && elapsed >= 22000)
            {
                MovePlayer(player, *pursuer);
                if (killed % 2 == 0)
                    player.DealDamage(pursuer, std::max(pursuer->GetHealth(), pursuer->GetHealth(&player)));
                else
                {
                    ResearchPet pet(player, halls);
                    pet.setFaction(player.getFaction());
                    pet.DealDamage(pursuer, std::max(pursuer->GetHealth(), pursuer->GetHealth(&pet)));
                }
                killed += !pursuer->IsAlive();
                MovePlayer(player, *leader);
            }
        }
        if (elapsed % 4000 == 0 || !leader->IsAlive())
            std::cout << "CASE escape elapsed=" << elapsed << " player=" << player.GetPositionX() << ',' << player.GetPositionY()
                << " leader=" << leader->GetPositionX() << ',' << leader->GetPositionY() << " kills=" << killed
                << " health=" << leader->GetHealth() << '/' << leader->GetMaxHealth() << " pending=" << leader->AI()->GetData(DATA_ESCAPE_SUMMON)
                << " state=" << instance->GetData(DATA_ESCAPE_EVENT) << std::endl;
        if (!leader->IsAlive())
            break;
    }
    Require(instance->GetData(DATA_ESCAPE_EVENT) == DONE && killed && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
        member.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, 38211) == 1 &&
        member.GetQuestObjectiveData(quest, 38211) == 1,
        "The actual pursuit must reach the escape and provide the second objective after the waves die");
    std::set<uint32> openedPlacements;
    for (auto const& wall : closedWalls)
    {
        auto* remaining = halls.GetGameObject(wall.first);
        Require(!remaining || remaining->GetGoState() == GO_STATE_ACTIVE,
            "Each blocking wall must open or despawn before the reward");
        openedPlacements.insert(wall.second);
    }
    Require(openedPlacements.size() == 4, "All four original ice wall positions must close and reopen before the reward");
    Reward(player, *leader, quest);

    restored.CreateInstanceData(nullptr);
    auto* restoredInstance = restored.GetInstanceScript();
    Require(restoredInstance, "Reload must use the official instance controller");
    restoredInstance->Load(instance->GetSaveData().c_str());
    member.SetGroup(nullptr);
    player.SetGroup(nullptr);
    PlacePlayer(member, restored, HallsEscapeFinish);
    restoredInstance->OnPlayerEnter(&member);
    for (uint32 spawn : {245904, 245905})
    {
        Position const pos = AtSpawn(spawn);
        restored.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
    }
    Require(restoredInstance->GetBossState(DATA_FALRIC_EVENT) == DONE && restoredInstance->GetBossState(DATA_MARWYN_EVENT) == DONE &&
        !restoredInstance->GetData(DATA_WAVE_COUNT), "Looking back at the loaded boss grids must keep both completed encounters");
    auto* restoredLeader = restored.GetCreature(restoredInstance->GetGuidData(DATA_ESCAPE_LEADER));
    Require(restoredLeader && restoredLeader->GetEntry() == leaderEntry &&
        restoredLeader->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
        "A completed saved escape must restore the real faction quest receiver");
    restoredLeader->Update(100);
    Require(!restoredLeader->FindNearestCreature(NPC_LICH_KING_PART2, 130.0f),
        "Restored turn-in must not replay the escape");
    Reward(member, *restoredLeader, quest);

    member.GetMapRef().unlink();
    player.GetMapRef().unlink();
    std::cout << "PASS " << quest << (difficulty == DIFFICULTY_NORMAL ? " Normal" : " Heroic")
        << " original faction giver, Frostworn General, native shadow throne, four ice walls, "
        << killed << " player and pet kills, actual faction quest reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" && chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Halls quest databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login database failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character database failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{658,{}},{668,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{658,{}},{668,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        LoadHalls();
        for (auto difficulty : {DIFFICULTY_NORMAL, DIFFICULTY_HEROIC})
        {
            CheckEscape(false, difficulty);
            CheckEscape(true, difficulty);
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}

#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"
#include "QuestPackets.h"
#include "ScriptedGossip.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_badlands();

namespace
{
constexpr uint32 StoryQuest = 27713, DownToScar = 27927, Storyteller = 2785, StorytellerSpawn = 123939;
constexpr uint32 Theldurin = 46466, Elemental = 46467, Deathwing = 46471, Flyby = 46484, Heap = 206108;
constexpr uint32 StoryAura = 86557, Fist = 86561;
constexpr uint32 LucienQuest = 27714, LucienSpawn = 123940, LucienVehicle = 47080, Cloud = 47097, Coward = 47103, Sun = 206550;
constexpr uint32 LucienAura = 87737, Grow = 87743, Search = 87777;
constexpr uint32 MartekQuest = 27715, MartekSpawn = 123938, Hog = 46501, MartekAura = 86675;

struct StoryParty
{
    StoryParty(LootPlayer& rider, LootPlayer& watcher) : Members{&rider, &watcher}
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(StoryQuest, 0);
        for (auto player : Members)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
            player->SetGroup(&Party, 0);
        }
        sGroupMgr->AddGroup(&Party);
    }

    ~StoryParty()
    {
        for (auto player : Members)
            player->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&Party);
    }

    Group Party;
    std::array<LootPlayer*, 2> Members;
};

void LoadStory(bool original, bool lucien, bool lucienOriginal, bool martek, bool martekOriginal)
{
    auto quests = WorldDatabase.Query(
#include "NativeBadlandsTheldurin.inc"
    );
    Require(quests && quests->GetRowCount() == (martek ? 4 : lucien ? 3 : 2), "The selected original Badlands quests must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(DownToScar + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = DownToScar + 1;
    do
    {
        auto quest = new Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", quest->Id);
        Require(bool(addon), "The original story addon is missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->Id == StoryQuest)
        {
            Require(quest->PrevQuestID == DownToScar, "The original breadcrumb must remain required");
            quest->prevQuests.push_back(DownToScar);
            auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=27713 ORDER BY StorageIndex");
            Require(objectives && objectives->GetRowCount() == 2, "The native two story objectives must load");
            do
                quest->LoadQuestObjective(objectives->Fetch());
            while (objectives->NextRow());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
        }
        if (quest->Id == LucienQuest)
        {
            Require(quest->PrevQuestID == StoryQuest, "Lucien must be offered after Theldurin's real reward");
            quest->prevQuests.push_back(StoryQuest);
            auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=27714 ORDER BY StorageIndex");
            Require(objectives && objectives->GetRowCount() == 3, "The native three Lucien objectives must load");
            do
                quest->LoadQuestObjective(objectives->Fetch());
            while (objectives->NextRow());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
        }
        if (quest->Id == MartekQuest)
        {
            Require(quest->PrevQuestID == LucienQuest, "Martek must be offered after Lucien's real reward");
            quest->prevQuests.push_back(LucienQuest);
            auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
                "FROM quest_objectives WHERE QuestID=27715 ORDER BY StorageIndex");
            Require(objectives && objectives->GetRowCount() == 4, "The original Martek objectives must load");
            do
                quest->LoadQuestObjective(objectives->Fetch());
            while (objectives->NextRow());
            quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
        }
    } while (quests->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(123938,123939,123940,123982,124008)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27713,27714,27715,27927)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27713,27714,27715,27927)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(86561,86563,86564,87743,87777,87790,87802,87830,87847,87848,87849,87851,87876,87877,87878,87879,87882,87892,87895)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(86564,87777,87830,87847,87848,87849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text "
        "WHERE CreatureID IN(2785,46466,47080,46501,47123,47124,47125,47126,47157,47163)");
    if (martek)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=46501");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=46501");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_attachment_offset AS SELECT * FROM legion_world.vehicle_attachment_offset WHERE entry=46501");
    }
    if (original)
    {
        for (auto entry : {2785, 46466, 46467, 46471})
            const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(entry))->ScriptID = 0;
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names");
    }
    if (lucienOriginal)
    {
        const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(2920))->ScriptID = 0;
        auto controller = const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(LucienVehicle));
        controller->ScriptID = 0;
        controller->VehicleId = 0;
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id IN(87743,87777,87790,87802)");
    }
    if (lucien && !lucienOriginal)
    {
        auto intro = WorldDatabase.Query("SELECT BroadcastTextID FROM creature_text WHERE CreatureID=47080 AND GroupID=0 AND ID=0");
        Require(intro && intro->Fetch()[0].GetUInt32() == 47127 && sBroadcastTextStore.LookupEntry(47127),
            "Lucien must use his original shrinking-world line rather than unrelated Dragonmaw dialogue");
    }
    if (martekOriginal)
    {
        const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(4618))->ScriptID = 0;
        auto hog = const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(Hog));
        hog->ScriptID = 0;
        hog->VehicleId = 0;
        WorldDatabase.DirectExecute("DELETE FROM spell_script_names WHERE spell_id IN(87830,87847,87848,87849,87851,87876,87877,87878,87879,87882,87892,87895)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (martek)
    {
        sObjectMgr->LoadNPCSpellClickSpells();
        sObjectMgr->LoadVehicleTemplateAccessories();
    }
    sConditionMgr->LoadConditions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_badlands();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void ExamineLucien(LootPlayer& rider, LootPlayer& watcher, Map& map, Creature& giver, bool original)
{
    auto session = rider.GetSession();
    Require(giver.hasQuest(LucienQuest) && giver.hasInvolvedQuest(LucienQuest), "Lucien must offer and receive his own tale");
    auto approach = giver.GetNearPosition(1.0f, 0.0f);
    map.PlayerRelocation(&rider, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), approach.GetOrientation());
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestGiverGUID = giver.GetGUID();
    request.QuestID = LucienQuest;
    session->HandleQuestGiverAcceptQuest(request);
    Require(rider.GetQuestStatus(LucienQuest) == QUEST_STATUS_INCOMPLETE, "Lucien must accept the rewarded opening chapter");

    auto phase = [&]
    {
        if (rider.NeedPhaseRecalculate)
            rider.GetPhaseMgr().Recalculate();
        if (rider.NeedPhaseUpdate)
            rider.GetPhaseMgr().Update();
    };
    auto tick = [&](Creature& shell, uint32 elapsed)
    {
        shell.AI()->UpdateAI(elapsed);
        map.MoveAllCreaturesInMoveList();
        Tick(rider, elapsed);
        phase();
    };
    auto vehicle = [&] { return rider.GetVehicleCreatureBase(); };
    auto checkVehicle = [&]
    {
        phase();
        auto root = vehicle();
        Require(root && root->GetEntry() == LucienVehicle && root->GetVehicleKit()->GetPassenger(0) == &rider &&
            rider.GetUnitBeingMoved() == root && root->m_templateSpells[0] == Grow && root->m_templateSpells[1] == Search &&
            root->HasQuestObjectScope() && rider.HasAura(LucienAura) && rider.HasPhaseId(295),
            "The original Lucien body, hidden driver, abilities and phase must publish");
        return root;
    };
    auto ack = [&]
    {
        WorldPackets::Movement::MoveTeleportAck response{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        response.MoverGUID = rider.GetGUID();
        session->HandleMoveTeleportAck(response);
        phase();
    };
    Tick(rider, 300);
    if (original)
    {
        Require(!vehicle() && !rider.HasAura(LucienAura), "Original Lucien acceptance must reproduce the missing story");
        std::cout << "PASS expected-broken Lucien baseline: real quest and previous reward without story activity\n";
        return;
    }

    auto root = checkVehicle();
    auto cast = [&](uint32 spell)
    {
        root->m_CreatureSpellCooldowns.erase(spell);
        WorldPackets::Spells::CastSpell input{WorldPacket(CMSG_CAST_SPELL)};
        input.Cast.SpellID = spell;
        session->HandleCastSpellOpcode(input);
        Tick(rider, 500);
        root->Unit::Update(2000);
        tick(*root, 400);
    };
    auto objective = [&](uint32 entry) { return rider.GetQuestObjectiveData(LucienQuest, entry); };
    auto grow = [&]
    {
        for (uint8 stack = 1; stack <= 5; ++stack)
        {
            cast(Grow);
            Require(root->GetAuraCount(Grow) == stack, "Each actual vehicle cast must add exactly one native growth stack");
            if (stack < 5)
                Require(!objective(LucienVehicle), "Partial growth must never count");
        }
        Require(objective(LucienVehicle) == 1 && root->HasAura(87748), "The fifth actual stack must transform and give one growth receipt");
    };
    auto relocate = [&](WorldObject const& target)
    {
        float x = target.GetPositionX() + 2.0f, y = target.GetPositionY();
        float z = map.GetHeight(root->GetPhases(), x, y, target.GetPositionZ() + 5.0f, true, 35.0f, nullptr, root);
        Require(z > INVALID_HEIGHT, "The extracted canyon floor must support Lucien");
        map.LoadGrid(x, y);
        map.CreatureRelocation(root, x, y, z, 3.14f);
        map.MoveAllCreaturesInMoveList();
        map.PlayerRelocation(&watcher, x + 1.0f, y, z, 3.14f);
    };
    auto clouds = [&]
    {
        std::list<Creature*> entries;
        for (auto guid : *root->GetSummonList(Cloud))
            if (auto actual = map.GetCreature(guid))
                entries.push_back(actual);
        return entries;
    };
    cast(Search);
    rider.CastSpell(&rider, 87802, true);
    Require(!objective(LucienVehicle) && !objective(Cloud) && !objective(Coward), "Early searching and unearned summons must give no credit");
    grow();
    cast(Search);
    Require(!objective(Cloud), "Native Search cannot give credit from an empty location");
    Require(clouds().size() == 5, "All five actual clouds must initially be in the canyon");
    relocate(*clouds().front());
    cast(Search);
    Require(objective(Cloud) == 1, "The first real nearby cloud must count exactly once");
    cast(Search);
    Require(objective(Cloud) == 1, "Reusing the same cloud position must not repeat its receipt");
    sScriptMgr->OnPlayerBeforeLogout(&rider);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle() && !rider.HasPhaseId(295) && !rider.HasAura(86723) && objective(Cloud) == 1,
        "Logout must remove the vehicle, weather and phase without losing the searched cloud receipt");
    Require(sScriptMgr->OnGossipHello(&rider, &giver) && sScriptMgr->OnGossipSelect(&rider, &giver, GOSSIP_SENDER_MAIN,
        GOSSIP_ACTION_INFO_DEF + 1), "Lucien must offer an explicit restart after cleanup");
    Tick(rider, 300);
    root = checkVehicle();
    for (uint8 stack = 0; stack < 5; ++stack)
        cast(Grow);
    Require(clouds().size() == 4 && objective(Cloud) == 1, "A genuine restart must provide only the remaining four actual clouds");
    for (auto cloud : clouds())
    {
        Require(cloud->CanTargetQuestObject(&rider) && !cloud->CanTargetQuestObject(&watcher), "The clouds must be private");
        relocate(*cloud);
        auto before = objective(Cloud);
        cast(Search);
        Require(objective(Cloud) == before + 1 && !objective(Coward), "Every additional original cloud must be searched independently");
    }
    std::list<GameObject*> suns;
    root->GetGameObjectListWithEntryInGrid(suns, Sun, 45.0f);
    Require(suns.size() == 1 && rider.GetQuestStatus(LucienQuest) == QUEST_STATUS_INCOMPLETE, "The fifth cloud must reveal one actual Sun without finishing");
    auto sun = suns.front();
    Require(sun->CanTargetQuestObject(&rider) && !sun->CanTargetQuestObject(&watcher) && !sun->IsNeverVisible(&rider),
        "The Sun must be visible to its rider and private at the scope level");
    sun->Use(&watcher);
    rider.CastSpell(&rider, 87814, true);
    Require(!objective(Coward), "Another player or direct spell must never replace clicking the Sun");
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = sun->GetGUID();
    if (rider.getRace() == RACE_HUMAN)
        session->HandleGameObjectUse(use);
    else
    {
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = use.Guid;
        session->HandleGameobjectReportUse(report);
    }
    auto cowards = root->GetSummonList(Coward);
    Require(cowards->size() == 1 && !objective(Coward), "The actual Sun packet must create one real Deathwing pending boarding");
    auto actual = map.GetCreature(cowards->front());
    Require(actual && actual->HasQuestObjectScope(), "The real Deathwing must be scoped to this quest");
    actual->Unit::Update(100);
    Require(objective(Coward) == 1 && rider.GetQuestStatus(LucienQuest) == QUEST_STATUS_COMPLETE &&
        root->GetVehicleKit()->GetPassenger(7) && root->GetVehicleKit()->GetPassenger(7)->GetEntry() == Coward,
        "The actual Sun packet must summon, seat and count exactly one Cowardly Deathwing");
    session->HandleGameObjectUse(use);
    Require(objective(Coward) == 1, "A repeated click must preserve exactly one result");
    tick(*root, 2300);
    Require(!root->GetVehicleKit()->GetPassenger(7), "The finale must throw the actual passenger from the vehicle");
    tick(*root, 5000);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle(), "Lucien's finale must dismount the actual driver");
    Require(!rider.HasPhaseId(295) && !rider.HasAura(87790), "Lucien's finale must clear the story phase and sunny screen");
    Require(rider.GetExactDist2d(&giver) < 5.0f, "Lucien's finale must restore the real player at the storytellers");
    WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    response.QuestGiverGUID = giver.GetGUID();
    response.QuestID = LucienQuest;
    session->HandleQuestGiverChooseReward(response);
    Require(rider.GetQuestRewardStatus(LucienQuest), "The real Lucien must reward the completed story");
    std::cout << "PASS Lucien chained admission, five native growths and cloud searches, genuine Sun packet and Deathwing, logout and return reward\n";
}

void ExamineMartek(LootPlayer& rider, LootPlayer& watcher, Map& map, Creature& giver, bool original, uint32 admirerEntry)
{
    auto session = rider.GetSession();
    Require(giver.hasQuest(MartekQuest) && giver.hasInvolvedQuest(MartekQuest), "The real Martek must offer and receive his own tale");
    auto approach = giver.GetNearPosition(1.0f, 0.0f);
    map.PlayerRelocation(&rider, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), approach.GetOrientation());
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestGiverGUID = giver.GetGUID();
    request.QuestID = MartekQuest;
    session->HandleQuestGiverAcceptQuest(request);
    Require(rider.GetQuestStatus(MartekQuest) == QUEST_STATUS_INCOMPLETE, "Martek must accept the rewarded Lucien chapter");
    Tick(rider, 300);
    auto hogs = rider.GetSummonList(Hog);
    if (original)
    {
        Require(hogs->empty() && !rider.HasAura(MartekAura), "Original Martek acceptance must reproduce the missing hog and story");
        std::cout << "PASS expected-broken Martek baseline: real quest and previous reward without story activity\n";
        return;
    }

    auto phase = [&]
    {
        if (rider.NeedPhaseRecalculate)
            rider.GetPhaseMgr().Recalculate();
        if (rider.NeedPhaseUpdate)
            rider.GetPhaseMgr().Update();
    };
    auto ack = [&]
    {
        WorldPackets::Movement::MoveTeleportAck response{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        response.MoverGUID = rider.GetGUID();
        session->HandleMoveTeleportAck(response);
        phase();
    };
    auto objective = [&](uint32 entry) { return rider.GetQuestObjectiveData(MartekQuest, entry); };
    auto getHog = [&]()
    {
        phase();
        Require(hogs->size() == 1 && rider.HasAura(MartekAura) && rider.HasPhaseId(310), "One native hog and its private phase must publish");
        auto actor = map.GetCreature(hogs->front());
        Require(actor && actor->HasQuestObjectScope() && actor->CanTargetQuestObject(&rider) && !actor->CanTargetQuestObject(&watcher) &&
            actor->GetVehicleKit() && actor->m_templateSpells[0] == 87851, "The scoped hog must have its native boost");
        return actor;
    };
    auto root = getHog();
    watcher.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(MartekQuest), nullptr);
    auto summon = [&](uint32 entry) -> Creature*
    {
        auto guids = root->GetSummonList(entry);
        return guids->size() == 1 ? map.GetCreature(guids->front()) : nullptr;
    };
    auto tick = [&](uint32 elapsed)
    {
        root->Unit::Update(elapsed);
        root->AI()->UpdateAI(elapsed);
        map.MoveAllCreaturesInMoveList();
        Tick(rider, elapsed);
        phase();
    };
    auto gossip = [&](WorldSession& connection, Creature& actor)
    {
        WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        hello.Unit = actor.GetGUID();
        connection.HandleGossipHelloOpcode(hello);
        WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        select.GossipUnit = actor.GetGUID();
        select.GossipIndex = 0;
        connection.HandleGossipSelectOption(select);
    };
    auto move = [&](float x, float y, float z)
    {
        map.LoadGrid(x, y);
        map.CreatureRelocation(root, x, y, z, 0.7f);
        map.MoveAllCreaturesInMoveList();
        tick(200);
    };
    for (uint32 entry = 47123; entry <= 47126; ++entry)
        Require(summon(entry) && summon(entry)->CanTargetQuestObject(&rider) && !summon(entry)->CanTargetQuestObject(&watcher),
            "All four actual admirers must be present in the accepted scope");
    auto next = summon(admirerEntry);
    auto appearance = root->FindNearestCreature(46497, 8.0f);
    Require(appearance && appearance->CanTargetQuestObject(&rider) && !appearance->CanTargetQuestObject(&watcher),
        "The original pre-publication accessory must inherit the accepted scope");
    appearance->Unit::Update(100);
    Require(root->GetVehicleKit()->GetPassenger(3) == appearance, "Martek's appearance must board the real third-index seat");
    Require(!root->HandleSpellClick(&rider) && !root->HandleSpellClick(&watcher), "Ordinary spellclick may not bypass the choice");
    root->CastSpell(root, 87895, true);
    Require(!objective(Deathwing), "The native finale spell cannot skip the route");
    auto nextApproach = next->GetNearPosition(1.0f, 0.0f);
    map.PlayerRelocation(&watcher, nextApproach.GetPositionX(), nextApproach.GetPositionY(), nextApproach.GetPositionZ(), nextApproach.GetOrientation());
    gossip(*watcher.GetSession(), *next);
    Require(!watcher.GetVehicleBase() && !rider.GetVehicleBase() && !objective(47123), "An outsider cannot pick another player's admirer");
    map.PlayerRelocation(&rider, nextApproach.GetPositionX(), nextApproach.GetPositionY(), nextApproach.GetPositionZ(), nextApproach.GetOrientation());
    gossip(*session, *next);
    Tick(rider, 100);
    next->Unit::Update(100);
    tick(200);
    Require(root->GetVehicleKit()->GetPassenger(2) == &rider && root->GetVehicleKit()->GetPassenger(4) == next &&
        rider.GetUnitBeingMoved() == root && rider.GetVehicleBase() == root && objective(47123) == 1,
        "A native gossip choice must board the driver, actual admirer and appearance before choice credit");
    root->CastSpell(root, 87882, true);
    root->CastSpell(root, 87892, true);
    root->CastSpell(root, 87895, true);
    Require(!objective(47178) && !objective(47179) && !objective(Deathwing), "Raw native passenger-credit spells must require real stage receipts");

    WorldPackets::Spells::CastSpell input{WorldPacket(CMSG_CAST_SPELL)};
    input.Cast.SpellID = 87851;
    session->HandleCastSpellOpcode(input);
    Tick(rider, 300);
    root->Unit::Update(1500);
    Require(root->HasAura(87851), "The genuine action-bar boost must work after boarding");
    move(-7087.0f, -2752.0f, 234.0f);
    move(-6968.78f, -2873.13f, 196.61f);
    move(-6813.0f, -3038.0f, 226.0f);
    Require(!objective(47178) && !root->HasAura(87853), "Driving inside the canyon must not enable flight before its end");
    move(-6764.0f, -3179.0f, 226.0f);
    Require(objective(47178) == 1 && root->HasAura(87853) && !objective(47179), "Only the actual canyon endpoint may grant flight");
    if (admirerEntry == 47123)
    {
        sScriptMgr->OnPlayerBeforeLogout(&rider);
        ack();
        map.RemoveAllObjectsInRemoveList();
        Require(!rider.GetVehicleBase() && !rider.HasPhaseId(310) && objective(47123) == 1 && objective(47178) == 1 && !objective(47179),
            "Leaving during flight must remove the actual hog and phase while preserving earned milestones");
        gossip(*session, giver);
        root = getHog();
        next = summon(admirerEntry);
        appearance = root->FindNearestCreature(46497, 8.0f);
        Require(next && appearance, "An explicit retry must publish a new hog, accessory and admirer");
        appearance->Unit::Update(100);
        nextApproach = next->GetNearPosition(1.0f, 0.0f);
        map.PlayerRelocation(&rider, nextApproach.GetPositionX(), nextApproach.GetPositionY(), nextApproach.GetPositionZ(), nextApproach.GetOrientation());
        gossip(*session, *next);
        Tick(rider, 100);
        next->Unit::Update(100);
        tick(200);
        Require(rider.GetVehicleBase() == root && !root->HasAura(87853) && !objective(47179),
            "A retried ride must reach the canyon again before granting the real flight aura");
        move(-6764.0f, -3179.0f, 226.0f);
        Require(objective(47178) == 1 && root->HasAura(87853), "Repeating the route must preserve exactly one canyon receipt");
    }
    move(-6647.0f, -3109.0f, 240.0f);
    Require(!objective(47179) && !summon(Deathwing), "Passing below the pillar cannot satisfy arrival or publish Deathwing");
    move(-6709.0f, -3150.0f, 294.0f);
    move(-6647.0f, -3109.0f, 341.0f);
    Require(objective(47179) == 1 && summon(Deathwing) && summon(47157) && summon(47163) && !objective(Deathwing),
        "Real arrival at the pillar must publish the three scoped actors before finale credit");
    tick(2900);
    Require(!objective(Deathwing), "The first interruption is not the conclusion of the encounter");
    tick(2500);
    Require(objective(Deathwing) == 1 && rider.GetQuestStatus(MartekQuest) == QUEST_STATUS_COMPLETE,
        "The completed confrontation and interruption must count once without a Deathwing kill");
    Require(!watcher.GetQuestObjectiveData(MartekQuest, 47123) && !watcher.GetQuestObjectiveData(MartekQuest, 46471),
        "Another active party member must not receive the personal tale's credit");
    tick(3600);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!rider.GetVehicleBase() && !rider.HasPhaseId(310) && rider.GetExactDist2d(&giver) < 5.0f,
        "The finale must return the actual mover to Martek and remove the private phase");
    WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    response.QuestGiverGUID = giver.GetGUID();
    response.QuestID = MartekQuest;
    auto quest = sQuestDataStore->GetQuestTemplate(MartekQuest);
    auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID);
    Require(quest->PackageID == 17621 && choices, "Martek must retain his original reward package");
    for (auto item : *choices)
        if (rider.CanSelectQuestPackageItem(item))
        {
            response.ItemChoiceID = item->ItemID;
            break;
        }
    if (!response.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            response.ItemChoiceID = fallback->front()->ItemID;
    Require(response.ItemChoiceID > 0, "One original reward package item must be receivable");
    session->HandleQuestGiverChooseReward(response);
    Require(rider.GetQuestRewardStatus(MartekQuest) && rider.HasItemCount(response.ItemChoiceID), "The real Martek must reward the original item and completed story");
    std::cout << "PASS Martek private admirer " << admirerEntry << ", original seat receipts, canyon, flight, pillar, Deathwing, return and reward\n";
}

void ExamineStory(Races race, bool original, bool lucien, bool lucienOriginal, bool martek, bool martekOriginal, uint32 admirerEntry)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto fromSpawn = [&](uint32 guid)
    {
        auto data = sObjectMgr->GetCreatureData(guid);
        Require(data && data->mapid == 0, "An original Badlands storyteller or breadcrumb giver is missing");
        map.LoadGrid(data->posX, data->posY);
        auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, data->id, guid));
        Require(actor && actor->GetZoneId() == 3, "The real Badlands actor failed to appear");
        return actor;
    };
    auto storyteller = fromSpawn(StorytellerSpawn);
    auto lucienGiver = lucien ? fromSpawn(LucienSpawn) : nullptr;
    auto martekGiver = martek ? fromSpawn(MartekSpawn) : nullptr;
    auto starter = fromSpawn(Player::TeamForRace(race) == ALLIANCE ? 123982 : 124008);
    Require(storyteller->GetEntry() == Storyteller && starter->hasQuest(DownToScar), "The original breadcrumb and narrator must be intact");
    auto makeSession = [] { return new WorldSession(0, "Theldurin probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    auto session = makeSession();
    LootPlayer rider(session, map, uint64(StoryQuest) * 100 + race, starter->GetPosition());
    LootPlayer watcher(makeSession(), map, uint64(StoryQuest) * 100 + 50 + race, storyteller->GetPosition());
    for (auto player : {&rider, &watcher})
    {
        player->SetLevel(46);
        player->SetRace(race);
        player->setFactionForRace(race);
        player->InitDisplayIds();
        player->GetReputationMgr().LoadFromDB({});
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (auto field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto accept = [&](Creature& npc, uint32 quest)
    {
        WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        request.QuestGiverGUID = npc.GetGUID();
        request.QuestID = quest;
        session->HandleQuestGiverAcceptQuest(request);
    };
    auto reward = [&](uint32 quest)
    {
        WorldPackets::Quest::QuestGiverChooseReward response{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        response.QuestGiverGUID = storyteller->GetGUID();
        response.QuestID = quest;
        session->HandleQuestGiverChooseReward(response);
    };
    accept(*starter, DownToScar);
    Require(rider.GetQuestStatus(DownToScar) == QUEST_STATUS_COMPLETE, "The genuine breadcrumb should be accepted and ready for the trip");
    auto approach = storyteller->GetNearPosition(1.0f, 0.0f);
    map.PlayerRelocation(&rider, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), approach.GetOrientation());
    reward(DownToScar);
    Require(rider.GetQuestRewardStatus(DownToScar), "The real storyteller must receive the breadcrumb");
    accept(*storyteller, StoryQuest);
    Require(rider.GetQuestStatus(StoryQuest) == QUEST_STATUS_INCOMPLETE, "Player must have the actual story in the log");
    Tick(rider, 300);
    if (original)
    {
        Require(!rider.GetVehicle() && !rider.HasAura(StoryAura) && rider.GetSummonList(Theldurin)->empty(),
            "Counterfactual must reproduce accepting the story with no original scene or actors");
        std::cout << "PASS expected-broken baseline: the first tale accepts without publishing its native scene\n";
        return;
    }

    auto vehicle = [&] { return rider.GetVehicleCreatureBase(); };
    auto updatePhase = [&]
    {
        if (rider.NeedPhaseRecalculate)
            rider.GetPhaseMgr().Recalculate();
        if (rider.NeedPhaseUpdate)
            rider.GetPhaseMgr().Update();
    };
    auto checkVehicle = [&]
    {
        updatePhase();
        auto root = vehicle();
        Require(root && root->GetEntry() == Theldurin && root->GetVehicleKit()->GetPassenger(0) == &rider && rider.GetUnitBeingMoved() == root &&
            root->m_templateSpells[0] == Fist && root->HasQuestObjectScope() && rider.HasAura(StoryAura) && rider.GetPhases().count(293),
            "Authentic vehicle, seat, mover, Fist and story phase must be present");
        return root;
    };
    auto root = checkVehicle();
    auto tick = [&](Creature& shell, uint32 elapsed)
    {
        shell.AI()->UpdateAI(elapsed);
        map.MoveAllCreaturesInMoveList();
        Tick(rider, elapsed);
    };
    auto ack = [&]
    {
        WorldPackets::Movement::MoveTeleportAck response{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
        response.MoverGUID = rider.GetGUID();
        session->HandleMoveTeleportAck(response);
        updatePhase();
    };
    rider.ExitVehicle();
    tick(*root, 100);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle() && !rider.HasAura(StoryAura) && !rider.GetPhases().count(293) && !rider.IsBeingTeleported() && rider.GetExactDist2d(storyteller) < 5.0f &&
        rider.GetQuestStatus(StoryQuest) == QUEST_STATUS_INCOMPLETE, "Early dismount must clean up at the real story teller without progress");
    auto restart = [&]
    {
        Require(sScriptMgr->OnGossipHello(&rider, storyteller), "The native retry option must be offered for the actual active quest");
        Require(sScriptMgr->OnGossipSelect(&rider, storyteller, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1), "The exact restart option must begin the genuine route");
        Tick(rider, 300);
        return checkVehicle();
    };
    restart();
    sScriptMgr->OnPlayerBeforeLogout(&rider);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle() && !rider.HasAura(StoryAura) && !rider.GetPhases().count(293) && rider.GetExactDist2d(storyteller) < 5.0f,
        "Logout cleanup must leave the rider at the quest giver without the story phase");
    root = restart();
    tick(*root, 500);
    tick(*root, 4200);
    Require(!rider.GetQuestObjectiveData(StoryQuest, Deathwing), "The opening flyby must not satisfy the Deathwing objective");
    // The party member represents an accepted player who left their own story.
    watcher.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(StoryQuest), nullptr);
    StoryParty party(rider, watcher);

    auto aim = [&](WorldObject const& target, float distance, float direction)
    {
        float x = target.GetPositionX() + std::cos(direction) * distance;
        float y = target.GetPositionY() + std::sin(direction) * distance;
        float z = map.GetHeight(root->GetPhases(), x, y, target.GetPositionZ() + 8.0f, true, 30.0f, nullptr, root);
        Require(z > INVALID_HEIGHT, "The original canyon floor must support the vehicle");
        root->StopMoving();
        map.LoadGrid(x, y);
        map.CreatureRelocation(root, x, y, z, direction + float(M_PI));
        map.MoveAllCreaturesInMoveList();
        map.PlayerRelocation(&watcher, x + 1.0f, y, z, direction);
    };
    auto punch = [&]
    {
        root->m_CreatureSpellCooldowns.erase(Fist);
        WorldPackets::Spells::CastSpell input{WorldPacket(CMSG_CAST_SPELL)};
        input.Cast.SpellID = Fist;
        session->HandleCastSpellOpcode(input);
        Tick(rider, 500);
        root->Unit::Update(500);
        map.MoveAllCreaturesInMoveList();
        Tick(rider, 200);
        Tick(watcher, 200);
    };
    auto privateSummons = [&](uint32 entry)
    {
        std::list<Creature*> entries;
        for (auto const& guid : *root->GetSummonList(entry))
            if (auto actor = map.GetCreature(guid))
                entries.push_back(actor);
        return entries;
    };
    std::list<GameObject*> rocks;
    root->GetGameObjectListWithEntryInGrid(rocks, Heap, 100.0f);
    Require(!rocks.empty(), "The original rock heaps must publish on the real terrain");
    auto obstacle = rocks.front();
    Require(obstacle->HasQuestObjectScope() && obstacle->CanTargetQuestObject(&rider) && !obstacle->CanTargetQuestObject(&watcher),
        "A real rock heap must be private to the accepted attempt");
    for (auto rock : rocks)
        rock->Update(15000);
    aim(*obstacle, 2.0f, 1.2f);
    punch();
    Require(root->IsAlive() && vehicle() == root, "A Fist cast must preserve the live controlled vehicle");
    Require(obstacle->GetGoState() != GO_STATE_READY || obstacle->getLootState() == GO_ACTIVATED, "Native Fist must open a real rock heap");
    obstacle->Update(10);
    Require(obstacle->getLootState() == GO_ACTIVATED, "The broken barrier must leave the owner's route open");
    aim(*obstacle, 2.0f, 1.2f);
    punch();
    Require(std::count_if(rocks.begin(), rocks.end(), [](GameObject const* rock) { return rock->getLootState() == GO_ACTIVATED; }) == 2,
        "A second real punch must open the next intact heap instead of selecting the open one again");

    auto elements = privateSummons(Elemental);
    Require(elements.size() >= 5, "Five private native story enemies must be available");
    for (auto enemy : elements)
    {
        if (rider.GetQuestObjectiveData(StoryQuest, Elemental) >= 5)
            break;
        if (!enemy->IsAlive())
            continue;
        Require(enemy->CanTargetQuestObject(&rider) && !enemy->CanTargetQuestObject(&watcher), "A native story enemy leaked outside its owner scope");
        aim(*enemy, 4.0f, 2.4f);
        punch();
        Require(!enemy->IsAlive(), "The real vehicle action must knock out the actual rock elemental");
    }
    Require(rider.GetQuestObjectiveData(StoryQuest, Elemental) == 5 && !rider.GetQuestObjectiveData(StoryQuest, Deathwing) &&
        !watcher.GetQuestObjectiveData(StoryQuest, Elemental),
        "The genuine private deaths must count exactly five without skipping Deathwing");
    map.LoadGrid(-6747.0f, -3190.0f);
    map.CreatureRelocation(root, -6762.0f, -3179.0f, 226.0f, 5.6f);
    map.MoveAllCreaturesInMoveList();
    tick(*root, 100);
    auto dragons = privateSummons(Deathwing);
    Require(dragons.size() == 1, "One real Deathwing must publish at the authenticated confrontation");
    auto target = dragons.front();
    aim(*target, 4.0f, 2.4f);
    punch();
    Require(!target->IsAlive() && rider.GetQuestStatus(StoryQuest) == QUEST_STATUS_COMPLETE &&
        rider.GetQuestObjectiveData(StoryQuest, Deathwing) == 1 && !watcher.GetQuestObjectiveData(StoryQuest, Deathwing),
        "The final original actor and actual punch must complete only the rider's quest");
    tick(*root, 100);
    ack();
    map.RemoveAllObjectsInRemoveList();
    Require(!vehicle() && !rider.HasAura(StoryAura) && !rider.GetPhases().count(293) && rider.GetExactDist2d(storyteller) < 5.0f,
        "The native return must restore the correct mover and storyteller position");
    reward(StoryQuest);
    Require(rider.GetQuestRewardStatus(StoryQuest), "The real Theldurin must accept the completed story");
    std::cout << "PASS Theldurin breadcrumb, genuine vehicle, private heap, five actual deaths, Deathwing, retry, return and reward for " << unsigned(race) << '\n';
    if (martek)
        Require(!rider.CanTakeQuest(sQuestDataStore->GetQuestTemplate(MartekQuest), false), "Martek must be unavailable before actually rewarding Lucien");
    if (lucien)
        ExamineLucien(rider, watcher, map, *lucienGiver, lucienOriginal);
    if (martek)
        ExamineMartek(rider, watcher, map, *martekGiver, martekOriginal, admirerEntry);
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "Native reward requires the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeBadlandsTheldurin.Baseline", false);
        bool const martek = sConfigMgr->GetBoolDefault("NativeBadlandsMartek.Enabled", false);
        bool const martekOriginal = sConfigMgr->GetBoolDefault("NativeBadlandsMartek.Baseline", false);
        bool const lucien = martek || sConfigMgr->GetBoolDefault("NativeBadlandsLucien.Enabled", false);
        bool const lucienOriginal = sConfigMgr->GetBoolDefault("NativeBadlandsLucien.Baseline", false);
        LoadStory(original, lucien, lucienOriginal, martek, martekOriginal);
        ExamineStory(RACE_HUMAN, original, lucien, lucienOriginal, martek, martekOriginal, 47123);
        ExamineStory(RACE_ORC, original, lucien, lucienOriginal, martek, martekOriginal, 47125);
        if (martek && !martekOriginal)
        {
            ExamineStory(RACE_DWARF, false, true, false, true, false, 47124);
            ExamineStory(RACE_TROLL, false, true, false, true, false, 47126);
        }
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
        std::cerr << error.what() << '\n';
        return 1;
    }
}

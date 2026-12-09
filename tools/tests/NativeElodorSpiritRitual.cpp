#define FROSTWALL_OLIN_NATIVE_SUPPORT_ONLY
#include "NativeFrostwallOlin.cpp"
#include "SmartScriptMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "Group.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"

void AddSC_elodor_spirit_ritual();

namespace
{
constexpr uint32 Zone = 6719;
constexpr uint32 TrustNoOne = 35552, Warning = 34791, Speaker = 34789;
constexpr uint32 Begun = 82547, Defended = 82548;
constexpr uint32 Shrakun = 82543, Spirit = 82545, Imp = 82544;

void LoadRitual()
{
    auto characterSchema = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterSchema && characterSchema->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database");
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34154,34564,34787,34789,34791,34792,35552)");
    LoadBarrensQuests(query.c_str(), 7);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(353268,353270,353271,353272,353296,353297)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34789,34792)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34791,34789)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6719 AND entry BETWEEN 56 AND 58");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6719 AND SourceEntry BETWEEN 56 AND 58) "
        "OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(80073,88972,77582,82543,82545)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(34789,34792)) OR (SourceTypeOrReferenceId=15 AND SourceGroup=16690)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(80073,88972,77582,82543,82545)) "
        "OR (source_type=9 AND entryorguid IN(8007300,8897200,8897201,8897202,8897203,8254500))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(80073,80076,80078,80079,88972,77582,82543,82545)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry IN(82543,82545)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position "
        "WHERE ID IN(161671,161725,161726,161728,161706,161720,161721,165611,165619,165612)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE achievement_criteria_data AS SELECT * FROM legion_world.achievement_criteria_data WHERE 0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=16690");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16690");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=24245");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_summon_groups AS SELECT * FROM legion_world.creature_summon_groups WHERE summonerId=82545");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadTempSummons();
    sCreatureTextMgr->LoadCreatureTexts();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 1100000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 1100000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1116, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void SendRitualSelection(LootPlayer& player, Creature& maladaar)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = maladaar.GetGUID();
    select.GossipID = 16690;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

bool SelectRitual(LootPlayer& player, Creature& maladaar)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = maladaar.GetGUID();
    player.PlayerTalkClass->ClearMenus();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    if (menu.GetMenuId() != 16690 || !menu.GetItem(0))
        return false;
    SendRitualSelection(player, maladaar);
    return true;
}

std::list<Creature*> FindRitualActors(Creature& maladaar, uint32 entry)
{
    std::list<Creature*> actors;
    maladaar.GetCreatureListWithEntryInGrid(actors, entry, 70.0f);
    return actors;
}

void CheckRitual()
{
    LoadRitual();
#ifndef ELODOR_RITUAL_ORIGINAL_BUILD
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_elodor_spirit_ritual();
    sScriptMgr->SwapScriptContext(true);
#endif
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    auto const altar = SpawnPoint(353270);
    auto const edge = SpawnPoint(353297);
    Group party;
    LootPlayer first(KeepSession(field, "Ritual petitioner"), field, 347890, altar);
    LootPlayer second(KeepSession(field, "Second petitioner"), field, 347891, altar);
    LootPlayer partner(KeepSession(field, "Ritual group partner"), field, 347892, altar);
    for (LootPlayer* player : {&first, &second, &partner})
    {
        PrepareVisitor(*player, RACE_HUMAN);
        player->SetLevel(91);
        player->SetMaxHealth(1000000);
        player->SetHealth(player->GetMaxHealth());
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
        player->GetAchievementMgr()->CheckAllAchievementCriteria(player);
        player->SetRewardedQuest(35552);
        player->SetRewardedQuest(Warning);
        player->UpdateZone(Zone, 7120);
        Advance(*player, 300);
        auto& questgiver = FindActor(*player, 80073, 353270);
        Accept(*player, questgiver, Speaker);
        Advance(*player, 300);
        Require(player->GetQuestStatus(Speaker) == QUEST_STATUS_INCOMPLETE, "The original ritual quest was unavailable");
        Move(*player, edge);
        Advance(*player, 300);
    }

    auto& maladaar = FindActor(first, 88972, 353297);
    Require(first.HasPhaseId(2550) && first.canSeeOrDetect(&maladaar), "The original cliff actors did not phase in");
    auto pump = [&](uint32 ms)
    {
        for (uint32 elapsed = 0; elapsed < ms; elapsed += 100)
        {
            for (LootPlayer* player : {&first, &second, &partner})
                Advance(*player, 100);
            maladaar.Update(100);
            for (uint32 entry : {Shrakun, Spirit, Imp})
                for (Creature* actor : FindRitualActors(maladaar, entry))
                    actor->Update(100);
        }
    };
    Require(SelectRitual(first, maladaar), "The original gossip option was not offered");
    pump(4000);
    Require(first.GetQuestObjectiveData(Speaker, Begun) == 1, "The original start did not credit its caller");
    Require(second.GetQuestObjectiveData(Speaker, Begun) == 0, "A foreign visitor got the initial credit");

#ifdef ELODOR_RITUAL_ORIGINAL_BUILD
    Require(SelectRitual(second, maladaar), "The original public gossip was not available to the second player");
    pump(25000);
    auto demons = FindRitualActors(maladaar, Shrakun);
    Require(second.GetQuestObjectiveData(Speaker, Begun) == 1 && demons.size() == 1 &&
        first.canSeeOrDetect(demons.front()) && second.canSeeOrDetect(demons.front()),
        "The original overlapping ritual counterfactual did not reproduce");
    std::cout << "EXPECTED COUNTERFACTUAL a second selection overwrites the active public ritual\n";
    pump(22000);
    Creature* shrakun = demons.front();
    Require(!shrakun->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE), "Shrakun never completed the original landing");
    shrakun->LowerPlayerDamageReq(shrakun->GetMaxHealth());
    second.Kill(shrakun, false);
    pump(63000);
    Require(FindRitualActors(maladaar, Imp).size() == 5 && second.GetQuestObjectiveData(Speaker, Defended) == 1 &&
        !first.GetQuestObjectiveData(Speaker, Defended), "The old timed defense failure did not reproduce");
    std::cout << "EXPECTED COUNTERFACTUAL the second petitioner gets defense credit with all five imps alive\n";
#else
    SelectRitual(second, maladaar);
    SendRitualSelection(second, maladaar);
    pump(4000);
    Require(!second.GetQuestObjectiveData(Speaker, Begun), "A second request took over the active ritual");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = first.FindQuestSlot(Speaker);
    first.GetSession()->HandleQuestLogRemoveQuest(abandon);
    pump(24000);
    Require(FindRitualActors(maladaar, Shrakun).empty(), "An abandoned ritual still summoned its demon");
    Require(first.GetQuestStatus(Speaker) == QUEST_STATUS_NONE, "The abandoned quest restored itself");

    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(347890, 0);
    for (LootPlayer* member : {&second, &partner})
    {
        member->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }
    Require(SelectRitual(second, maladaar), "The abandoned ritual kept the public altar busy");
    pump(21000);
    auto demons = FindRitualActors(maladaar, Shrakun);
    Require(demons.size() == 1, "The actual restart did not summon exactly one Shrakun");
    std::cout << "Speaker for the Dead party start owner=" << second.GetQuestObjectiveData(Speaker, Begun)
        << " partner=" << partner.GetQuestObjectiveData(Speaker, Begun) << " distance=" << maladaar.GetDistance(&partner)
        << " allowed=" << partner.IsAtGroupRewardDistance(&maladaar) << " members=" << party.GetMembersCount()
        << " firstref=" << bool(party.GetFirstMember()) << '\n';
    Require(second.GetQuestObjectiveData(Speaker, Begun) == 1 && partner.GetQuestObjectiveData(Speaker, Begun) == 1,
        "An actual nearby party failed to receive native initial credit");
    Creature* shrakun = demons.front();
    pump(9000);
    Require(!shrakun->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE), "Shrakun did not finish its original jump and path");
    LootPet pet(partner, field);
    pet.m_ControlledByPlayer = true;
    pet.Relocate(shrakun->GetPosition());
    pet.SetPhaseId(partner.GetPhases(), false);
    shrakun->LowerPlayerDamageReq(shrakun->GetMaxHealth());
    pet.Kill(shrakun, false);
    pump(63000);

    auto imps = FindRitualActors(maladaar, Imp);
    Require(imps.size() == 5 && !second.GetQuestObjectiveData(Speaker, Defended) &&
        !partner.GetQuestObjectiveData(Speaker, Defended), "The authored five-imp wave did not hold defense credit");
    for (Creature* imp : imps)
    {
        Require(imp->IsAlive(), "The ritual imp arrived dead");
        imp->LowerPlayerDamageReq(imp->GetMaxHealth());
        if (imp == imps.back())
        {
            pet.Relocate(imp->GetPosition());
            pet.Kill(imp, false);
        }
        else
            second.Kill(imp, false);
        pump(200);
        if (imp != imps.back())
            Require(!second.GetQuestObjectiveData(Speaker, Defended), "A partial wave advanced the defense");
    }
    Require(second.GetQuestObjectiveData(Speaker, Defended) == 1 && partner.GetQuestObjectiveData(Speaker, Defended) == 1 &&
        second.GetQuestStatus(Speaker) == QUEST_STATUS_COMPLETE && first.GetQuestStatus(Speaker) == QUEST_STATUS_NONE,
        "The real final kill did not complete exactly the active ritual and its eligible group");
    SendRitualSelection(second, maladaar);
    pump(23500);
    Require(FindRitualActors(maladaar, Spirit).empty() && FindRitualActors(maladaar, Imp).empty(),
        "The completed ritual left its encounter actors running");
    Move(second, edge);
    Reward(second, maladaar, Speaker);
    Require(second.GetQuestRewardStatus(Speaker), "The original ritual Maladaar did not accept the defense");
    Accept(second, maladaar, 34792);
    Require(second.GetQuestStatus(34792) == QUEST_STATUS_INCOMPLETE, "The original traitor quest was not offered");
    second.SetGroup(nullptr);
    partner.SetGroup(nullptr);
    std::cout << "PASS Speaker for the Dead admission, abandonment, native party and pet combat, five-imp defense and actual reward\n";
#endif

    for (LootPlayer* player : {&first, &second, &partner})
        player->GetSession()->SetPlayer(nullptr);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRitual, false); }

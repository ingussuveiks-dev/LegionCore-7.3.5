#define GARRISON_SMOKE_NATIVE_SUPPORT_ONLY
#include "NativeGarrisonSmoke.cpp"
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "Group.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"
#include "SmartScriptMgr.h"

void AddSC_wod_nagrand_ring_of_trials();

namespace
{
constexpr uint32 Dexyl = 79188, Guzrug = 79189, Crushmaul = 76702;
constexpr uint32 CrushmaulQuest = 34662, CrushmaulStartCredit = 79710;
constexpr uint64 DexylSpawn = 318290, GuzrugSpawn = 318430;
constexpr std::array<uint32, 5> Opponents{Crushmaul, 82670, 86146, 79690, 79490};
constexpr std::array<uint32, 5> StartCredits{CrushmaulStartCredit, 79713, 79714, 79715, 79717};

void LoadRing()
{
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    std::string query =
#include "NativeGarrisonSmoke.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34662,34663,34664,34665,34666,35921,35922)");
    LoadBarrensQuests(query.c_str(), 7);
    // The full QuestData loader also builds the reverse links from both Bread and Circuses rows.
    for (uint32 prerequisite : {35921u, 35922u})
        if (auto row = WorldDatabase.PQuery("SELECT NextQuestID FROM quest_template_addon WHERE ID=%u", prerequisite))
            if (row->Fetch()[0].GetUInt32() == CrushmaulQuest)
                const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(CrushmaulQuest))->prevQuests.push_back(prerequisite);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(318290,318360,318430,318275,318280,378832,378834)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34662,34663,34664,34665,34666,35921,35922)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34662,34663,34664,34665,34666,35921,35922)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=16416");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=16416");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextID FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6755 AND entry=33");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=6755 AND SourceEntry=33) OR (SourceTypeOrReferenceId=15 AND SourceGroup=16416) OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(34662,34663,34664,34665,34666,35921,35922))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE (source_type=0 AND entryorguid IN(79188,79189,76702,82238,82239,79483,79496,79690,82670,86146,79480,79490)) OR (source_type=9 AND entryorguid BETWEEN 7918900 AND 7918904)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(79188,79189,76702,82238,82239,79483,79496,79690,82670,86146,79480,79490)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=79483");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(79483,79690,82670,86146)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura IN(79483,79690,82670,86146)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sCreatureTextMgr->LoadCreatureTexts();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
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

void Select(LootPlayer& player, Creature& guzrug, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = guzrug.GetGUID();
    select.GossipID = 16416;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

bool Begin(LootPlayer& player, Creature& guzrug, uint32 option = 0)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = guzrug.GetGUID();
    player.PlayerTalkClass->ClearMenus();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    if (menu.GetMenuId() != 16416 || !menu.GetItem(option))
        return false;
    Select(player, guzrug, option);
    return true;
}

std::list<Creature*> FindOpponents(Creature& guzrug, uint32 entry)
{
    std::list<Creature*> contenders;
    guzrug.GetCreatureListWithEntryInGrid(contenders, entry, 110.f);
    contenders.remove_if([](Creature* creature) { return !creature->IsAlive() || creature->IsDespawn(); });
    return contenders;
}

void AdvanceRing(Map& field, Creature& guzrug, LootPlayer& player, uint32 time, uint32 entry = Crushmaul)
{
    for (uint32 elapsed = 0; elapsed < time; elapsed += 100)
    {
        guzrug.Update(100);
        for (auto* creature : FindOpponents(guzrug, entry))
            creature->Update(100);
        Tick(player, 100);
        field.MoveAllCreaturesInMoveList();
        field.RemoveAllObjectsInRemoveList();
    }
}

void UpdatePhase(LootPlayer& player, uint32 area)
{
    player.UpdateZone(6755, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void CompleteTrial(LootPlayer& player, Map& field, Creature& guzrug, Creature& dexyl, uint32 round, bool withPet, LootPlayer* partner = nullptr)
{
    uint32 const entry = Opponents[round];
    uint32 const quest = CrushmaulQuest + round;
    auto active = FindOpponents(guzrug, entry);
    Require(active.size() == 1, "The active trial did not have exactly one native opponent");
    auto& enemy = *active.front();
    Require(enemy.GetPositionZ() < 145.f && enemy.GetPositionZ() > 125.f,
        "The contender did not reach the arena floor from the native path or jump");
    Move(player, enemy.GetPosition());
    auto strike = [&](Unit& attacker)
    {
        auto const damage = uint32(std::ceil(enemy.GetHealth(&attacker) * enemy.GetHealthMultiplierForTarget(&attacker))) + 1;
        attacker.DealDamage(&enemy, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (withPet)
    {
        LootPlayer& owner = partner ? *partner : player;
        Move(owner, enemy.GetPosition());
        LootPet pet(owner, field);
        pet.m_ControlledByPlayer = true;
        pet.SetPhaseId(owner.GetPhases(), false);
        pet.SetPhaseMask(owner.GetPhaseMask(), false);
        strike(pet);
    }
    else
        strike(player);
    AdvanceRing(field, guzrug, player, 500, entry);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, entry) == 1,
        "The contestant's actual death did not complete the active trial");
    if (partner)
    {
        Tick(*partner, 200);
        Require(partner->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && partner->GetQuestObjectiveData(quest, entry) == 1,
            "Native pet combat did not credit both eligible party members");
    }
    Move(player, SpawnPoint(DexylSpawn));
    UpdatePhase(player, 7073);
    Reward(player, dexyl, quest);
    Require(player.GetQuestRewardStatus(quest), "Dexyl did not reward the finished trial");
}

void RunTrials(uint8 race, bool baseline)
{
    Map field(1116, 0, 0, DIFFICULTY_NONE);
    Group party;
    LootPlayer player(KeepSession(field, "Ring of Trials"), field, 346621 + race, SpawnPoint(DexylSpawn));
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetMaxHealth(1000000);
    player.SetHealth(player.GetMaxHealth());
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    auto& dexyl = FindActor(player, Dexyl, DexylSpawn);
    Accept(player, dexyl, CrushmaulQuest);
    Require(player.GetQuestStatus(CrushmaulQuest) == QUEST_STATUS_NONE, "The arena opened before Bread and Circuses");
    player.SetRewardedQuest(race == RACE_ORC ? 35922 : 35921);
    Accept(player, dexyl, CrushmaulQuest);
    Require(player.GetQuestStatus(CrushmaulQuest) == QUEST_STATUS_INCOMPLETE, "Dexyl did not start the first original trial");
    std::unique_ptr<LootPlayer> partner;
    if (!baseline && race == RACE_HUMAN)
    {
        partner = std::make_unique<LootPlayer>(KeepSession(field, "Ring of Trials partner"), field, 346629, SpawnPoint(DexylSpawn));
        PrepareVisitor(*partner, race);
        partner->SetLevel(100);
        partner->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(partner->getLevel()));
        partner->SetRewardedQuest(35921);
        Accept(*partner, dexyl, CrushmaulQuest);
        Require(partner->GetQuestStatus(CrushmaulQuest) == QUEST_STATUS_INCOMPLETE, "Dexyl did not admit the test partner");
        party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(346621, 0);
        for (auto* member : {&player, partner.get()})
        {
            member->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
        Move(*partner, SpawnPoint(GuzrugSpawn));
        UpdatePhase(*partner, 7092);
    }
    Move(player, SpawnPoint(GuzrugSpawn));
    UpdatePhase(player, 7092);
    auto* guzrug = field.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1116, Guzrug, GuzrugSpawn));
    Require(guzrug && player.canSeeOrDetect(guzrug), "The original active Guzrug was not visible");
    Require(Begin(player, *guzrug), "Guzrug did not offer the original first trial option");
    AdvanceRing(field, *guzrug, player, 16000);
    auto first = FindOpponents(*guzrug, Crushmaul);
    Require(first.size() == 1 && player.GetQuestObjectiveData(CrushmaulQuest, CrushmaulStartCredit) == 1,
        "Original gossip did not start an actual first trial");
    bool const replayOffered = Begin(player, *guzrug);
    AdvanceRing(field, *guzrug, player, 16000);
    auto afterReplay = FindOpponents(*guzrug, Crushmaul);

    auto coordinates = WorldDatabase.Query("SELECT position_x,position_y,position_z FROM waypoints WHERE entry=79483 AND pointid=1");
    Require(bool(coordinates), "The original arena waypoint was absent");
    auto points = coordinates->Fetch();
    float const floor = field.GetHeight(points[0].GetFloat(), points[1].GetFloat(), 140.f);
    if (baseline)
    {
        Require(floor >= 130.5f && floor < 130.7f && points[2].GetFloat() > floor + 1900.f && replayOffered && afterReplay.size() == 2,
            "Native arena baseline did not reproduce both defects");
        std::cout << "EXPECTED COUNTERFACTUAL arena waypoint=" << points[2].GetFloat() << " floor=" << floor
                  << " replay offered=" << replayOffered << " contenders after replay=" << afterReplay.size() << '\n';
    }
    else
    {
        Require(std::abs(floor - points[2].GetFloat()) < 0.1f && afterReplay.size() == 1 && afterReplay.front() == first.front(),
            "The waypoint remained off the arena floor or replay started a second opponent");
        Require(!guzrug->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "Guzrug reopened while the trial was active");
        if (partner)
        {
            Require(partner->GetQuestObjectiveData(CrushmaulQuest, CrushmaulStartCredit) == 1,
                "Native timed actions did not credit the second eligible party member");
            Select(*partner, *guzrug, 0);
            AdvanceRing(field, *guzrug, player, 500);
            Require(FindOpponents(*guzrug, Crushmaul).size() == 1, "A second party member started a duplicate opponent");
        }
        else
        {
            WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
            abandon.Entry = player.FindQuestSlot(CrushmaulQuest);
            player.GetSession()->HandleQuestLogRemoveQuest(abandon);
            AdvanceRing(field, *guzrug, player, 121000);
            Require(FindOpponents(*guzrug, Crushmaul).empty() && guzrug->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP),
                "The timed-out native opponent left the ring locked after abandonment");
            Move(player, SpawnPoint(DexylSpawn));
            UpdatePhase(player, 7073);
            Accept(player, dexyl, CrushmaulQuest);
            Move(player, SpawnPoint(GuzrugSpawn));
            UpdatePhase(player, 7092);
            Require(Begin(player, *guzrug), "The first trial could not be restarted after native timeout");
            AdvanceRing(field, *guzrug, player, 16000);
        }
        CompleteTrial(player, field, *guzrug, dexyl, 0, true, partner.get());
        if (partner)
        {
            player.SetGroup(nullptr);
            partner->SetGroup(nullptr);
            partner->GetSession()->SetPlayer(nullptr);
        }
        for (uint32 round = 1; round < Opponents.size(); ++round)
        {
            Accept(player, dexyl, CrushmaulQuest + round);
            Require(player.GetQuestStatus(CrushmaulQuest + round) == QUEST_STATUS_INCOMPLETE, "Dexyl did not admit the next trial");
            Move(player, SpawnPoint(GuzrugSpawn));
            UpdatePhase(player, 7092);
            Require(Begin(player, *guzrug, round), "Guzrug did not reopen the next trial after the previous death");
            Select(player, *guzrug, round);
            AdvanceRing(field, *guzrug, player, 20000, Opponents[round]);
            Require(player.GetQuestObjectiveData(CrushmaulQuest + round, StartCredits[round]) == 1,
                "The original timed action did not award its start credit");
            CompleteTrial(player, field, *guzrug, dexyl, round, round % 2 == 0);
        }
        std::cout << "PASS all five original trials use one contender and reach Dexyl's rewards for "
                  << (race == RACE_ORC ? "Horde" : "Alliance") << '\n';
    }
    player.GetSession()->SetPlayer(nullptr);
}

void CheckRing()
{
    bool const baseline = std::getenv("QIANA_RECRUITMENT_BASELINE") != nullptr;
    LoadRing();
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_wod_nagrand_ring_of_trials();
        sScriptMgr->SwapScriptContext(true);
    }
    RunTrials(RACE_HUMAN, baseline);
    if (!baseline)
        RunTrials(RACE_ORC, false);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRing, false); }

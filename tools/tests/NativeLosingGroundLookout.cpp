#define main ClutchLootProbeMain
#include "NativeClutchAndRavasaurLoot.cpp"
#undef main
#include "CreatureTextMgr.h"
#include "GroupMgr.h"
#include "LosingGround.h"
#include "NespirahContact.h"
#include "NespirahEscape.h"
#include "../../src/server/scripts/EasternKingdoms/vashjir_losing_ground.h"
#include "../../src/server/scripts/EasternKingdoms/vashjir_nespirah_escape.h"

namespace
{
void LoadLosingGroundLookouts(char const* migration, char const* rideMigration)
{
    std::string const quests = "(25755,25892,25893,25966,25967,25968)";
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN" + quests);
    LoadBarrensQuests(query.c_str(), 6);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(160842,161002,161003,161693,161901,161905,161907,163836)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE entry IN(39881,40642,40917,40919,41160,41436,41484,41562,41776,41779,48836,48901,48908)");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN" + quests + ") OR (SourceTypeOrReferenceId=13 AND SourceEntry=77292) "
        "OR (SourceTypeOrReferenceId=18 AND SourceGroup=48901)").c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID IN(41562,41779)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(41776,48901)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=86358");
    for (char const* table : {"creature_template", "creature_text", "conditions", "npc_spellclick_spells", "spell_script_names"})
    {
        auto shadow = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
        Require(shadow && shadow->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
            "The Losing Ground regression only writes to connection-local fixtures");
    }
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID,Text(64))");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    WorldDatabase.DirectExecute("ALTER TABLE npc_spellclick_spells ADD PRIMARY KEY(npc_entry,spell_id)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    // The isolated snapshot predates the deployed Swiftfin click instruction.
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES(86358,'spell_vashjir_swiftfin_instruction')");
    WorldDatabase.DirectExecute("INSERT IGNORE INTO npc_spellclick_spells (npc_entry,spell_id,cast_flags,user_type) VALUES(41776,86358,1,0)");
    for (char const* path : {migration, rideMigration})
        if (path)
        {
            std::ifstream contents(path);
            Require(bool(contents), "A Losing Ground migration could not be opened");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    RegisterSpellScript(spell_vashjir_swiftfin_instruction);
    if (migration)
        RegisterCreatureAI(npc_vashjir_injured_lookout);
    if (rideMigration)
        RegisterCreatureAI(npc_vashjir_losing_ground_seahorse);
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void ApproachLookout(LootPlayer& player, Creature& lookout, float east = 0.f)
{
    auto place = lookout.GetPosition();
    place.m_positionZ += 1.f;
    place.m_positionX += east;
    Move(player, place);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    lookout.AI()->MoveInLineOfSight_Safe(&player);
}

void CheckLosingGroundLookouts()
{
    char const* migration = std::getenv("LEGION_LOSING_GROUND_LOOKOUT_MIGRATION");
    LoadLosingGroundLookouts(migration, nullptr);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    uint32 const quest = horde ? 25967 : 25892;
    uint32 const vision = horde ? 25966 : 25755;
    uint32 const next = horde ? 25968 : 25893;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& speaker = horde ? Actor(map, 40919, 161907) : Actor(map, 39881, 161905);
    auto& alliance = Actor(map, 41562, 161002);
    auto& hordeLookout = Actor(map, 41779, 161003);
    Creature& lookout = horde ? hordeLookout : alliance;
    Creature& wrong = horde ? alliance : hordeLookout;
    auto& end = horde ? Actor(map, 40917, 161693) : Actor(map, 40642, 160842);
    LootPlayer player(KeepSession(map, "Vashj'ir forward lookout"), map, 6601996, speaker.GetPosition());
    auto const race = horde ? RACE_ORC : RACE_HUMAN;
    PrepareVisitor(player, race);
    player.SetLevel(82);
    Accept(player, speaker, quest);
    Require(!player.IsActiveQuest(quest), "The current native quest started before the real second vision reward");
    player.SetRewardedQuest(vision);
    Accept(player, speaker, quest);
    Require(player.IsActiveQuest(quest), "The current native quest did not start after the second vision reward state");

    if (!migration)
    {
        ApproachLookout(player, lookout);
        Require(lookout.IsWithinLOSInMap(&player) && !player.GetQuestObjectiveData(quest, lookout.GetEntry()),
            "The baseline needs the absent forward post report from its authentic lookout");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL the reachable original injured lookout did not report the attack or give progress\n";
        return;
    }

    ApproachLookout(player, wrong);
    ApproachLookout(player, lookout, 55.f);
    Require(!player.GetQuestObjectiveData(quest, lookout.GetEntry()), "The wrong actor or distant approach advanced Losing Ground");
    {
        CollectionPet scout(player, map);
        scout.Relocate(lookout.GetPosition());
        lookout.AI()->MoveInLineOfSight_Safe(&scout);
        Require(!player.GetQuestObjectiveData(quest, lookout.GetEntry()), "A pet triggered the personal lookout report for its absent owner");
    }

    LootPlayer companion(KeepSession(map, "Vashj'ir lookout group member"), map, 6601997, speaker.GetPosition());
    PrepareVisitor(companion, race);
    companion.SetLevel(82);
    companion.SetRewardedQuest(vision);
    Accept(companion, speaker, quest);
    Require(companion.IsActiveQuest(quest), "The companion is not eligible for their separate report");
    ApproachLookout(companion, lookout, 55.f);

    auto removeGroup = [&player, &companion](Group* group)
    {
        player.SetGroup(nullptr);
        companion.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(group);
        delete group;
    };
    std::unique_ptr<Group, decltype(removeGroup)> group(new Group(), removeGroup);
    (*group).*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(quest, 0);
    for (LootPlayer* member : {&player, &companion})
    {
        Group::MemberSlot slot;
        slot.Guid = member->GetGUID();
        slot.Class = member->getClass();
        const_cast<Group::MemberSlotList&>(group->GetMemberSlots()).push_back(slot);
        member->SetGroup(group.get(), 0);
    }
    sGroupMgr->AddGroup(group.get());

    ApproachLookout(player, lookout);
    ApproachLookout(player, lookout);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, lookout.GetEntry()) == 1 &&
        !companion.GetQuestObjectiveData(quest, lookout.GetEntry()), "The native lookout report was missing, repeated, or leaked to the distant companion");
    ApproachLookout(companion, lookout);
    Require(companion.GetQuestObjectiveData(quest, lookout.GetEntry()) == 1, "The shared lookout consumed another player's chance to hear their own report");
    Move(player, end.GetPosition());
    Reward(player, end, quest);
    Accept(player, end, next);
    Require(player.GetQuestRewardStatus(quest) && player.IsActiveQuest(next), "The routed lookout did not lead to the real faction reward and Desperate Plan");
    player.GetSession()->SetPlayer(nullptr);
    companion.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS real faction lookout, foot approach, exact private progress and faction reward before Desperate Plan\n";
}

Creature* PersonalSeahorse(Player& player)
{
    for (auto const& guid : *player.GetSummonList(LosingGround::Seahorse))
        if (Creature* horse = player.GetMap()->GetCreature(guid); horse && horse->IsAlive() && !horse->IsDespawn() && !horse->IsQuestObjectExpired())
            return horse;
    return nullptr;
}

void ClickSeahorse(Player& player, Creature const& source)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = source.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void AdvanceRide(Player& player, uint32 duration)
{
    Map* map = player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        auto const horses = *player.GetSummonList(LosingGround::Seahorse);
        for (auto const& guid : horses)
            if (Creature* horse = map->GetCreature(guid))
            {
                horse->Update(100);
                if (std::getenv("LEGION_LOSING_GROUND_ROUTE_TRACE") && elapsed % 2000 == 0)
                    std::cout << "POINT " << elapsed << ' ' << horse->GetPositionX() << ' ' << horse->GetPositionY()
                        << ' ' << horse->GetPositionZ() << " moving=" << !horse->movespline->Finalized() << '\n';
            }
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void CheckLosingGroundRide()
{
    char const* migration = std::getenv("LEGION_LOSING_GROUND_RIDE_MIGRATION");
    LoadLosingGroundLookouts(std::getenv("LEGION_LOSING_GROUND_LOOKOUT_MIGRATION"), migration);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    auto const race = horde ? RACE_ORC : RACE_HUMAN;
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& speaker = horde ? Actor(map, 40919, 161907) : Actor(map, 39881, 161905);
    auto& receiver = horde ? Actor(map, 40917, 161693) : Actor(map, 40642, 160842);
    auto& departure = Actor(map, LosingGround::Departure, LosingGround::DepartureSpawn);
    auto& otherDeparture = Actor(map, 48836, 161901);
    auto& lookout = horde ? Actor(map, LosingGround::HordeLookout, LosingGround::HordeLookoutSpawn) :
        Actor(map, LosingGround::AllianceLookout, LosingGround::AllianceLookoutSpawn);
    auto standing = departure.GetPosition();
    standing.m_positionZ += 1.f;
    LootPlayer player(KeepSession(map, "Losing Ground rider"), map, 6601996, standing);
    LootPlayer visitor(KeepSession(map, "Losing Ground bystander"), map, 6601997, standing);
    for (LootPlayer* member : {&player, &visitor})
    {
        PrepareVisitor(*member, race);
        member->SetLevel(82);
        member->SetClientControl(member, true);
        uint32 zone, area;
        member->GetZoneAndAreaId(zone, area);
        member->UpdateZone(zone, area);
    }
    uint32 const quest = LosingGround::QuestFor(player);
    player.SetRewardedQuest(horde ? 25966 : 25755);
    ClickSeahorse(visitor, departure);
    Require(!PersonalSeahorse(visitor), "A visitor without the quest launched the seahorse");
    Move(player, speaker.GetPosition());
    Accept(player, speaker, quest);
    Require(player.IsActiveQuest(quest), "The seahorse regression could not accept Losing Ground");
    Move(player, standing);
    ClickSeahorse(player, departure);
    AdvanceRide(player, 1000);
    if (!migration)
    {
        Require(!PersonalSeahorse(player) && !player.GetVehicle(), "The original missing seahorse departure did not reproduce");
        player.GetSession()->SetPlayer(nullptr);
        visitor.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL the native Nar'shola Terrace seahorse could not board an eligible rider\n";
        return;
    }

    auto* horse = PersonalSeahorse(player);
    Require(horse && horse->GetVehicleKit() && horse->HasQuestObjectScope() && horse->IsInPersonnalVisibilityList(player.GetGUID()) &&
        horse->GetVehicleKit()->GetPassenger(0) == &player && player.GetVehicleBase() == horse &&
        !horse->CanTargetQuestObject(&visitor), "The real click did not board the original personal seahorse in passenger seat zero");
    ClickSeahorse(player, departure);
    Require(PersonalSeahorse(player) == horse && player.GetSummonList(LosingGround::Seahorse)->size() == 1,
        "A second departure click created another ride");
    Require(!player.GetQuestObjectiveData(quest, lookout.GetEntry()), "Boarding the seahorse prematurely credited the lookout");

    ObjectGuid const abandonedHorse = horse->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    AdvanceRide(player, 2500);
    Require(!map.GetCreature(abandonedHorse) && !player.GetVehicle(), "The canceled quest kept its passenger attached to the old horse");
    Move(player, speaker.GetPosition());
    Accept(player, speaker, quest);
    Require(player.IsActiveQuest(quest), "An abandoned ride blocked reacceptance");
    Move(player, otherDeparture.GetPosition());
    ClickSeahorse(player, otherDeparture);
    ClickSeahorse(player, departure);
    Require(!PersonalSeahorse(player), "The other terrace or an out-of-range click launched Losing Ground");

    Move(player, standing);
    ClickSeahorse(player, departure);
    AdvanceRide(player, 2000);
    Require(player.GetVehicle() && !player.GetQuestObjectiveData(quest, lookout.GetEntry()), "The second attempt failed to board without early progress");
    player.ExitVehicle();
    AdvanceRide(player, 2000);
    Require(!PersonalSeahorse(player) && !player.GetVehicle(), "Manual dismount left the scoped vehicle behind");

    Move(player, standing);
    ClickSeahorse(player, departure);
    AdvanceRide(player, 145000);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(quest, lookout.GetEntry()) == 1,
        "The real riding approach did not deliver the lookout report exactly once");
    Require(!PersonalSeahorse(player) && !player.GetVehicle() && player.IsWithinDistInMap(&receiver, 20.f) && player.IsWithinLOSInMap(&receiver),
        "The second leg did not dismount the rider in reach of the actual faction receiver");
    Reward(player, receiver, quest);
    uint32 const next = horde ? 25968 : 25893;
    Accept(player, receiver, next);
    Require(player.GetQuestRewardStatus(quest) && player.IsActiveQuest(next), "The completed ride did not lead to Desperate Plan");
    player.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS authentic spellclick and native seat, no pre-arrival credit, scoped cancellation and retry, both riding legs and native reward\n";
}
}

int main(int argc, char** argv)
{
    auto const test = std::getenv("LEGION_LOSING_GROUND_RIDE_TEST") ? CheckLosingGroundRide : CheckLosingGroundLookouts;
    return RunBarrensNativeProbe(argc, argv, test, false);
}

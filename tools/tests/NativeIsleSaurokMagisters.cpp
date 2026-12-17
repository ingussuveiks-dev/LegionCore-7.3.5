#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTriggerData.h"
#include "NPCPackets.h"

void AddSC_isle_thunder_saurok();

namespace
{
constexpr uint32 MapId = 1064;
constexpr uint32 Cloak = 136626;
constexpr uint32 Field = 136627;
constexpr uint32 Sparkles = 136628;
constexpr uint32 Disguise = 136461;

struct Contact
{
    uint32 Guid;
    uint32 Beacon;
    uint32 Magister;
};

constexpr Contact HordeContacts[]{{218360,69304,69293},{218484,69307,69309},{218841,69308,69310}};
constexpr Contact AllianceContacts[]{{581721,69681,69682},{581722,69683,69684},{581723,69685,69686}};

Creature& LoadPlaced(Map& map, uint32 guid, uint32 entry)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == MapId, "The expected Isle placement is absent");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "The placed Isle actor did not load");
    return *actor;
}

void TalkTo(LootPlayer& player, Creature const& magister)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = magister.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void GoTo(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void CheckFaction(Map& map, uint8 race, uint32 quest, uint32 foreignQuest, Creature& giver,
    Contact const (&contacts)[3], uint32 identity)
{
    LootPlayer main(KeepSession(map, "Ihgaluk quest participant"), map, identity, giver.GetPosition());
    LootPlayer visitor(KeepSession(map, "Ihgaluk passerby"), map, identity + 1, giver.GetPosition());
    LootPlayer enemy(KeepSession(map, "Ihgaluk opposite faction"), map, identity + 2, giver.GetPosition());
    PrepareVisitor(main, race);
    PrepareVisitor(visitor, race);
    PrepareVisitor(enemy, race == RACE_ORC ? RACE_HUMAN : RACE_ORC);
    for (auto player : {&main, &visitor, &enemy})
        player->SetLevel(110);
    main.SetPhaseId(giver.GetPhases(), false);

    Accept(main, giver, foreignQuest);
    Require(main.GetQuestStatus(foreignQuest) == QUEST_STATUS_NONE, "The wrong daily was admitted");
    Accept(main, giver, quest);
    Require(main.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The faction's daily was not accepted");

    for (auto const& site : contacts)
    {
        auto& beacon = LoadPlaced(map, site.Guid, site.Beacon);
        auto vehicle = beacon.GetVehicleKit();
        Require(vehicle, "The shimmer does not have its native vehicle");
        for (uint8 tick = 0; tick < 25 && !vehicle->GetPassenger(0); ++tick)
        {
            std::list<Creature*> possible;
            beacon.GetCreatureListWithEntryInGrid(possible, site.Magister, 30.f);
            for (auto actor : possible)
                actor->Update(100);
            beacon.Update(100);
        }
        auto* passenger = vehicle->GetPassenger(0);
        auto* magister = passenger ? passenger->ToCreature() : nullptr;
        std::cout << "SITE " << site.Beacon << " passenger=" << (magister ? magister->GetEntry() : 0) << '\n';
        Require(magister && magister->GetEntry() == site.Magister && !magister->GetDBTableGUIDLow(),
            "The actual magister did not board the original NPC seat");
        Require(beacon.HasAura(Sparkles) && beacon.HasAura(Field), "The original cloak visuals are missing");

        auto distant = beacon.GetPosition();
        distant.m_positionX += 22.f;
        GoTo(main, distant);
        beacon.Update(250);
        TalkTo(main, *magister);
        Require(!main.HasAura(Cloak) && !main.GetQuestObjectiveData(quest, site.Magister),
            "Talking from beyond the cloak granted an objective");

        for (auto player : {&main, &visitor, &enemy})
            GoTo(*player, beacon.GetPosition());
        Require(!beacon.HandleSpellClick(&main) && !main.GetVehicle(), "A player was offered the magister's seat");
        main.CastSpell(&main, Disguise, true);
        Require(main.HasAura(Disguise), "Could not set the fixture's legitimate existing disguise");
        beacon.Update(250);
        std::list<Player*> nearby;
        beacon.GetPlayerListInGrid(nearby, 10.0f);
        std::cout << "SITE cloak=" << main.HasAura(Cloak, beacon.GetGUID()) << " disguise=" << main.HasAura(Disguise)
            << " visible=" << main.canSeeOrDetect(magister) << " nearby=" << nearby.size() << " samePhase=" << main.InSamePhase(&beacon)
            << " los=" << main.IsWithinLOSInMap(&beacon) << " team=" << unsigned(main.GetTeamId()) << " area=" << main.GetAreaId() << '\n';
        Require(main.HasAura(Cloak, beacon.GetGUID()) && !main.HasAura(Disguise) && main.canSeeOrDetect(magister),
            "Entering the beacon did not apply the original cloak and reveal the magister");
        Require(!visitor.HasAura(Cloak) && !enemy.HasAura(Cloak), "The beacon cloaked an ineligible player");
        TalkTo(visitor, *magister);
        TalkTo(enemy, *magister);
        Require(!main.GetQuestObjectiveData(quest, site.Magister), "A different player advanced the owner's daily");

        TalkTo(main, *magister);
        Require(main.GetQuestObjectiveData(quest, site.Magister) == 1, "A real gossip packet did not advance this magister");
        TalkTo(main, *magister);
        Require(main.GetQuestObjectiveData(quest, site.Magister) == 1, "A repeat interaction changed completed credit");

        GoTo(main, distant);
        Advance(main, 1500);
        Require(!main.HasAura(Cloak) && main.HasAura(Disguise), "Leaving the cloak failed to restore the previous disguise");
    }

    Require(main.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The three conversations did not finish the daily");
    GoTo(main, giver.GetPosition());
    main.SetPhaseId(giver.GetPhases(), false);
    Reward(main, giver, quest);
    Require(main.IsQuestDailyRewarded(quest), "The original questgiver did not award the daily");
    Accept(main, giver, quest);
    Require(main.FindQuestSlot(quest) == MAX_QUEST_LOG_SIZE, "The daily was accepted again before reset");
    std::cout << "PASS Manipulating the Saurok " << quest << " through the native reward\n";
}

void CheckSaurok()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_isle_thunder_saurok();
    sScriptMgr->SwapScriptContext(true);

    std::string sql =
#include "NativeBaeldunRescue.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32254,32536) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1064 "
        "AND guid IN(146725970,146725966,218360,218484,218841,581721,581722,581723)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(32254,32536)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(32254,32536)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory "
        "WHERE EntryOrAura IN(69304,69307,69308,69681,69683,69685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(32254,32536)) OR "
        "(SourceTypeOrReferenceId=18 AND SourceEntry=46598 AND SourceGroup IN(69304,69307,69308,69681,69683,69685))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells "
        "WHERE npc_entry IN(69304,69307,69308,69681,69683,69685)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template AS SELECT * FROM legion_world.areatrigger_template "
        "WHERE entry=694 AND spellId=136627");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_actions AS SELECT * FROM legion_world.areatrigger_actions WHERE entry=694");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146726000);
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();

    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    auto& aethas = LoadPlaced(map, 146725970, 67660);
    auto& modera = LoadPlaced(map, 146725966, 67996);
    CheckFaction(map, RACE_ORC, 32254, 32536, aethas, HordeContacts, 4);
    CheckFaction(map, RACE_HUMAN, 32536, 32254, modera, AllianceContacts, 12);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSaurok, false); }

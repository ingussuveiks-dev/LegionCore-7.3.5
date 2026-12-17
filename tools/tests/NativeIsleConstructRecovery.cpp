#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GroupMgr.h"
#include "MoveSpline.h"

void AddSC_isle_thunder_constructs();

namespace
{
constexpr uint32 MapId = 1064;

struct Site
{
    uint32 Guid;
    uint32 PlacedEntry;
    uint32 Source;
    uint32 Spell;
    uint32 Recovered;
};

constexpr Site HordeSites[]
{
    {218366, 69287, 69287, 136994, 69439},
    {218583, 69291, 69288, 136996, 69440},
    {218330, 69290, 69290, 136998, 69442},
    {218199, 69289, 69289, 136997, 69441},
};

constexpr Site AllianceSites[]
{
    {581725, 69693, 69693, 137688, 69692},
    {581726, 69690, 69688, 137672, 69691},
    {581727, 69695, 69695, 137695, 69694},
    {581728, 69697, 69697, 137701, 69698},
};

Creature& LoadPlaced(Map& map, uint32 guid, uint32 entry)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == MapId, "The expected recovery site is absent");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && actor->IsAlive(), "The placed recovery actor did not load");
    return *actor;
}

Creature& FindSource(Creature& placed, Site const& site)
{
    if (site.Source == site.PlacedEntry)
        return placed;

    auto* vehicle = placed.GetVehicleKit();
    Require(vehicle, "The buried site has no native vehicle");
    for (uint8 tick = 0; tick < 25 && !vehicle->GetPassenger(0); ++tick)
    {
        std::list<Creature*> possible;
        placed.GetCreatureListWithEntryInGrid(possible, site.Source, 30.f);
        for (auto actor : possible)
            actor->Update(100);
        placed.Update(100);
    }
    auto* passenger = vehicle->GetPassenger(0);
    Require(passenger && passenger->GetEntry() == site.Source && passenger->GetPositionZ() < placed.GetPositionZ() - 2.0f,
        "The buried construct did not occupy the actual seat beneath the surface");
    return *passenger->ToCreature();
}

void Click(LootPlayer& player, Creature const& source)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = source.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Advance(player, 200);
}

TempSummon* FindReturn(Creature& source, LootPlayer& owner, uint32 entry)
{
    std::list<Creature*> actors;
    source.GetCreatureListWithEntryInGrid(actors, entry, 30.f);
    for (auto* actor : actors)
        if (auto* summon = actor->ToTempSummon(); summon && summon->GetSummonerGUID() == owner.GetGUID() &&
            !summon->IsDespawn() && !summon->IsQuestObjectExpired())
            return summon;
    return nullptr;
}

void CheckFaction(Map& map, uint8 race, uint32 quest, Creature& giver, Site const (&sites)[4], uint32 identity)
{
    LootPlayer main(KeepSession(map, "Ihgaluk construct rescuer"), map, identity, giver.GetPosition());
    LootPlayer member(KeepSession(map, "Ihgaluk construct companion"), map, identity + 1, giver.GetPosition());
    LootPlayer visitor(KeepSession(map, "Ihgaluk passerby"), map, identity + 2, giver.GetPosition());
    for (auto* player : {&main, &member, &visitor})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(110);
        player->SetPhaseId(giver.GetPhases(), false);
    }

    main.SetName("ConstructRescuer");
    member.SetName("ConstructCompanion");
    for (auto* player : {&main, &member})
    {
        sWorld->AddCharacterInfo(player->GetGUID(), player->GetSession()->GetAccountId(), player->GetName(),
            GENDER_MALE, player->getRace(), player->getClass(), player->getLevel());
        Accept(*player, giver, quest);
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The daily was not accepted from its original questgiver");
    }

    auto group = std::make_unique<Group>();
    Require(group->Create(&main), "Could not create the isolated rescue party");
    sGroupMgr->AddGroup(group.get());
    std::unique_ptr<Group, decltype([](Group* party) { party->Disband(true); })> party(group.release());
    Require(party->AddMember(&member), "Could not add the companion to the rescue party");

    for (auto const& site : sites)
    {
        auto& placed = LoadPlaced(map, site.Guid, site.PlacedEntry);
        auto& source = FindSource(placed, site);
        auto distant = placed.GetPosition();
        distant.m_positionX += 22.f;
        Move(main, distant);
        Click(main, source);
        Require(!main.GetQuestObjectiveData(quest, site.Source) && !FindReturn(placed, main, site.Recovered),
            "Clicking the site from outside interaction range started a recovery");

        for (auto* player : {&main, &member, &visitor})
            Move(*player, placed.GetPosition());
        Click(visitor, source);
        Require(!visitor.canSeeOrDetect(&source) && !FindReturn(placed, visitor, site.Recovered),
            "A passerby with no quest could recover the construct");
        if (site.PlacedEntry != site.Source)
            Require(!placed.HandleSpellClick(&main) && !main.GetVehicle(), "The player's packet reserved the buried NPC's seat");

        main.CastSpell(&giver, site.Spell, true);
        Require(!main.GetQuestObjectiveData(quest, site.Source) && !FindReturn(placed, main, site.Recovered),
            "Casting a recovery spell against the wrong actor succeeded");
        Click(main, source);
        auto* recovered = FindReturn(placed, main, site.Recovered);
        std::cout << "SITE " << site.Source << " summon=" << (recovered ? recovered->GetEntry() : 0)
            << " credit=" << main.GetQuestObjectiveData(quest, site.Source) << '\n';
        Require(recovered && recovered->IsInPersonnalVisibilityList(main.GetGUID()) && !visitor.canSeeOrDetect(recovered) &&
            !member.canSeeOrDetect(recovered) && main.GetQuestObjectiveData(quest, site.Source) == 1,
            "The real click did not publish the exact private recovered actor and record personal credit");
        Require(recovered->GetPositionZ() >= placed.GetPositionZ() - 0.1f, "Recovery was published under the surface");
        Require(!main.canSeeOrDetect(&source) && member.canSeeOrDetect(&source) && !member.GetQuestObjectiveData(quest, site.Source),
            "One player's recovery hid the source or granted credit to a different player");
        Click(main, source);
        Require(main.GetQuestObjectiveData(quest, site.Source) == 1 && FindReturn(placed, main, site.Recovered) == recovered,
            "A repeated packet changed the progress or replaced the recovered actor");

        Click(member, source);
        auto* memberReturn = FindReturn(placed, member, site.Recovered);
        Require(memberReturn && memberReturn != recovered && member.GetQuestObjectiveData(quest, site.Source) == 1,
            "A nearby party member could not independently recover the same source");

        bool departed = false;
        for (uint8 tick = 0; tick < 100 && !departed; ++tick)
        {
            recovered->Update(100);
            departed = !recovered->movespline->Finalized();
        }
        Require(departed, "The recovered construct did not start its return movement");
    }

    for (auto* player : {&main, &member})
    {
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The four recoveries did not complete the daily");
        Move(*player, giver.GetPosition());
        player->SetPhaseId(giver.GetPhases(), false);
        Reward(*player, giver, quest);
        Require(player->IsQuestDailyRewarded(quest), "The original questgiver did not award De-Constructed");
        Accept(*player, giver, quest);
        Require(player->FindQuestSlot(quest) == MAX_QUEST_LOG_SIZE, "The daily was accepted again before reset");
    }

    Move(visitor, giver.GetPosition());
    visitor.SetPhaseId(giver.GetPhases(), false);
    Accept(visitor, giver, quest);
    auto& retrySite = LoadPlaced(map, sites[0].Guid, sites[0].PlacedEntry);
    Move(visitor, retrySite.GetPosition());
    Click(visitor, retrySite);
    auto* original = FindReturn(retrySite, visitor, sites[0].Recovered);
    Require(original && original->HasQuestObjectScope(), "The published recovery is not tied to the accepted daily");
    auto const originalGuid = original->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = visitor.FindQuestSlot(quest);
    visitor.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(visitor.GetQuestStatus(quest) == QUEST_STATUS_NONE && original->IsQuestObjectExpired(),
        "Quest abandonment did not cancel its private return actor");
    Move(visitor, giver.GetPosition());
    visitor.SetPhaseId(giver.GetPhases(), false);
    Accept(visitor, giver, quest);
    Move(visitor, retrySite.GetPosition());
    Click(visitor, retrySite);
    auto* retry = FindReturn(retrySite, visitor, sites[0].Recovered);
    Require(retry && retry->GetGUID() != originalGuid && visitor.GetQuestObjectiveData(quest, sites[0].Source) == 1,
        "A fresh quest attempt did not recover its own construct");
    std::cout << "PASS De-Constructed " << quest << " through the actual faction reward\n";
}

void CheckRecovery()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_isle_thunder_constructs();
    sScriptMgr->SwapScriptContext(true);

    std::string sql =
#include "NativeBaeldunRescue.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32255,32537) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1064 "
        "AND guid IN(146725970,146725966,218366,218583,218330,218199,581725,581726,581727,581728)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(32255,32537)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(32255,32537)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory "
        "WHERE EntryOrAura IN(69291,69690)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells "
        "WHERE npc_entry IN(69287,69288,69289,69290,69291,69688,69690,69693,69695,69697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=18 AND SourceGroup IN(69287,69288,69289,69290,69291,69688,69690,69693,69695,69697)) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(136994,136996,136997,136998,137672,137688,137695,137701)) OR "
        "(SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(32255,32537))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146726000);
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

    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    auto& aethas = LoadPlaced(map, 146725970, 67660);
    auto& modera = LoadPlaced(map, 146725966, 67996);
    CheckFaction(map, RACE_ORC, 32255, aethas, HordeSites, 4);
    CheckFaction(map, RACE_HUMAN, 32537, modera, AllianceSites, 12);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRecovery, false); }

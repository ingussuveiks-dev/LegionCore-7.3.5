#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "GameObjectPackets.h"
#include "PathGenerator.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "WaypointManager.h"
#include "WorldStateMgr.h"

struct AssaultScheduleTag
{
    using Type = WorldQuestUpdate const* (QuestDataStoreMgr::*)(uint32, uint32, uint32);
    friend Type Access(AssaultScheduleTag);
};
template struct FixtureAccess<AssaultScheduleTag, &QuestDataStoreMgr::GetWorldQuestUpdate>;

struct AssaultRotationTag
{
    using Type = WorldQuest const* (QuestDataStoreMgr::*)(WorldQuestUpdate const*, WorldQuestTemplate const*);
    friend Type Access(AssaultRotationTag);
};
template struct FixtureAccess<AssaultRotationTag, &QuestDataStoreMgr::GenerateWorldQuest>;

struct AssaultKillQueueTag
{
    using Type = FunctionProcessor Unit::*;
    friend Type Access(AssaultKillQueueTag);
};
template struct FixtureAccess<AssaultKillQueueTag, &Unit::m_Functions>;

struct AssaultPetControlTag
{
    using Type = bool Unit::*;
    friend Type Access(AssaultPetControlTag);
};
template struct FixtureAccess<AssaultPetControlTag, &Unit::m_ControlledByPlayer>;

struct AssaultLootTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(AssaultLootTag);
};
template struct FixtureAccess<AssaultLootTag, &LootStore::LoadLootTable>;

struct AssaultAchievementsTag
{
    using Type = std::vector<CompletedAchievementData*> AchievementMgr<Player>::*;
    friend Type Access(AssaultAchievementsTag);
};
template struct FixtureAccess<AssaultAchievementsTag, &AchievementMgr<Player>::_completedAchievementsArr>;

namespace
{
constexpr uint32 Legion = 1220, Zagmothar = 45927, Tadpoles = 46262, Wardens = 45058;
constexpr ObjectGuid::LowType ZagmotharSpawn = 25300500, CoveSpawn = 25300600, FarondaleSpawn = 25300700;
constexpr ObjectGuid::LowType CoveCaptives = 25300616;
constexpr ObjectGuid::LowType FirstBattleMap = 25300730;
constexpr uint32 Stormheim = 7541, Highmountain = 7503;
constexpr uint32 Larthogg = 46187, LarthoggEntry = 117962;
constexpr ObjectGuid::LowType LarthoggSpawn = 25300501;

class AssaultPlayer : public DungeonPlayer
{
public:
    AssaultPlayer(Map& map, uint8 race, uint32 low) : DungeonPlayer(map, race, low)
    {
        Require(Sessions().emplace(low, WorldSessionPtr(GetSession(), [](WorldSession*) {})).second, "Test session key collision");
    }

    ~AssaultPlayer()
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < GetInventoryEndSlot(); ++slot)
            if (GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                DestroyItem(INVENTORY_SLOT_BAG_0, slot, false);
        Sessions().erase(GetGUID().GetCounter());
    }

    void UnlockAssaults()
    {
        static CompletedAchievementData unlocked;
        auto manager = GetAchievementMgr().operator->();
        (manager.operator->()->*Access(AssaultAchievementsTag{})).at(11473) = &unlocked;
    }

private:
    static SessionMap& Sessions() { return const_cast<SessionMap&>(sWorld->GetAllSessions()); }
};

void LoadAssaults(bool baseline, uint32 eliteZone)
{
    auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
    Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character database for quest rewards");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE assault_rotation_seed LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE assault_rotation_seed");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(eliteZone ?
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(373504,11298958,11298964,25300501)" :
        "CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=25300500 OR guid BETWEEN 25300600 AND 25300624 OR guid BETWEEN 25300700 AND 25300722");
    WorldDatabase.DirectExecute(eliteZone == Highmountain ?
        "CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid IN(373504,25300501)" :
        "CREATE TEMPORARY TABLE creature_addon AS SELECT * FROM legion_world.creature_addon WHERE guid=25300500");
    WorldDatabase.DirectExecute(eliteZone == Highmountain ?
        "CREATE TEMPORARY TABLE waypoint_data AS SELECT * FROM legion_world.waypoint_data WHERE id IN(3735040,25300501)" :
        "CREATE TEMPORARY TABLE waypoint_data AS SELECT * FROM legion_world.waypoint_data WHERE id=25300500");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid BETWEEN 25300600 AND 25300602 OR guid BETWEEN 25300730 AND 25300732");
    if (std::getenv("LEGION_ASSAULT_FARONDALE_MAP_BASELINE"))
        WorldDatabase.DirectExecute("DELETE FROM gameobject WHERE guid BETWEEN 25300730 AND 25300732");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=115969");
    WorldDatabase.DirectExecute(eliteZone == Highmountain ?
        "CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(117047,117962,-373504)" :
        "CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(115969,117964)");
    WorldDatabase.DirectExecute(eliteZone ?
        "CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update WHERE QuestID IN(45839,45840,46006,46017,46187,46279)" :
        "CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update WHERE QuestID IN(45058,45927,46262)");
    WorldDatabase.DirectExecute(eliteZone ?
        "CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE (zoneId=7541 AND entry IN(160,162)) OR (zoneId=7503 AND entry IN(120,122,1702))" :
        "CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(7334,7503,7558) AND entry=1701");
    WorldDatabase.DirectExecute(eliteZone ?
        "CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND ((SourceGroup=7541 AND SourceEntry IN(160,162)) OR (SourceGroup=7503 AND SourceEntry IN(120,122,1702)))) OR (SourceTypeOrReferenceId=22 AND SourceEntry=117047)" :
        "CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup IN(7334,7503,7558) AND SourceEntry=1701) OR (SourceTypeOrReferenceId=18 AND SourceGroup=115969)");
    if (eliteZone)
    {
        WorldDatabase.DirectExecute(eliteZone == Stormheim ? "DELETE FROM world_quest_update WHERE QuestID=45840" :
            "DELETE FROM world_quest_update WHERE QuestID=45839");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(117047,117065,117962,118013)");
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    DisableMgr::LoadDisables();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    if (!baseline)
    {
        if (!eliteZone)
            sObjectMgr->LoadNPCSpellClickSpells();
        sObjectMgr->LoadCreatures();
        if (!eliteZone)
        {
            sObjectMgr->LoadGameobjects();
            (LootTemplates_Reference.*Access(AssaultLootTag{}))();
        }
        if (eliteZone != Stormheim)
        {
            sObjectMgr->LoadCreatureAddons();
            sWaypointMgr->Load();
            sSmartScriptMgr->LoadSmartAIFromDB();
        }
        (LootTemplates_Creature.*Access(AssaultLootTag{}))();
        sObjectMgr->LoadPhaseDefinitions();
        sConditionMgr->LoadConditions();
    }
    sQuestDataStore->LoadWorldQuestTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, FarondaleSpawn + 30);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, FirstBattleMap + 3);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

struct Route { uint32 Quest, Variable, Zone, Area, Phase; ObjectGuid::LowType Spawn; };
constexpr Route Routes[] = {
    { Zagmothar, 13004, 7558, 7558, 7465, ZagmotharSpawn },
    { Tadpoles, 13003, 7503, 7883, 7466, CoveSpawn },
    { Wardens, 12771, 7334, 7556, 7467, FarondaleSpawn }
};

void Tick(Player& player)
{
    player.Unit::Update(150);
    if (player.NeedPhaseRecalculate)
        player.GetPhaseMgr().Recalculate();
    if (player.NeedPhaseUpdate)
        player.GetPhaseMgr().Update();
}

void MoveTo(Player& player, WorldObject const& target)
{
    player.GetMap()->PlayerRelocation(&player, target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
}

Creature& LoadEnemy(Map& map, ObjectGuid::LowType guid)
{
    auto const* data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->mapid == Legion, "Assault creature lacks its placed data");
    map.LoadGrid(data->posX, data->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, data->id, guid));
    Require(actor && actor->IsAlive(), "Assault actor could not load alive");
    return *actor;
}

void Kill(Player& beneficiary, Unit& attacker, Creature& enemy)
{
    MoveTo(beneficiary, enemy);
    Require(beneficiary.InSamePhase(&enemy), "The attacker cannot reach the assault phase");
    attacker.Relocate(enemy.GetPosition());
    attacker.DealDamage(&enemy, uint32(enemy.GetHealth(&attacker)));
    Require(!enemy.IsAlive(), "The lethal damage did not kill a placed assault enemy");
    (beneficiary.*Access(AssaultKillQueueTag{})).Update(100);
}

struct Elite { uint32 Quest, Creature, Area, Phase, State; ObjectGuid::LowType Spawn; };

void CheckLarthoggPatrol(bool baseline)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(Larthogg);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives().front().ObjectID == int32(LarthoggEntry) &&
        sSpellMgr->GetSpellInfo(238586), "Larthogg's quest objective or Hateful Smash is missing");
    if (baseline)
    {
        auto const* schedule = (sQuestDataStore->*Access(AssaultScheduleTag{}))(Larthogg, quest->QuestInfoID, 13003);
        Require(!schedule && !sObjectMgr->GetCreatureData(LarthoggSpawn), "The missing Larthogg rotation and patrol were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Larthogg has an objective without a rotation or patrol\n";
        return;
    }

    Map map(Legion, Larthogg, 0, DIFFICULTY_NONE);
    auto& enemy = LoadEnemy(map, LarthoggSpawn);
    auto const* waypoints = sWaypointMgr->GetPath(LarthoggSpawn);
    Require(enemy.GetWaypointPath() == LarthoggSpawn && waypoints && waypoints->size() == 5 &&
        enemy.GetCreatureTemplate()->Classification == CREATURE_CLASSIFICATION_ELITE && enemy.getFaction() == 90 && enemy.GetMaxHealth() > 0,
        "Larthogg lost his hostile elite template or patrol");

    for (size_t index = 0; index < waypoints->size(); ++index)
    {
        auto const& start = (*waypoints)[index];
        auto const& end = (*waypoints)[(index + 1) % waypoints->size()];
        uint32 zone = 0, area = 0;
        map.GetZoneAndAreaId(zone, area, start.x, start.y, start.z + 0.2f);
        auto const ground = map.GetHeight(start.x, start.y, start.z + 1.0f, true, 4.f);
        Require(zone == Highmountain && area == 7987 && std::abs(ground - start.z) < 0.5f,
            "Larthogg's patrol leaves the Burial Ground surface");
        enemy.Relocate(start.x, start.y, start.z);
        PathGenerator path(&enemy);
        Require(path.CalculatePath(end.x, end.y, end.z) && path.GetPathType() == PATHFIND_NORMAL,
            "Larthogg's patrol crosses an impassable segment");
    }
    std::cout << "PASS Larthogg's five patrol segments follow the Burial Ground ground and navigation mesh\n";
}

void CheckAssaultElites(bool baseline, uint32 zone, uint32 wrapperQuest, uint32 assaultState, std::initializer_list<Elite> elites)
{
    for (auto const& elite : elites)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(elite.Quest);
        auto const* spawn = sObjectMgr->GetCreatureData(elite.Spawn);
        Require(quest && quest->QuestInfoID == QUEST_INFO_LEGION_INVASION_ELITE_WORLD_QUEST &&
            quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ObjectID == int32(elite.Creature) &&
            quest->GetObjectives()[0].Type == QUEST_OBJECTIVE_MONSTER && quest->GetObjectives()[0].Amount == 1 &&
            spawn && spawn->id == elite.Creature && spawn->areaId == elite.Area && sPhaseStore.LookupEntry(elite.Phase),
            "The original assault target, objective or phase is missing");
        auto const* schedule = (sQuestDataStore->*Access(AssaultScheduleTag{}))(elite.Quest, quest->QuestInfoID, assaultState);
        if (baseline)
        {
            Require(!schedule, "The missing elite schedule was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: no elite schedule for " << elite.Quest << '\n';
        }
        else
            Require(schedule && schedule->Timer == 21600 && schedule->worldQuest->PrimaryID == QUEST_INFO_LEGION_INVASION_WORLD_QUEST_WRAPPER,
                "An elite is missing its six-hour assault schedule");
    }
    if (zone == Highmountain)
    {
        auto const& elite = *elites.begin();
        Map map(Legion, elite.Quest, 0, DIFFICULTY_NONE);
        auto& enemy = LoadEnemy(map, elite.Spawn);
        Require(enemy.GetWaypointPath() == 3735040 && sWaypointMgr->GetPath(3735040) && sSpellMgr->GetSpellInfo(238586),
            "Zargrom's original patrol or Hateful Smash is missing");
        AssaultPlayer returning(map, RACE_HUMAN, elite.Quest);
        MoveTo(returning, enemy);
        returning.UpdateZone(zone, elite.Area);
        returning.SetQuestStatus(wrapperQuest, QUEST_STATUS_COMPLETE);
        Tick(returning);
        Require(returning.GetPhases().count(8384), "The existing Highmountain wrapper phase was lost");
        Require(returning.InSamePhase(&enemy) == baseline, "Zargrom's spawn did not respect the restored quest phase");
        returning.SetQuestStatus(elite.Quest, QUEST_STATUS_INCOMPLETE);
        Tick(returning);
        Require(returning.InSamePhase(&enemy) == baseline, "A retained quest status exposed Zargrom outside the assault");
        if (baseline)
            std::cout << "EXPECTED COUNTERFACTUAL: unrelated wrapper phase exposes Zargrom outside his rotation\n";
    }
    if (baseline)
        return;

    sWorld->setIntConfig(CONFIG_LEGION_ENABLED_PATCH, 1);
    sQuestDataStore->GenerateWorldQuestUpdate();
    for (auto const& elite : elites)
        Require(!sQuestDataStore->GetWorldQuest(sQuestDataStore->GetQuestTemplate(elite.Quest)),
            "An elite rotated before assaults were enabled");

    sWorld->setIntConfig(CONFIG_LEGION_ENABLED_PATCH, 2);
    auto const* wrapper = sQuestDataStore->GetQuestTemplate(wrapperQuest);
    Require(wrapper, "The assault wrapper is missing");
    WorldQuest const* assault = nullptr;
    for (unsigned attempt = 0; attempt < 100 && !assault; ++attempt)
    {
        sQuestDataStore->GenerateWorldQuestUpdate();
        assault = sQuestDataStore->GetWorldQuest(wrapper);
    }
    Require(assault && sQuestDataStore->WorldLegionInvasionZoneID == zone, "The native assault did not activate");

    for (auto const& elite : elites)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(elite.Quest);
        auto const* active = sQuestDataStore->GetWorldQuest(quest);
        Require(active && active->State.count({assaultState, 1}) && active->State.count({elite.State, 1}) &&
            sWorldStateMgr.GetWorldStateValue(assaultState) == 1 && sWorldStateMgr.GetWorldStateValue(elite.State) == 1,
            "The assault did not publish its elite task states");

        for (auto race : {RACE_HUMAN, RACE_ORC})
            for (uint32 killer = 0; killer < 3; ++killer)
            {
                auto const key = elite.Quest * 100 + race * 10 + killer;
                Map map(Legion, key, 0, DIFFICULTY_NONE);
                Creature& enemy = LoadEnemy(map, elite.Spawn);
                AssaultPlayer visitor(map, race, key);
                MoveTo(visitor, enemy);
                visitor.UpdateZone(zone, elite.Area);
                visitor.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(visitor.getLevel()));
                visitor.RefreshWorldQuestAreaTasks();
                Tick(visitor);
                Require(visitor.GetQuestStatus(elite.Quest) == QUEST_STATUS_NONE && !visitor.InSamePhase(&enemy),
                    "An ineligible visitor received an elite quest or phase");
                visitor.UnlockAssaults();
                visitor.RefreshWorldQuestAreaTasks();
                Tick(visitor);
                Require(visitor.GetQuestStatus(elite.Quest) == QUEST_STATUS_INCOMPLETE && visitor.InSamePhase(&enemy),
                    "An eligible visitor cannot reach the original elite");

                if (!killer)
                    Kill(visitor, visitor, enemy);
                else if (killer == 1)
                {
                    DungeonPet pet(visitor, map);
                    pet.*Access(AssaultPetControlTag{}) = true;
                    Kill(visitor, pet, enemy);
                }
                else
                {
                    DungeonGuardian guardian(visitor, map);
                    guardian.*Access(AssaultPetControlTag{}) = true;
                    Kill(visitor, guardian, enemy);
                }

                Tick(visitor);
                visitor.RefreshWorldQuestAreaTasks();
                Require(visitor.WorldQuestCompleted(elite.Quest) && !visitor.CanRewardWorldQuest(quest) && !visitor.InSamePhase(&enemy),
                    "The lethal blow did not award once and remove the elite phase");
                std::cout << "PASS assault elite " << elite.Quest << " race " << unsigned(race) << " killer " << killer << '\n';
            }
    }

    auto const& last = *(elites.end() - 1);
    auto const* quest = sQuestDataStore->GetQuestTemplate(last.Quest);
    Map map(Legion, last.Quest, 0, DIFFICULTY_NONE);
    auto& enemy = LoadEnemy(map, last.Spawn);
    AssaultPlayer unfinished(map, RACE_HUMAN, last.Quest);
    MoveTo(unfinished, enemy);
    unfinished.UpdateZone(zone, last.Area);
    unfinished.UnlockAssaults();
    unfinished.RefreshWorldQuestAreaTasks();
    Tick(unfinished);
    Require(unfinished.GetQuestStatus(last.Quest) == QUEST_STATUS_INCOMPLETE && unfinished.InSamePhase(&enemy),
        "A late visitor could not enter an active assault elite phase");

    sQuestDataStore->ClearWorldQuest();
    sQuestDataStore->QueueWorldQuestTaskRefreshes();
    (unfinished.*Access(AssaultKillQueueTag{})).Update(1);
    Tick(unfinished);
    Require(!unfinished.InSamePhase(&enemy) && !unfinished.CanRewardWorldQuest(quest),
        "Clearing the rotation left the unfinished attempt visible or rewardable");
    for (auto const& elite : elites)
        Require(!sQuestDataStore->GetWorldQuest(sQuestDataStore->GetQuestTemplate(elite.Quest)) &&
            sWorldStateMgr.GetWorldStateValue(elite.State) == 0, "The assault left an elite's world state active after cleanup");
    Require(sWorldStateMgr.GetWorldStateValue(assaultState) == 0 && !sQuestDataStore->WorldLegionInvasionZoneID,
        "The inactive assault left its wrapper state active");
    std::cout << "PASS assault " << wrapperQuest << " and associated elite states cleared\n";
}

void ClickCage(Player& visitor, GameObject const& cage)
{
    WorldPacket wire(CMSG_GAME_OBJ_USE);
    wire << cage.GetGUID();
    WorldPackets::GameObject::GameObjectUse packet(std::move(wire));
    packet.Read();
    visitor.GetSession()->HandleGameObjectUse(packet);
}

void PlayTadpoles(DungeonPlayer& visitor, Map& map)
{
    for (uint32 count = 0; count < 3; ++count)
    {
        auto const guid = CoveSpawn + count;
        auto const* data = sObjectMgr->GetGOData(guid);
        Require(data && data->id == 268380, "A Shipwreck Cove cage placement is missing");
        map.LoadGrid(data->posX, data->posY);
        auto* cage = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, data->id, guid));
        Require(cage && visitor.InSamePhase(cage), "A Shipwreck Cove cage is missing or out of phase");
        cage->Update(3000);
        Require(cage->getLootState() == GO_READY, "The native map update did not prepare the cage for interaction");
        std::array<Creature*, 3> captives{};
        for (std::size_t index = 0; index < captives.size(); ++index)
        {
            Creature& captive = LoadEnemy(map, CoveCaptives + count * captives.size() + index);
            Require(captive.GetEntry() == 119630 && !captive.IsDespawn() && cage->IsWithinDistInMap(&captive, 2.5f),
                "A cage lacks its own living tadpole");
            captives[index] = &captive;
        }
        if (!count)
        {
            map.PlayerRelocation(&visitor, cage->GetPositionX() + 18.0f, cage->GetPositionY(), cage->GetPositionZ(), 0.0f);
            ClickCage(visitor, *cage);
            Require(!visitor.GetQuestObjectiveData(Tadpoles, 268380) && !visitor.GetQuestObjectiveData(Tadpoles, 119630),
                "A player outside interaction range received rescue credit");
        }
        MoveTo(visitor, *cage);
        Require(visitor.IsWithinLOSInMap(cage), "The test position is occluded from the cage");
        ClickCage(visitor, *cage);
        ClickCage(visitor, *cage);
        Require(visitor.GetQuestObjectiveData(Tadpoles, 268380) == int32(count + 1), "The same cage was lost or counted twice");
        Require(visitor.GetQuestObjectiveData(Tadpoles, 119630) == int32(3 * (count + 1)) &&
            std::all_of(captives.begin(), captives.end(), [](Creature const* captive)
            {
                return captive->IsAlive() && captive->IsDespawn() && captive->HasUnitState(UNIT_STATE_FLEEING);
            }), "The actual cage captives did not flee once or the optional rescue count is incorrect");
    }
    DungeonPet pet(visitor, map);
    DungeonGuardian guardian(visitor, map);
    pet.*Access(AssaultPetControlTag{}) = true;
    guardian.*Access(AssaultPetControlTag{}) = true;
    Unit* attackers[] = {&visitor, &pet, &guardian};
    for (uint32 count = 0; count < 16; ++count)
    {
        Kill(visitor, *attackers[count % 3], LoadEnemy(map, CoveSpawn + count));
        if (count < 15)
            Require(!visitor.WorldQuestCompleted(Tadpoles) && visitor.GetQuestObjectiveData(Tadpoles, 119654) == int32(count + 1),
                "A demon family or owned killer lost or duplicated the shared defeat credit");
    }
}

GameObject& LoadBattleMap(Map& map, ObjectGuid::LowType guid)
{
    auto const* placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == 502031, "A placed Farondale battle map is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* battleMap = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(Legion, placement->id, guid));
    Require(battleMap && battleMap->GetAreaId() == 7556 && battleMap->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER &&
        battleMap->GetGOInfo()->displayId == 26338 && battleMap->GetGOInfo()->spellCaster.spell == 234183,
        "The battle map did not load with its Legion visual and native credit spell");
    return *battleMap;
}

void PlayWardens(DungeonPlayer& visitor, Map& map)
{
    for (uint32 offset = 0; offset < 3; ++offset)
    {
        GameObject& battleMap = LoadBattleMap(map, FirstBattleMap + offset);
        Require(visitor.InSamePhase(&battleMap), "An active map is hidden from the wardens quest visitor");
        if (!offset)
        {
            map.PlayerRelocation(&visitor, battleMap.GetPositionX() + 18.0f, battleMap.GetPositionY(), battleMap.GetPositionZ(), 0.0f);
            ClickCage(visitor, battleMap);
            Require(!visitor.GetQuestObjectiveData(Wardens, 117757), "An out-of-range map click advanced the optional objective");
        }
        MoveTo(visitor, battleMap);
        ClickCage(visitor, battleMap);
        Tick(visitor);
        Require(visitor.GetQuestObjectiveData(Wardens, 117757) == 1 && !visitor.WorldQuestCompleted(Wardens),
            "The Farondale map did not award one optional credit while preserving the quest's main objective");
    }
    auto const* rescue = sSpellMgr->GetSpellInfo(230905);
    Require(rescue, "The original Scalewarden spell is missing");
    for (uint32 count = 0; count < 10; ++count)
    {
        Creature& captive = LoadEnemy(map, FarondaleSpawn + count);
        Require(visitor.InSamePhase(&captive), "The native Farondale captive is out of phase");
        MoveTo(visitor, captive);
        WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
        packet.SpellClickUnitGuid = captive.GetGUID();
        visitor.GetGlobalCooldownMgr().CancelGlobalCooldown(rescue); // Simulate the time moving to the next captive.
        visitor.GetSession()->HandleSpellClick(packet);
        for (unsigned tick = 0; tick < 20; ++tick)
            Tick(visitor);
        int32 const firstClick = visitor.GetQuestObjectiveData(Wardens, 115969);
        visitor.GetGlobalCooldownMgr().CancelGlobalCooldown(rescue);
        visitor.GetSession()->HandleSpellClick(packet);
        for (unsigned tick = 0; tick < 20; ++tick)
            Tick(visitor);
        if (count < 9)
        {
            std::cout << "Scalewarden " << count + 1 << ": first " << firstClick << ", after retry " << visitor.GetQuestObjectiveData(Wardens, 115969)
                << ", spellclick flag " << captive.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK)
                << ", LOS " << visitor.IsWithinLOSInMap(&captive) << ", captive area " << captive.GetAreaId() << '\n';
            Require(!visitor.WorldQuestCompleted(Wardens) && firstClick == int32(count + 1) &&
                visitor.GetQuestObjectiveData(Wardens, 115969) == firstClick, "The native rescue lost a rescued dragon or counted a repeated click");
        }
    }
}

void CheckRoute(Route const& route, bool baseline)
{
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest && sPhaseStore.LookupEntry(route.Phase), "A Legion assault quest or its 7.3.5 phase is unavailable");
    auto const* schedule = (sQuestDataStore->*Access(AssaultScheduleTag{}))(route.Quest, quest->QuestInfoID, route.Variable);
    Require(schedule && schedule->Timer == 21600, "The six-hour assault schedule is missing");
    if (baseline)
    {
        auto result = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature WHERE guid=" UI64FMTD, route.Spawn);
        Require(schedule->AreaIDs.empty() && result && !result->Fetch()[0].GetUInt32(), "The original missing start and actor were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: missing area and assault actor for " << route.Quest << '\n';
        return;
    }

    Require(schedule->AreaIDs == std::vector<uint32>{route.Area} && !sQuestDataStore->GetWorldQuest(quest), "The assault started outside its rotation");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(Legion, route.Quest * 10 + race, 0, DIFFICULTY_NONE);
        Creature& first = LoadEnemy(map, route.Spawn);
        AssaultPlayer visitor(map, race, route.Quest * 10 + race);
        MoveTo(visitor, first);
        visitor.UpdateZone(route.Zone, route.Area);
        visitor.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(visitor.getLevel()));
        visitor.RefreshWorldQuestAreaTasks();
        Require(!visitor.InSamePhase(&first), "The assault's inactive placement is visible");
        if (race == RACE_HUMAN)
            Require((sQuestDataStore->*Access(AssaultRotationTag{}))(schedule, schedule->worldQuest), "The assault cannot rotate in");
        visitor.RefreshWorldQuestAreaTasks();
        Require(visitor.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The assault ignored its Legion achievement gate");
        visitor.UnlockAssaults();
        visitor.RefreshWorldQuestAreaTasks();
        Tick(visitor);
        Require(visitor.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && visitor.InSamePhase(&first), "The eligible visitor cannot reach the active assault");

        if (route.Quest == Zagmothar)
        {
            Require(first.GetEntry() == 117964 && first.GetWaypointPath() == ZagmotharSpawn && sSpellMgr->GetSpellInfo(238586),
                "Zagmothar lost his patrol or the Legion Hateful Smash spell");
            if (race == RACE_HUMAN)
                Kill(visitor, visitor, first);
            else
            {
                DungeonPet pet(visitor, map);
                pet.*Access(AssaultPetControlTag{}) = true;
                Kill(visitor, pet, first);
            }
        }
        else if (route.Quest == Tadpoles)
            PlayTadpoles(visitor, map);
        else
            PlayWardens(visitor, map);

        Tick(visitor);
        Require(visitor.WorldQuestCompleted(route.Quest) && !visitor.CanRewardWorldQuest(quest) && !visitor.InSamePhase(&first),
            "The assault did not award once and remove the active phase");
        std::cout << "PASS Legion assault quest " << route.Quest << " completed for race " << unsigned(race) << '\n';
    }

    Map map(Legion, route.Quest * 10 + 3, 0, DIFFICULTY_NONE);
    Creature& actor = LoadEnemy(map, route.Spawn);
    AssaultPlayer lateVisitor(map, RACE_HUMAN, route.Quest * 10 + 3);
    MoveTo(lateVisitor, actor);
    lateVisitor.UpdateZone(route.Zone, route.Area);
    lateVisitor.UnlockAssaults();
    lateVisitor.RefreshWorldQuestAreaTasks();
    Tick(lateVisitor);
    Require(lateVisitor.InSamePhase(&actor), "The late eligible player cannot see the running assault");
    GameObject* battleMap = route.Quest == Wardens ? &LoadBattleMap(map, FirstBattleMap) : nullptr;
    if (battleMap)
    {
        MoveTo(lateVisitor, *battleMap);
        Require(lateVisitor.InSamePhase(battleMap), "The unfinished player cannot see the active battle map");
    }
    sQuestDataStore->ResetWorldQuest(route.Quest);
    sQuestDataStore->QueueWorldQuestTaskRefreshes();
    (lateVisitor.*Access(AssaultKillQueueTag{})).Update(1);
    Tick(lateVisitor);
    Require(!lateVisitor.InSamePhase(&actor) && !lateVisitor.CanRewardWorldQuest(quest), "A rotation left the assault visible or rewardable after it expired");
    if (battleMap)
    {
        ClickCage(lateVisitor, *battleMap);
        Require(!lateVisitor.InSamePhase(battleMap) && !lateVisitor.GetQuestObjectiveData(Wardens, 117757),
            "The expired rotation kept the battle map visible or creditable");
    }
    std::cout << "PASS Legion assault quest " << route.Quest << " cleaned up an unfinished attempt on rotation end\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        bool const baseline = std::getenv("LEGION_ASSAULT_WARDENS_BASELINE") != nullptr;
        uint32 eliteZone = 0;
        if (std::getenv("LEGION_ASSAULT_STORMHEIM_ELITES"))
            eliteZone = Stormheim;
        if (std::getenv("LEGION_ASSAULT_HIGHMOUNTAIN_ELITES"))
            eliteZone = Highmountain;
        LoadAssaults(baseline, eliteZone);
        if (eliteZone == Stormheim)
            CheckAssaultElites(std::getenv("LEGION_ASSAULT_STORMHEIM_BASELINE") != nullptr, Stormheim, 45839, 13005,
                {{46006,117065,8375,7502,13074,11298958}, {46017,118013,7541,7504,13083,11298964}});
        else if (eliteZone == Highmountain)
        {
            if (std::getenv("LEGION_ASSAULT_HIGHMOUNTAIN_BASELINE"))
                CheckAssaultElites(true, Highmountain, 45840, 13003, {{46279,117047,7800,7468,13227,373504}});
            else
            {
                bool const missingLarthogg = std::getenv("LEGION_ASSAULT_LARTHOGG_BASELINE") != nullptr;
                CheckLarthoggPatrol(missingLarthogg);
                if (!missingLarthogg)
                    CheckAssaultElites(false, Highmountain, 45840, 13003,
                        {{46279,117047,7800,7468,13227,373504}, {Larthogg,LarthoggEntry,7987,7471,13099,LarthoggSpawn}});
            }
        }
        else if (std::getenv("LEGION_ASSAULT_FARONDALE_MAP_BASELINE"))
        {
            Require(sSpellMgr->GetSpellInfo(234183) && !sObjectMgr->GetGOData(FirstBattleMap),
                "The existing credit spell without a placed battle map was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: Farondale has its credit spell but no clickable map\n";
        }
        else if (std::getenv("LEGION_ASSAULT_TADPOLE_BASELINE"))
        {
            Require(sObjectMgr->GetGOData(CoveSpawn) && !sObjectMgr->GetCreatureData(CoveCaptives),
                "The working cage without captives was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: Shipwreck Cove cages have no associated tadpoles\n";
        }
        else
            for (auto const& route : Routes)
                CheckRoute(route, baseline);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}

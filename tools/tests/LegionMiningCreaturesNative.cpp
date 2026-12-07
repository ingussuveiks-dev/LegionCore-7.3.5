#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include <span>

void AddSC_highmountain_rumbler();

struct MiningPetControlTag
{
    using Type = bool Unit::*;
    friend Type Access(MiningPetControlTag);
};
template struct FixtureAccess<MiningPetControlTag, &Unit::m_ControlledByPlayer>;

namespace
{
constexpr uint32 CorpseMining = 32606;
struct CreatureRoute
{
    uint32 Quest, Creature, Item, Amount;
    std::vector<uint32> Areas;
    uint32 Phase, Variable, First, Last;
    uint32 Zone = Highmountain;
    uint32 UnlockQuest = Unlock;
};
CreatureRoute const Basilisks[] = {
    {41196, 103514, 134104, 60, {8019}, 6333, 10871, 25310170, 25310181},
    {41198, 103514, 134104, 60, {7836}, 6334, 10872, 25310182, 25310193}
};
CreatureRoute const Rumblers[] = {
    {41199, 103604, 134106, 12, {8050}, 6335, 10873, 25310194, 25310207}
};
CreatureRoute const RegionalBasilisks[] = {
    {41498, 103514, 134104, 60, {7351}, 6389, 11147, 25310395, 25310406, Azsuna},
    {41502, 103514, 134104, 60, {7668}, 6390, 11150, 25310407, 25310418, Valsharah},
    {41503, 103514, 134104, 60, {7746}, 6393, 11151, 25310419, 25310430, Valsharah},
    {41504, 103514, 134104, 60, {7667, 7913}, 6394, 11152, 25310431, 25310442, Valsharah},
    {41506, 103514, 134104, 60, {8393}, 6395, 11154, 25310443, 25310450, Stormheim, StormheimUnlock},
    {41507, 103514, 134104, 60, {7847, 8428}, 6397, 11155, 25310451, 25310462, Stormheim, StormheimUnlock}
};
CreatureRoute const StormheimCoast[] = {
    {41505, 103514, 134104, 60, {7541}, 6398, 11153, 25310463, 25310474, Stormheim, StormheimUnlock}
};

class MiningGuardian : public Guardian
{
public:
    MiningGuardian(LootPlayer& owner, Map& map) : Guardian(nullptr, &owner, false)
    {
        auto const position = owner.GetPosition();
        Require(Create(201, &map, 1, 299, 0, ALLIANCE, position.GetPositionX(), position.GetPositionY(),
            position.GetPositionZ(), position.GetOrientation()), "Cannot create a mining test guardian");
        SetOwnerGUID(owner.GetGUID());
        SetCreatorGUID(owner.GetGUID());
        setFaction(owner.getFaction());
        this->*Access(MiningPetControlTag{}) = true;
        Require(map.AddToMap(static_cast<Creature*>(this)), "Cannot publish the mining test guardian");
    }

    void AddToWorld() override
    {
        sObjectAccessor->AddObject(static_cast<Creature*>(this));
        Unit::AddToWorld();
        Require(AIM_Initialize(new NullCreatureAI(this)), "Cannot initialize the mining test guardian");
    }

    ~MiningGuardian()
    {
        CombatStop(true);
        CastStop();
        RemoveAllAuras();
        m_Events.KillAllEvents(true);
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

void LoadMiningCreatures(bool baseline, bool rumblers, bool leyworms, bool regional, bool coast, std::string const& migration)
{
    std::string const quests = coast ? "(41505)" : regional ? "(41498,41502,41503,41504,41506,41507)" :
        leyworms ? "(41500)" : rumblers ? "(41199)" : "(41196,41198)";
    std::string const templates = quests.substr(0, quests.size() - 1) + (regional || coast ? ",41694,45727)" : ",41694)");
    std::string const phases = coast ? "((7541,1741))" : regional ? "((7334,1735),(7558,1736),(7558,1737),(7558,1738),(7541,1739),(7541,1740))" :
        rumblers ? "((7503,1707))" : "((7503,1705),(7503,1706))";
    std::string const creatures = leyworms ? "(106630,109338)" : rumblers ? "(103604)" : "(103514)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN" + templates);
    ShadowWorldTable("quest_objectives", "QuestID IN" + templates);
    ShadowWorldTable("world_quest_update", "QuestID IN" + quests);
    ShadowWorldTable("creature", "id IN" + creatures);
    ShadowWorldTable("creature_loot_template", "Entry IN" + creatures);
    ShadowWorldTable("skinning_loot_template", "Entry IN" + creatures);
    if (!leyworms)
        ShadowWorldTable("phase_definitions", "(zoneId,entry) IN" + phases);
    auto conditions = "(SourceTypeOrReferenceId IN(1,11) AND SourceGroup IN" + creatures + ')';
    if (!leyworms)
        conditions += " OR (SourceTypeOrReferenceId=23 AND (SourceGroup,SourceEntry) IN" + phases + ')';
    ShadowWorldTable("conditions", conditions);
    if (rumblers)
    {
        ShadowWorldTable("creature_template", "entry=103604");
        ShadowWorldTable("creature_template_scaling", "Entry=103604");
    }
    if (coast)
    {
        ShadowWorldTable("quest_poi", "QuestId=41505");
        ShadowWorldTable("quest_poi_points", "QuestId=41505");
    }
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionMiningCreatures.inc"
        , regional ? std::size(RegionalBasilisks) + 2 : rumblers || leyworms ? 2 : 3, regional || coast ? StormheimUnlock : 45088);
    if (coast)
        sQuestDataStore->LoadQuestPOI();

    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE native_mining_creature_rotation LIKE world_quest");
    CharacterDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest LIKE native_mining_creature_rotation");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    if (!baseline)
    {
        sObjectMgr->LoadEquipmentTemplates();
        if (rumblers)
        {
            sObjectMgr->LoadCreatureTemplates();
            sObjectMgr->LoadCreatureScalingData();
        }
        auto largestSpawn = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
        Require(bool(largestSpawn), "Could not read the mining creature GUIDs");
        ObjectAccessor::SetGuidSize(HighGuid::Creature, largestSpawn->Fetch()[0].GetUInt64() + 1);
        sObjectMgr->LoadCreatures();
        Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))(), "The creature loot store did not load");
        Require((LootTemplates_Skinning.*Access(LoadLootTableTag{}))(), "The mining loot store did not load");
        if (!leyworms)
            sObjectMgr->LoadPhaseDefinitions();
        sConditionMgr->LoadConditions();
    }
    sQuestDataStore->LoadWorldQuestTemplates();
    Require(sQuestDataStore->GetWorldQuestMap()->empty(), "Fixture loaded a persisted rotation");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

unsigned TakeCorpseLoot(LootPlayer& player, Creature& corpse, Loot& loot, uint32 item)
{
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, OWNER_PERMISSION);
    unsigned collected = 0;
    for (auto const& drop : response.Items)
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({loot.GetGUID(), drop.LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        if (drop.Loot.ItemID == item)
            collected += drop.Quantity;
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = corpse.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return collected;
}

void CheckLeyworms(bool baseline)
{
    constexpr uint32 QuestId = 41500, Spike = 134104, Leyhollow = 7943, Variable = 11148;
    constexpr uint32 Worm = 106630, Sorcerite = 109338;
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto const* task = sQuestV2CliTaskStore.LookupEntry(QuestId);
    auto const* admission = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
    Require(quest && quest->GetObjectives().size() == 1 && admission && admission->PrevQuestID[0] == Unlock &&
        task->FiltMinSkillID == SKILL_MINING && task->FiltMinSkillValue == 75, "The native Leyworms task differs");
    auto const& objective = quest->GetObjectives().front();
    auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(QuestId, quest->QuestInfoID, Variable);
    Require(objective.Type == QUEST_OBJECTIVE_ITEM && objective.ObjectID == Spike, "Leyworms must use the native quest item");
    if (baseline)
    {
        Require(!rotation && quest->AreaGroupID == 4168 && objective.Amount == 40, "The old Leyworms task did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL: Leyworms has no rotation, an overbroad area group and a 40-spike objective\n";
        return;
    }

    Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == std::vector<uint32>{Leyhollow} &&
        quest->AreaGroupID == 4690 && sDB2Manager.GetAreasForGroup(quest->AreaGroupID) == rotation->AreaIDs &&
        objective.Amount == 15, "Leyworms did not load the released count and area");
    Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Leyworms rotation did not start");
    constexpr std::pair<uint32, uint32> placements[] = {
        {Worm, 266707}, {Sorcerite, 266720}, {Worm, 266710}, {Sorcerite, 266726}, {Worm, 266712},
        {Sorcerite, 266731}, {Worm, 266715}, {Sorcerite, 267697}, {Worm, 266717}, {Sorcerite, 267738},
        {Worm, 266727}, {Sorcerite, 267748}, {Worm, 266729}, {Worm, 267699}, {Worm, 267737}
    };
    auto const* origin = sObjectMgr->GetCreatureData(placements[0].second);
    Require(origin, "The original Leyhollow spawn did not load");
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        uint32 const playerGuid = QuestId * 10 + race;
        Map map(MapId, playerGuid, 0, DIFFICULTY_NONE);
        Position const approach{873.075f, 6492.31f, 148.849f};
        map.LoadGrid(approach.GetPositionX(), approach.GetPositionY());
        LootPlayer player(KeepSession(map, "Leyhollow miner"), map, playerGuid, approach);
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.GetPhaseMgr().NotifyStoresReloaded();
        player.SetSkill(SKILL_MINING, 1, 75, 800);
        map.PlayerRelocation(&player, origin->posX, origin->posY, origin->posZ, origin->orientation);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE, "Leyworms admitted a miner without the unlock");
        player.SetSkill(SKILL_MINING, 1, 74, 800);
        player.SetRewardedQuest(Unlock);
        player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE, "Leyworms ignored the mining threshold");
        map.PlayerRelocation(&player, approach.GetPositionX(), approach.GetPositionY(), approach.GetPositionZ(), 0.f);
        player.SetSkill(SKILL_MINING, 1, 75, 800);
        player.RefreshWorldQuestAreaTasks();
        Require(player.FindQuestSlot(QuestId) == MAX_QUEST_LOG_SIZE, "The surface above Leyhollow activated Leyworms");
        map.PlayerRelocation(&player, origin->posX, origin->posY, origin->posZ, origin->orientation);
        player.RefreshWorldQuestAreaTasks();
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Leyworms did not activate inside Leyhollow");

        LootPet pet(player, map);
        pet.*Access(MiningPetControlTag{}) = true;
        MiningGuardian guardian(player, map);
        std::array<Unit*, 3> killers{&pet, &guardian, &player};
        std::set<uint32> minedSources;
        unsigned collected = 0, attempt = 0;
        for (auto const& placement : placements)
        {
            if (player.WorldQuestCompleted(QuestId))
                break;
            auto const* location = sObjectMgr->GetCreatureData(placement.second);
            Require(location, "The source fixture must use an existing Leyhollow placement");
            map.LoadGrid(location->posX, location->posY);
            uint32 zone, area;
            map.GetZoneAndAreaId(zone, area, location->posX, location->posY, location->posZ);
            auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, placement.first, placement.second));
            Require(zone == Azsuna && area == Leyhollow && creature && player.InSamePhase(creature) &&
                creature->GetCreatureTemplate()->GetRequiredLootSkill() == SKILL_MINING,
                "The source fixture must be a native minable Leyhollow creature");
            map.PlayerRelocation(&player, location->posX, location->posY, location->posZ, location->orientation);
            auto* killer = killers[attempt++ % killers.size()];
            killer->Relocate(player.GetPosition());
            killer->DealDamage(creature, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            Require(!creature->IsAlive() && creature->GetLootRecipient() == &player, "Leyhollow lost the controlled creator's tap");
            WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
            open.Unit = creature->GetGUID();
            player.GetSession()->HandleLootUnit(open);
            if (player.GetLootGUID() == creature->GetGUID())
                collected += TakeCorpseLoot(player, *creature, creature->loot, Spike);
            if (player.WorldQuestCompleted(QuestId))
                break;
            Require(player.CastSpell(creature, CorpseMining, false) == SPELL_CAST_OK, "The Leyhollow corpse cannot be mined at skill 75");
            Advance(player, 4000);
            Require(player.GetLootGUID() == creature->GetGUID() && !creature->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE),
                "Corpse mining did not open loot and consume the native mining action");
            unsigned const gathered = TakeCorpseLoot(player, *creature, creature->loot, Spike);
            Require(gathered == 1, "Each native mining action must offer a single Leyworms spike");
            collected += gathered;
            minedSources.insert(placement.first);
            if (!player.WorldQuestCompleted(QuestId))
                Require(player.GetItemCount(Spike) == collected, "The carried spikes did not match the native loot");
        }
        Require(collected == 15 && minedSources == std::set<uint32>{Worm, Sorcerite} && player.WorldQuestCompleted(QuestId) &&
            !player.CanRewardWorldQuest(quest) && !player.HasItemCount(Spike), "Leyworms must complete once and consume the spikes");
        auto* subsequent = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Worm, 267747));
        Require(subsequent && subsequent->IsAlive(), "The follow-up Leyhollow spawn must remain available");
        auto const& position = subsequent->GetPosition();
        map.PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        player.DealDamage(subsequent, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = subsequent->GetGUID();
        player.GetSession()->HandleLootUnit(open);
        if (player.GetLootGUID() == subsequent->GetGUID())
            Require(!TakeCorpseLoot(player, *subsequent, subsequent->loot, Spike), "The completed miner received another corpse spike");
        Require(player.CastSpell(subsequent, CorpseMining, false) == SPELL_CAST_OK, "The completed task must preserve ordinary corpse mining");
        Advance(player, 4000);
        Require(player.GetLootGUID() == subsequent->GetGUID() && !TakeCorpseLoot(player, *subsequent, subsequent->loot, Spike) &&
            !player.HasItemCount(Spike), "The completed miner received another quest spike from ordinary mining");
        std::cout << "PASS Leyworms actual corpse mining and once-only reward race=" << unsigned(race) << '\n';
    }
}

Creature& PlacedMiningCreature(Map& map, CreatureRoute const& route, uint32 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement, "The mining creature placement did not load");
    map.LoadGrid(placement->posX, placement->posY);
    uint32 zone, area;
    map.GetZoneAndAreaId(zone, area, placement->posX, placement->posY, placement->posZ);
    Require(zone == route.Zone && std::find(route.Areas.begin(), route.Areas.end(), area) != route.Areas.end(),
        "The creature is outside the actual task area");
    if (route.Zone != Highmountain)
    {
        // The original Hafr Fjall spawns are slightly above the extracted surface.
        float const floorTolerance = guid < route.First ? 0.35f : 0.22f;
        Require(std::abs(map.GetHeight(placement->posX, placement->posY, placement->posZ + 0.25f, true, 4.f) -
            placement->posZ) < floorTolerance, "The creature is off the verified local floor");
    }
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.Creature, guid));
    Require(creature && creature->GetCreatureTemplate()->GetRequiredLootSkill() == SKILL_MINING,
        "The mining creature is missing or uses another profession");
    return *creature;
}

void MoveTo(Map& map, LootPlayer& player, Creature const& creature)
{
    map.PlayerRelocation(&player, creature.GetPositionX(), creature.GetPositionY(), creature.GetPositionZ(), creature.GetOrientation());
    if (player.IsWithinLOSInMap(&creature))
        return;

    // On uneven ground a miner stands beside the hit sphere instead of inside it.
    for (auto const& offset : std::array<std::pair<float, float>, 8>{{
        {1.5f, 0.f}, {-1.5f, 0.f}, {0.f, 1.5f}, {0.f, -1.5f},
        {2.4f, 1.2f}, {-2.4f, 1.2f}, {1.2f, -2.4f}, {1.2f, 2.4f}}})
    {
        float const x = creature.GetPositionX() + offset.first;
        float const y = creature.GetPositionY() + offset.second;
        float const z = map.GetHeight(x, y, creature.GetPositionZ() + 0.25f, true, 4.f);
        if (std::abs(z - creature.GetPositionZ()) > 1.4f || map.IsInWater(x, y, z + 0.8f))
            continue;
        map.PlayerRelocation(&player, x, y, z, creature.GetOrientation());
        if (player.IsWithinLOSInMap(&creature))
            return;
    }
    Require(false, "No walkable mining position has line of sight to the creature");
}

void CheckLootTapBoundaries(CreatureRoute const& route)
{
    Map map(MapId, route.Quest * 10, 0, DIFFICULTY_NONE);
    auto& first = PlacedMiningCreature(map, route, route.First);
    auto& second = PlacedMiningCreature(map, route, route.First + 1);
    auto& attacker = PlacedMiningCreature(map, route, route.First + 2);
    LootPlayer original(KeepSession(map, "Original tap"), map, route.Quest * 10 + 3, first.GetPosition());
    LootPlayer owner(KeepSession(map, "Pet owner"), map, route.Quest * 10 + 4, first.GetPosition());
    for (LootPlayer* player : {&original, &owner})
    {
        PrepareVisitor(*player, RACE_HUMAN);
        player->SetLevel(110);
        player->SetRewardedQuest(route.UnlockQuest);
        player->SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(route.UnlockQuest), true);
        player->SetSkill(SKILL_MINING, 1, 75, 800);
        player->GetPhaseMgr().NotifyStoresReloaded();
        player->RefreshWorldQuestAreaTasks();
        Advance(*player, 400);
    }
    LootPet pet(owner, map);
    pet.*Access(MiningPetControlTag{}) = true;
    original.DealDamage(&first, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(first.IsAlive() && first.GetLootRecipient() == &original, "A nonlethal player blow must establish the first tap");
    pet.DealDamage(&first, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!first.IsAlive() && first.GetLootRecipient() == &original, "The pet's last hit stole another player's existing tap");
    attacker.DealDamage(&second, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(!second.IsAlive() && !second.GetLootRecipient(), "An ownerless attacker created a player tap");
}

void CheckCoastAdmission(CreatureRoute const& route, bool counterfactual)
{
    uint32 const quest = route.Quest;
    Position const outside{2515.38f, 472.895f, 50.9508f};
    Map map(MapId, quest * 10 + 3, 0, DIFFICULTY_NONE);
    auto& inside = PlacedMiningCreature(map, route, route.First + 4);
    map.LoadGrid(outside.GetPositionX(), outside.GetPositionY());
    LootPlayer player(KeepSession(map, "Stormheim coastal miner"), map, quest * 10 + 3, outside);
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(110);
    player.SetSkill(SKILL_MINING, 1, 75, 800);
    player.SetRewardedQuest(StormheimUnlock);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(StormheimUnlock), true);
    player.GetPhaseMgr().NotifyStoresReloaded();
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    Require(zone == Stormheim && area == Stormheim, "The boundary test must stay in the same native area");
    player.RefreshWorldQuestAreaTasks();
    if (counterfactual)
    {
        Require(player.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE,
            "The original server must reproduce zone-wide admission with the restored data");
        std::cout << "EXPECTED COUNTERFACTUAL: the original server admits the Stormheim Basilisk task outside its native polygon\n";
        return;
    }
    Require(player.FindQuestSlot(quest) == MAX_QUEST_LOG_SIZE && !player.InSamePhase(&inside),
        "The Stormheim coast task leaked outside the native polygon");

    player.UpdateZone(Stormheim, Stormheim);
    auto move = [&](Position const& position) {
        Require(player.UpdatePosition(position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(),
            position.GetOrientation(), false), "The coastal fixture must execute a native movement update");
        for (uint32 step = 0; step < 15; ++step)
            player.Update(100);
        Advance(player, 400);
        player.GetZoneAndAreaId(zone, area);
        Require(zone == Stormheim && area == Stormheim, "Moving across the polygon must preserve the zone and area");
    };
    move(inside.GetPosition());
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(&inside),
        "Native movement inside the polygon did not activate and phase the task");
    move(outside);
    Require(player.FindQuestSlot(quest) == MAX_QUEST_LOG_SIZE && player.GetQuestStatus(quest) == QUEST_STATUS_NONE &&
        !player.InSamePhase(&inside), "Leaving the polygon left the active task or phase behind");
    move(inside.GetPosition());
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(&inside),
        "Re-entering the polygon did not restore the task");
    std::cout << "PASS Stormheim native quest polygon entry, exit and re-entry within one area\n";
}

void CheckCreatureRoute(CreatureRoute const& route, uint32 otherQuest, uint8 race, bool tapBaseline)
{
    uint32 const playerGuid = route.Quest * 10 + race;
    Map map(MapId, playerGuid, 0, DIFFICULTY_NONE);
    auto& first = PlacedMiningCreature(map, route, route.First);
    LootPlayer player(KeepSession(map, "Leystone creature miner"), map, playerGuid, first.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(110);
    player.GetPhaseMgr().NotifyStoresReloaded();
    player.SetSkill(SKILL_MINING, 1, 74, 800);
    Require(!player.InSamePhase(&first), "The basilisk phase appeared before the quest");
    player.RefreshWorldQuestAreaTasks();
    Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The basilisk quest admitted a locked miner");
    player.SetRewardedQuest(route.UnlockQuest);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(route.UnlockQuest), true);
    player.RefreshWorldQuestAreaTasks();
    Require(player.FindQuestSlot(route.Quest) == MAX_QUEST_LOG_SIZE, "The basilisk quest ignored the mining threshold");
    player.SetSkill(SKILL_MINING, 1, 75, 800);
    player.RefreshWorldQuestAreaTasks();
    Advance(player, 400);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(&first) &&
        (!otherQuest || player.FindQuestSlot(otherQuest) == MAX_QUEST_LOG_SIZE), "The task was not restricted to its own area");

    // Pet and guardian fixtures use the same controlled bit that normal minion initialization sets.
    LootPet pet(player, map);
    pet.*Access(MiningPetControlTag{}) = true;
    MiningGuardian guardian(player, map);
    Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player && guardian.GetCharmerOrOwnerPlayerOrPlayerItself() == &player,
        "The mining fixtures must resolve to the actual controlled owner");
    std::array<Unit*, 3> killers{&pet, &guardian, &player};
    if (route.Zone == Highmountain)
        player.SetSkill(SKILL_MINING, 1, 800, 800);
    unsigned collected = 0, mined = 0, corpseOre = 0;
    std::vector<uint32> placements;
    for (uint32 guid = route.First; guid <= route.Last; ++guid)
        placements.push_back(guid);
    if (route.Quest == 41506)
        placements.insert(placements.end(), {293684, 293685, 293686, 293700});
    for (uint32 attempt = 0; attempt < 30 && !player.WorldQuestCompleted(route.Quest); ++attempt)
    {
        auto& creature = PlacedMiningCreature(map, route, placements[attempt % placements.size()]);
        MoveTo(map, player, creature);
        player.RefreshWorldQuestAreaTasks();
        Require(player.InSamePhase(&creature), "The eligible miner cannot see the creature");
        if (!creature.IsAlive())
            creature.Respawn(true);
        Require(creature.IsAlive(), "The corpse fixture did not respawn the source");
        Unit* killer = killers[attempt % killers.size()];
        killer->Relocate(player.GetPosition());
        killer->DealDamage(&creature, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(!creature.IsAlive(), "The real killing blow did not kill a placed creature");
        if (tapBaseline)
        {
            Require(!creature.GetLootRecipient(), "The original pet tap defect did not reproduce");
            std::cout << "EXPECTED COUNTERFACTUAL: one-hit player pet leaves the native mining corpse without an owner tap\n";
            return;
        }
        if (creature.GetLootRecipient() != &player)
            std::cerr << "tap attempt=" << attempt << " controlled=" << killer->IsControlledByPlayer()
                << " owner=" << (killer->GetCharmerOrOwnerPlayerOrPlayerItself() == &player)
                << " damage=" << creature.IsDamageEnoughForLootingAndReward() << " tap=" << creature.hasLootRecipient() << '\n';
        Require(creature.GetLootRecipient() == &player, "The kill did not attribute the corpse to its eligible player");
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = creature.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        if (player.GetLootGUID() == creature.GetGUID())
        {
            unsigned const gathered = TakeCorpseLoot(player, creature, creature.loot, route.Item);
            collected += gathered;
            corpseOre += gathered;
        }
        if (player.WorldQuestCompleted(route.Quest))
            break;
        if (creature.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE))
        {
            auto const cast = player.CastSpell(&creature, CorpseMining, false);
            if (cast != SPELL_CAST_OK)
                std::cerr << "corpse mining quest=" << route.Quest << " guid=" << creature.GetGUID().GetCounter() <<
                    " result=" << unsigned(cast) << " corpseLooted=" << creature.loot.isLooted() <<
                    " distance=" << player.GetDistance(&creature) << " mining=" << player.GetSkillValue(SKILL_MINING) << '\n';
            Require(cast == SPELL_CAST_OK, "The actual corpse-mining spell does not start");
            Advance(player, 4000);
            Require(player.GetLootGUID() == creature.GetGUID() && !creature.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE),
                "Corpse mining did not open the native loot or consumed the action twice");
            unsigned const gathered = TakeCorpseLoot(player, creature, creature.loot, route.Item);
            collected += gathered;
            mined += gathered;
        }
        if (!player.WorldQuestCompleted(route.Quest))
            Require(player.GetItemCount(route.Item) == collected, "The native loot packets did not account for the carried objective ore");
    }
    Advance(player, 400);
    if (!player.WorldQuestCompleted(route.Quest) || player.HasItemCount(route.Item))
        std::cerr << "quest=" << route.Quest << " corpse=" << corpseOre << " mined=" << mined << " total=" << collected <<
            " complete=" << player.WorldQuestCompleted(route.Quest) << " items=" << player.GetItemCount(route.Item) <<
            " phase=" << player.HasPhaseId(route.Phase) << '\n';
    Require(corpseOre && mined && collected >= route.Amount && player.WorldQuestCompleted(route.Quest) &&
        (!otherQuest || !player.WorldQuestCompleted(otherQuest)) && !player.CanRewardWorldQuest(sQuestDataStore->GetQuestTemplate(route.Quest)) &&
        !player.HasPhaseId(route.Phase) && !player.HasItemCount(route.Item), "Native loot did not finish and clean up its own task once");
    std::cout << "PASS mining quest " << route.Quest << " race=" << unsigned(race) << " corpse=" << corpseOre << " mined=" << mined << '\n';
}

void CheckRumblerCombat(CreatureRoute const& route)
{
    constexpr uint32 Petrify = 213526, CrystalShards = 216981;
    Map map(MapId, route.Quest * 10, 0, DIFFICULTY_NONE);
    auto& elemental = PlacedMiningCreature(map, route, route.First);
    LootPlayer player(KeepSession(map, "Sylvan Falls combat"), map, route.Quest * 10, elemental.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(110);
    player.SetMaxHealth(1000000000);
    player.SetHealth(1000000000);
    player.SetRewardedQuest(Unlock);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
    player.SetSkill(SKILL_MINING, 1, 75, 800);
    player.GetPhaseMgr().NotifyStoresReloaded();
    player.RefreshWorldQuestAreaTasks();
    Advance(player, 400);
    Require(elemental.InSamePhase(&player) && elemental.getLevel() == 110 && elemental.GetLevelForTarget(&player) == 110 &&
        elemental.IsValidAttackTarget(&player) && elemental.GetCreatureSpell(Petrify) && elemental.GetCreatureSpell(CrystalShards),
        "The restored Rumbler has an incorrect level, reaction or original spell list");
    elemental.AI()->AttackStart(&player);
    player.DealDamage(&elemental, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(elemental.isInCombat() && elemental.getVictim() == &player, "The restored Rumbler does not enter ordinary combat");
    bool petrified = false;
    for (uint32 step = 0; step < 1200 && !petrified; ++step)
    {
        elemental.Update(50);
        player.Unit::Update(50);
        petrified = player.HasAura(Petrify, elemental.GetGUID());
    }
    Require(petrified && player.IsAlive(), "The Rumbler did not apply native Petrify in combat");
    elemental.CombatStop(true);
    elemental.CastStop();
}

enum class ShardFight { Eruption, CasterDeath, Evade };

void CheckRumblerCrystalShards(CreatureRoute const& route, bool baseline, ShardFight fight)
{
    constexpr uint32 CrystalShards = 216981, Shard = 109132, SummonShard = 216987;
    uint32 const scene = route.Quest * 10 + 6 + 2 * uint32(fight);
    Map map(MapId, scene, 0, DIFFICULTY_NONE);
    auto& elemental = PlacedMiningCreature(map, route, route.First);
    LootPlayer player(KeepSession(map, "Sylvan Falls shard target"), map, scene, elemental.GetPosition());
    LootPlayer visitor(KeepSession(map, "Sylvan Falls unphased visitor"), map, scene + 1, elemental.GetPosition());
    for (LootPlayer* person : {&player, &visitor})
    {
        PrepareVisitor(*person, RACE_HUMAN);
        person->SetLevel(110);
        person->SetMaxHealth(1000000000);
        person->SetHealth(1000000000);
        person->GetPhaseMgr().NotifyStoresReloaded();
    }
    player.SetRewardedQuest(Unlock);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
    player.SetSkill(SKILL_MINING, 1, 75, 800);
    player.RefreshWorldQuestAreaTasks();
    Advance(player, 400);
    Require(elemental.InSamePhase(&player) && !elemental.InSamePhase(&visitor), "Shard target phases did not load");
    elemental.AI()->AttackStart(&player);
    player.DealDamage(&elemental, 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(elemental.isInCombat() && elemental.CastSpell(&player, CrystalShards, false) == SPELL_CAST_OK,
        "Original Crystal Shards did not start");
    Creature* shard = nullptr;
    for (uint32 step = 0; step < 500 && !shard; ++step)
    {
        elemental.Unit::Update(10);
        player.Unit::Update(10);
        shard = elemental.FindNearestCreature(Shard, 12.f);
    }
    if (baseline)
    {
        Require(!shard && player.GetHealth() == player.GetMaxHealth(), "The original Crystal Shards dummy did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL: Rumbler Crystal Shards finishes without a shard or eruption\n";
        return;
    }
    auto* summon = shard ? shard->ToTempSummon() : nullptr;
    Require(summon && summon->GetSummoner() == &elemental && summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) == SummonShard &&
        summon->InSamePhase(&player) && !summon->InSamePhase(&visitor), "Crystal Shards did not publish its native, phased summon");
    uint64 const before = player.GetHealth();
    ObjectGuid const shardGuid = summon->GetGUID();
    if (fight == ShardFight::CasterDeath)
        player.DealDamage(&elemental, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    if (fight == ShardFight::Evade)
    {
        elemental.AI()->EnterEvadeMode();
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(shardGuid) && player.GetHealth() == before, "Evade did not remove the previous attempt's shard");
        std::cout << "PASS Rumbler Crystal Shards: evade removes the previous shard\n";
        return;
    }
    for (uint32 step = 0; step < 290 && map.GetCreature(shardGuid); ++step)
        summon->Update(10);
    Require(player.GetHealth() == before, "The shard erupted before the native warning interval");
    for (uint32 step = 0; step < 150 && map.GetCreature(shardGuid); ++step)
    {
        summon->Update(10);
        map.RemoveAllObjectsInRemoveList();
    }
    Require(!map.GetCreature(shardGuid) && visitor.GetHealth() == visitor.GetMaxHealth(),
        "A shard survived its eruption window or damaged the unphased visitor");
    Require(fight == ShardFight::CasterDeath ? player.GetHealth() == before : player.GetHealth() < before,
        "The shard did not honor the living caster and its original damage effect");
    std::cout << "PASS Rumbler Crystal Shards: " << (fight == ShardFight::CasterDeath ? "caster death cancels damage" : "delayed native eruption and cleanup") << '\n';
}

void CheckMiningCreatures()
{
    bool const baseline = sConfigMgr->GetBoolDefault("LegionMining.Baseline", false);
    bool const tapBaseline = sConfigMgr->GetBoolDefault("LegionMining.TapBaseline", false);
    bool const rumblers = sConfigMgr->GetBoolDefault("LegionMining.Rumblers", false);
    bool const leyworms = sConfigMgr->GetBoolDefault("LegionMining.Leyworms", false);
    bool const regional = sConfigMgr->GetBoolDefault("LegionMining.RegionalBasilisks", false);
    bool const coast = sConfigMgr->GetBoolDefault("LegionMining.StormheimCoast", false);
    bool const coastBaseline = sConfigMgr->GetBoolDefault("LegionMining.StormheimCoastBaseline", false);
    bool const shards = sConfigMgr->GetBoolDefault("LegionMining.Shards", false);
    bool const shardBaseline = sConfigMgr->GetBoolDefault("LegionMining.ShardBaseline", false);
    if (shards || regional || coast)
    {
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
    }
    if (shards && !shardBaseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_highmountain_rumbler();
        sScriptMgr->SwapScriptContext(true);
    }
    std::span<CreatureRoute const> routes = coast ? std::span<CreatureRoute const>(StormheimCoast) :
        regional ? std::span<CreatureRoute const>(RegionalBasilisks) :
        rumblers ? std::span<CreatureRoute const>(Rumblers) : std::span<CreatureRoute const>(Basilisks);
    LoadMiningCreatures(baseline, rumblers, leyworms, regional, coast, sConfigMgr->GetStringDefault("LegionMining.Migration", ""));
    if (leyworms)
    {
        CheckLeyworms(baseline);
        return;
    }
    for (auto const& route : routes)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
        auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
        auto const* condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
        Require(quest && quest->GetObjectives().size() == 1 && condition && condition->PrevQuestID[0] == route.UnlockQuest &&
            task->FiltMinSkillID == SKILL_MINING && task->FiltMinSkillValue == 75, "The native mining quest changed");
        auto const& objective = quest->GetObjectives().front();
        auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(route.Quest, quest->QuestInfoID, route.Variable);
        auto count = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature WHERE map=1220 AND id=%u AND zoneId=%u AND PhaseId='%u'",
            route.Creature, route.Zone, route.Phase);
        Require(bool(count), "Cannot read the count of wild mining creatures");
        if (baseline)
        {
            Require(!rotation && !count->Fetch()[0].GetUInt64() && objective.ObjectID == int32(route.Item) && objective.Amount == (rumblers ? 8 : 40),
                "The old item amount, absent rotation and missing placements did not reproduce");
            std::cout << "EXPECTED COUNTERFACTUAL: unfinished mining world quest " << route.Quest << '\n';
            continue;
        }
        Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == route.Areas &&
            objective.ObjectID == int32(route.Item) && objective.Amount == int32(route.Amount) &&
            count->Fetch()[0].GetUInt64() == route.Last - route.First + 1, "The actual creature objective or placements did not load");
        if (quest->AreaGroupID)
        {
            auto nativeAreas = sDB2Manager.GetAreasForGroup(quest->AreaGroupID);
            std::sort(nativeAreas.begin(), nativeAreas.end());
            Require(nativeAreas == route.Areas, "The native mining area group differs from the rotation");
        }
        Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Mining rotation did not start");
    }
    if (baseline)
        return;
    if (coast)
    {
        CheckCoastAdmission(routes.front(), coastBaseline);
        if (coastBaseline)
            return;
    }
    auto const* spell = sSpellMgr->GetSpellInfo(CorpseMining);
    Require(spell && spell->HasEffect(SPELL_EFFECT_SKINNING), "The original creature-mining spell differs");
    if (rumblers)
        CheckRumblerCombat(routes[0]);
    if (rumblers && shards)
    {
        CheckRumblerCrystalShards(routes[0], shardBaseline, ShardFight::Eruption);
        if (shardBaseline)
            return;
        CheckRumblerCrystalShards(routes[0], false, ShardFight::CasterDeath);
        CheckRumblerCrystalShards(routes[0], false, ShardFight::Evade);
    }
    if (!tapBaseline && !rumblers)
        CheckLootTapBoundaries(routes[0]);
    for (std::size_t i = 0; i < routes.size(); ++i)
        for (uint8 race : {RACE_HUMAN, RACE_ORC})
        {
            uint32 const otherQuest = coast ? 0 : regional ? (routes[i].Zone == Azsuna ? 41502 : 41498) :
                rumblers ? 0 : routes[1 - i].Quest;
            CheckCreatureRoute(routes[i], otherQuest, race, tapBaseline);
            if (tapBaseline)
                return;
        }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMiningCreatures, false); }

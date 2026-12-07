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
    uint32 Quest, Creature, Item, Amount, Area, Phase, Variable, First, Last;
};
constexpr CreatureRoute Basilisks[] = {
    {41196, 103514, 134104, 60, 8019, 6333, 10871, 25310170, 25310181},
    {41198, 103514, 134104, 60, 7836, 6334, 10872, 25310182, 25310193}
};
constexpr CreatureRoute Rumblers[] = {
    {41199, 103604, 134106, 12, 8050, 6335, 10873, 25310194, 25310207}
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

void LoadMiningCreatures(bool baseline, bool rumblers, std::string const& migration)
{
    std::string const quests = rumblers ? "(41199)" : "(41196,41198)";
    std::string const templates = rumblers ? "(41199,41694)" : "(41196,41198,41694)";
    std::string const phases = rumblers ? "(1707)" : "(1705,1706)";
    std::string const creature = rumblers ? "103604" : "103514";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN" + templates);
    ShadowWorldTable("quest_objectives", "QuestID IN" + templates);
    ShadowWorldTable("world_quest_update", "QuestID IN" + quests);
    ShadowWorldTable("creature", "id=" + creature);
    ShadowWorldTable("creature_loot_template", "Entry=" + creature);
    ShadowWorldTable("skinning_loot_template", "Entry=" + creature);
    ShadowWorldTable("phase_definitions", "zoneId=7503 AND entry IN" + phases);
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=23 AND SourceGroup=7503 AND SourceEntry IN" + phases +
        ") OR (SourceTypeOrReferenceId IN(1,11) AND SourceGroup=" + creature + ")");
    if (rumblers)
    {
        ShadowWorldTable("creature_template", "entry=103604");
        ShadowWorldTable("creature_template_scaling", "Entry=103604");
    }
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "LegionMiningCreatures.inc"
        , rumblers ? 2 : 3);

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
        ObjectAccessor::SetGuidSize(HighGuid::Creature, rumblers ? Rumblers[0].Last + 1 : Basilisks[1].Last + 1);
        sObjectMgr->LoadCreatures();
        Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))(), "The creature loot store did not load");
        Require((LootTemplates_Skinning.*Access(LoadLootTableTag{}))(), "The mining loot store did not load");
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

Creature& PlacedMiningCreature(Map& map, CreatureRoute const& route, uint32 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement, "The mining creature placement did not load");
    map.LoadGrid(placement->posX, placement->posY);
    uint32 zone, area;
    map.GetZoneAndAreaId(zone, area, placement->posX, placement->posY, placement->posZ);
    Require(zone == Zone && area == route.Area, "The creature is outside the actual task area");
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.Creature, guid));
    Require(creature && creature->GetCreatureTemplate()->GetRequiredLootSkill() == SKILL_MINING,
        "The mining creature is missing or uses another profession");
    return *creature;
}

void MoveTo(Map& map, LootPlayer& player, Creature const& creature)
{
    map.PlayerRelocation(&player, creature.GetPositionX(), creature.GetPositionY(), creature.GetPositionZ(), creature.GetOrientation());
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
        player->SetRewardedQuest(Unlock);
        player->SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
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
    player.SetRewardedQuest(Unlock);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(Unlock), true);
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
    player.SetSkill(SKILL_MINING, 1, 800, 800);
    unsigned collected = 0, mined = 0, corpseOre = 0;
    for (uint32 attempt = 0; attempt < 30 && !player.WorldQuestCompleted(route.Quest); ++attempt)
    {
        auto& creature = PlacedMiningCreature(map, route, route.First + attempt % (route.Last - route.First + 1));
        MoveTo(map, player, creature);
        Require(player.InSamePhase(&creature), "The eligible miner cannot see the creature");
        if (!creature.IsAlive())
            creature.Respawn(true);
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
            Require(player.CastSpell(&creature, CorpseMining, false) == SPELL_CAST_OK, "The actual corpse-mining spell does not start");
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
    bool const shards = sConfigMgr->GetBoolDefault("LegionMining.Shards", false);
    bool const shardBaseline = sConfigMgr->GetBoolDefault("LegionMining.ShardBaseline", false);
    if (shards)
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
    std::span<CreatureRoute const> routes = rumblers ? std::span<CreatureRoute const>(Rumblers) : std::span<CreatureRoute const>(Basilisks);
    LoadMiningCreatures(baseline, rumblers, sConfigMgr->GetStringDefault("LegionMining.Migration", ""));
    for (auto const& route : routes)
    {
        auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
        auto const* task = sQuestV2CliTaskStore.LookupEntry(route.Quest);
        auto const* condition = task ? sPlayerConditionStore.LookupEntry(task->ConditionID) : nullptr;
        Require(quest && quest->GetObjectives().size() == 1 && condition && condition->PrevQuestID[0] == Unlock &&
            task->FiltMinSkillID == SKILL_MINING && task->FiltMinSkillValue == 75, "The native mining quest changed");
        auto const& objective = quest->GetObjectives().front();
        auto const* rotation = (sQuestDataStore->*Access(MiningUpdateTag{}))(route.Quest, quest->QuestInfoID, route.Variable);
        auto count = WorldDatabase.PQuery("SELECT COUNT(*) FROM creature WHERE map=1220 AND id=%u AND areaId=%u", route.Creature, route.Area);
        Require(bool(count), "Cannot read the count of wild mining creatures");
        if (baseline)
        {
            Require(!rotation && !count->Fetch()[0].GetUInt64() && objective.ObjectID == int32(route.Item) && objective.Amount == (rumblers ? 8 : 40),
                "The old item amount, absent rotation and missing placements did not reproduce");
            std::cout << "EXPECTED COUNTERFACTUAL: unfinished mining world quest " << route.Quest << '\n';
            continue;
        }
        Require(rotation && rotation->Timer == 43200 && rotation->AreaIDs == std::vector<uint32>{route.Area} &&
            objective.ObjectID == int32(route.Item) && objective.Amount == int32(route.Amount) &&
            count->Fetch()[0].GetUInt64() == route.Last - route.First + 1, "The actual creature objective or placements did not load");
        Require((sQuestDataStore->*Access(MiningGenerateTag{}))(rotation, rotation->worldQuest), "Mining rotation did not start");
    }
    if (baseline)
        return;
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
            CheckCreatureRoute(routes[i], rumblers ? 0 : routes[1 - i].Quest, race, tapBaseline);
            if (tapBaseline)
                return;
        }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMiningCreatures, false); }

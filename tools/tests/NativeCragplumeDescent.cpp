#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "MiscPackets.h"
#include "MovementPackets.h"
#include "MoveSpline.h"
#include "ScenePackets.h"
#include "SpellPackets.h"
#include "Vehicle.h"
#include <fstream>

void AddSC_cragplume_cauldron();
void AddSC_cragplume_descent();

namespace
{
constexpr uint32 MapId = 1116, GiantCauldron = 34337, Descent = 34338;
constexpr uint32 Thisalee = 78251, Earthwarden = 78257, Heart = 78296, HeartItem = 110295;
constexpr uint64 ThisaleeSpawn = 19616926, BossSpawn = 19616950, HeartSpawn = 19616951;
constexpr uint32 Investigated = 78294, Escaped = 78295, Guide = 78335, Crow = 78338;
constexpr uint32 SceneSpell = 158199, SceneId = 583, Blast = 157974;
Position const Chamber{6659.56f, 770.46f, 168.36f, 0.f};
Position const SceneStart{6609.328f, 766.231f, 178.22f, 0.f};
Position const SteamJet{6605.11f, 733.056f, 175.464f, 0.f};
Position const Air{6612.101f, 731.307f, 280.870f, 0.f};
Position const Landing{6533.81f, 637.851f, 240.896f, 0.f};

struct ExpeditionPlayer : LootPlayer
{
    using LootPlayer::LootPlayer;
    uint32 SceneInstance() const
    {
        for (auto const& [instance, scene] : m_sceneInstanceID)
            if (scene == SceneId)
                return instance;
        return 0;
    }
};

void ApplySql(char const* name)
{
    auto const* path = std::getenv(name);
    Require(path, "The original Cragplume update path is required");
    std::ifstream source(path);
    Require(bool(source), "The Cragplume update could not be opened");
    for (std::string statement; std::getline(source, statement, ';');)
        if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadDescent(bool baseline)
{
    for (auto statement : {
        "SET SESSION TRANSACTION READ WRITE",
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=19616926 "
            "OR (id IN(78257,78296) AND guid NOT IN(19616950,19616951))",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(34337,34338)",
        "CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID BETWEEN 34337 AND 34340",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=34338",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=34338",
        "CREATE TEMPORARY TABLE areatrigger_scripts SELECT * FROM legion_world.areatrigger_scripts WHERE entry=170 "
            "OR (entry IN(9928,9936,9937,9938,9939) AND ScriptName<>'at_cragplume_descent')",
        "ALTER TABLE areatrigger_scripts ADD PRIMARY KEY(entry)",
        "CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=78296",
        "UPDATE npc_spellclick_spells SET cast_flags=0 WHERE npc_entry=78296 AND spell_id=158042 AND cast_flags=1",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(158042,160414) "
            "AND ScriptName NOT IN('spell_cragplume_collect_heart','spell_cragplume_seismic_shockwave')",
        "CREATE TEMPORARY TABLE spell_loot_template SELECT * FROM legion_world.spell_loot_template WHERE Entry=158042 AND Item<>110295",
        "CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=78257",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 "
            "AND SourceGroup=78296 AND SourceEntry=158042"})
        WorldDatabase.DirectExecute(statement);
    ApplySql("LEGION_CRAGPLUME_CAULDRON_UPDATE");
    if (!baseline)
    {
        ApplySql("LEGION_CRAGPLUME_DESCENT_UPDATE");
        ApplySql("LEGION_CRAGPLUME_DESCENT_UPDATE");
        auto receipts = WorldDatabase.Query("SELECT (SELECT COUNT(*) FROM creature WHERE guid IN(19616950,19616951)),"
            "(SELECT COUNT(*) FROM areatrigger_scripts WHERE ScriptName='at_cragplume_descent'),"
            "(SELECT COUNT(*) FROM spell_loot_template WHERE Entry=158042 AND Item=110295),"
            "(SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=78296)");
        Require(receipts && receipts->Fetch()[0].GetUInt32() == 2 && receipts->Fetch()[1].GetUInt32() == 5 &&
            receipts->Fetch()[2].GetUInt32() == 1 && receipts->Fetch()[3].GetUInt32() == 4, "The migration did not replay identically");
    }

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34337,34338)");
    LoadBarrensQuests(sql.c_str(), 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_cragplume_cauldron();
    if (!baseline)
        AddSC_cragplume_descent();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellScene();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    if (!baseline)
    {
        LootIdSet lootIds;
        LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
        LootTemplates_Spell.LoadAndCollectLootIds(lootIds);
        Require(LootTemplates_Spell.HaveLootFor(158042), "The original Heart loot spell is missing its item");
        sConditionMgr->LoadConditions();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616952);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660599000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {MapId, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& ActorAt(Map& map, uint32 entry, uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->mapid == map.GetId() && placement->id == entry, "A genuine Descent spawn is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The true Descent actor did not load");
    return *actor;
}

void Trigger(Player& player, uint32 id)
{
    WorldPackets::Misc::AreaTrigger packet{WorldPacket(CMSG_AREA_TRIGGER)};
    packet.AreaTriggerID = id;
    packet.Entered = true;
    player.GetSession()->HandleAreaTrigger(packet);
}

void UseHeart(LootPlayer& player, Creature const& heart)
{
    player.RemoveSpellCooldown(158042);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(158042));
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = heart.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Tick(player, 2000);
}

void TickRoute(LootPlayer& player, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        sScriptMgr->OnUpdate(&player, 100);
        for (auto entry : {Guide, Crow})
            for (auto guid : GuidList(*player.GetSummonList(entry)))
                if (auto* actor = map.GetCreature(guid))
                    actor->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void PrepareExpedition(LootPlayer& player, uint8 race)
{
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetMaxHealth(1000000);
    player.SetHealth(1000000);
    player.SetClientControl(&player, true);
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
}

void CheckCombatVent(LootPlayer& player, Creature& boss)
{
    Position const vent{6629.846f, 793.514f, 159.770f, 0.f};
    Position const shelf{vent.GetPositionX(), vent.GetPositionY(), vent.GetPositionZ() + 30.f, 0.f};
    Move(player, boss.GetNearPosition(1.f, 0.f));
    boss.AI()->AttackStart(&player);
    boss.SetInCombatWith(&player);
    Move(player, shelf);
    boss.AI()->UpdateAI(250);
    Require(!player.HasAura(157971), "A different cave floor activated a combat vent");
    Move(player, vent);
    boss.AI()->UpdateAI(250);
    Tick(player, 100);
    Require(player.HasAura(157971) && player.HasAura(160431), "The original vent did not deliver Steam Blast and the fall aura");
    auto const ground = boss.GetNearPosition(3.f, 0.f);
    Move(player, ground);
    player.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
    auto const health = player.GetHealth();
    boss.CastSpell(&boss, 160414, true);
    Tick(player, 100);
    Require(player.GetHealth() < health, "Standing on the vent must still take a grounded shockwave");
    player.SetHealth(health);
    Move(player, ground.GetPositionWithOffset({0.f, 0.f, 7.f}));
    player.AddUnitMovementFlag(MOVEMENTFLAG_FALLING);
    boss.CastSpell(&boss, 160414, true);
    Tick(player, 100);
    Require(player.GetHealth() == health, "A real upward steam blast did not evade the ground shockwave");
    player.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING);
    player.CombatStop(true);
    boss.CombatStop(true);
    player.RemoveAurasDueToSpell(157971);
    player.RemoveAurasDueToSpell(160431);
}

void TakeCrow(ExpeditionPlayer& player, bool skip)
{
    Move(player, SceneStart);
    Trigger(player, 9938);
    Require(player.HasSceneStatus(SceneId, SCENE_LAUNCH) && !player.HasSceneStatus(SceneId, SCENE_COMPLETE) &&
        player.HasAura(SceneSpell) && player.SceneInstance(), "The original Belcher Cauldron scene was not published");
    Move(player, SteamJet);
    TickRoute(player, 500);
    Require(!player.HasAura(Blast), "The escape jet started before the scene ended");
    WorldPackets::Scene::SceneInstance playback{WorldPacket(skip ? CMSG_SCENE_PLAYBACK_CANCELED : CMSG_SCENE_PLAYBACK_COMPLETE)};
    playback.SceneInstanceID = player.SceneInstance();
    if (skip)
        player.GetSession()->HandleScenePlaybackCanceled(playback);
    else
        player.GetSession()->HandleScenePlaybackComplete(playback);
    TickRoute(player, 500);
    Require(player.HasAura(Blast) && !player.GetQuestObjectiveData(Descent, Escaped),
        "The real scene termination must enable the jet but cannot grant escape credit");
    Move(player, Air);
    player.AddUnitMovementFlag(MOVEMENTFLAG_FALLING);
    Trigger(player, 9939);
    player.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING);
    TickRoute(player, 600);
    auto* crow = player.GetVehicleCreatureBase();
    Require(crow && crow->GetEntry() == Crow && crow->HasQuestObjectScope() &&
        crow->GetVehicleKit()->GetPassenger(0) == &player && !crow->movespline->Finalized() &&
        !player.GetQuestObjectiveData(Descent, Escaped), "The actual airborne receipt did not board the scoped crow");
}

void CheckRoute(uint8 race, bool baseline)
{
    Map map(MapId, Descent + race, 0, DIFFICULTY_NONE);
    auto& thisalee = ActorAt(map, Thisalee, ThisaleeSpawn);
    Group party;
    ExpeditionPlayer player(KeepSession(map, "Cragplume expedition"), map, Descent * 100 + race, thisalee.GetPosition());
    PrepareExpedition(player, race);
    Accept(player, thisalee, Descent);
    Require(!player.IsActiveQuest(Descent), "Thisalee admitted a player before the original prerequisite");
    player.SetRewardedQuest(GiantCauldron);
    Accept(player, thisalee, Descent);
    Require(player.IsActiveQuest(Descent) && !player.GetQuestObjectiveData(Descent, Investigated),
        "The original quest must start without investigation credit");
    Trigger(player, 9928);
    Require(!player.GetQuestObjectiveData(Descent, Investigated), "A distant trigger must be denied");
    Move(player, Chamber);
    Trigger(player, 9928);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(Descent, Investigated) && !sObjectMgr->GetCreatureData(BossSpawn) &&
            !sObjectMgr->GetCreatureData(HeartSpawn), "The old snapshot must lack the investigation and both original actors");
        std::cout << "EXPECTED COUNTERFACTUAL 34338 missing lower-cave investigation, Earthwarden and Heart, race=" << unsigned(race) << '\n';
        return;
    }
    Trigger(player, 9928);
    Require(player.GetQuestObjectiveData(Descent, Investigated) == 1 && player.GetSummonList(Guide)->size() == 1,
        "The real cave investigation must credit and create exactly one original guide");

    auto& boss = ActorAt(map, Earthwarden, BossSpawn);
    auto& heart = ActorAt(map, Heart, HeartSpawn);
    LootPlayer partner(KeepSession(map, "Cragplume group member"), map, Descent * 200 + race, thisalee.GetPosition());
    LootPlayer visitor(KeepSession(map, "Cragplume unaccepted group member"), map, Descent * 300 + race, thisalee.GetPosition());
    if (race == RACE_ORC)
    {
        party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Descent, 0);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        for (auto* member : std::initializer_list<LootPlayer*>{&player, &partner, &visitor})
        {
            if (member != &player)
                PrepareExpedition(*member, race);
            member->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
        partner.SetRewardedQuest(GiantCauldron);
        Accept(partner, thisalee, Descent);
        Move(partner, Chamber);
        Trigger(partner, 9928);
        Move(partner, boss.GetNearPosition(2.f, 0.f));
        Move(visitor, boss.GetNearPosition(3.f, 0.f));
    }
    Move(player, heart.GetNearPosition(1.f, 0.f));
    UseHeart(player, heart);
    Require(!player.HasItemCount(HeartItem), "The Heart was collectible before the Earthwarden's death");
    if (race == RACE_HUMAN)
        CheckCombatVent(player, boss);
    Move(player, boss.GetNearPosition(1.f, 0.f));
    boss.LowerPlayerDamageReq(uint32(boss.GetMaxHealth()));
    boss.SetLootRecipient(&player);
    if (race == RACE_ORC)
    {
        LootPet pet(player, map);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(&boss, false);
    }
    else
        player.Kill(&boss, false);
    Tick(player, 100);
    Require(boss.isDead(false) && player.GetQuestObjectiveData(Descent, Earthwarden) == 1 &&
        !player.HasItemCount(HeartItem), "Real player or pet death must credit only the Earthwarden");
    if (race == RACE_ORC)
    {
        Tick(partner, 100);
        Tick(visitor, 100);
        Require(partner.GetQuestObjectiveData(Descent, Earthwarden) == 1 && !partner.HasItemCount(HeartItem) &&
            !visitor.GetQuestObjectiveData(Descent, Earthwarden), "The pet kill must preserve native eligible group credit only");
        Move(partner, heart.GetNearPosition(1.f, 0.f));
        UseHeart(partner, heart);
        Require(partner.GetItemCount(HeartItem) == 1, "The eligible member could not collect their own Heart");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = partner.FindQuestSlot(Descent);
        partner.GetSession()->HandleQuestLogRemoveQuest(abandon);
        TickRoute(partner, 500);
        Require(!partner.IsActiveQuest(Descent) && !partner.HasItemCount(HeartItem) && partner.GetSummonList(Guide)->empty(),
            "Abandonment left the old attempt's Heart or guide behind");
    }

    Move(player, heart.GetNearPosition(1.f, 0.f));
    FillCoinBags(player);
    UseHeart(player, heart);
    Require(!player.HasItemCount(HeartItem) && !player.GetQuestObjectiveData(Descent, Escaped),
        "A failed insertion pre-credited the Heart or escape");
    player.DestroyItemCount(25, player.GetItemCount(25), true);
    UseHeart(player, heart);
    UseHeart(player, heart);
    Require(player.GetItemCount(HeartItem) == 1 && player.GetQuestObjectiveData(Descent, HeartItem) == 1,
        "The original Heart must be placed in the owner's bag exactly once");

    Move(player, Air);
    Trigger(player, 9939);
    Require(!player.GetVehicle() && !player.GetQuestObjectiveData(Descent, Escaped),
        "Entering the shaft without the jet must not board the crow");
    TakeCrow(player, false);
    if (race == RACE_ORC)
    {
        sScriptMgr->OnPlayerBeforeLogout(&player);
        Require(!player.GetVehicle() && player.IsBeingTeleportedFar() &&
            player.GetTeleportDest().GetExactDist(&SceneStart) < 4.f && player.HasItemCount(HeartItem) &&
            !player.GetQuestObjectiveData(Descent, Escaped), "Logout must keep the Heart and save a safe retry point");
        Position const retry = player.GetTeleportDest();
        player.SetSemaphoreTeleportFar(false);
        player.StopMoving();
        player.RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
        player.CancelQuestObjects(Descent);
        Move(player, retry);
        TickRoute(player, 500);
        TakeCrow(player, true);
    }
    for (unsigned seconds = 0; seconds < 30 && player.GetVehicle(); seconds += 3)
    {
        TickRoute(player, 3000);
        if (auto* moving = player.GetVehicleCreatureBase())
            std::cout << "SITE crow x=" << moving->GetPositionX() << " y=" << moving->GetPositionY() << " z="
                      << moving->GetPositionZ() << " node=" << moving->movespline->currentPathIdx() << '\n';
    }
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    TickRoute(player, 500);
    std::cout << "SITE landing " << player.GetPositionX() << '/' << player.GetPositionY() << '/' << player.GetPositionZ()
              << ", status=" << unsigned(player.GetQuestStatus(Descent)) << ", credit=" << player.GetQuestObjectiveData(Descent, Escaped) << '\n';
    Require(!player.GetVehicle() && player.GetExactDist(&Landing) < 4.f &&
        player.GetQuestStatus(Descent) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Descent, Escaped) == 1,
        "Ending the true crow flight did not land and credit once");
    Move(player, thisalee.GetPosition());
    Reward(player, thisalee, Descent);
    Require(player.GetQuestRewardStatus(Descent) && !player.HasItemCount(HeartItem), "Thisalee did not take the real Heart at the native reward");
    TickRoute(player, 500);
    Require(player.GetSummonList(Guide)->empty() && player.GetSummonList(Crow)->empty(), "Private actors survived the real reward");
    player.GetSession()->SetPlayer(nullptr);
    partner.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS 34338 cave, " << (race == RACE_ORC ? "pet" : "player")
              << " kill, full bags and retry, native Heart, scene, jet, ride, landing and reward, race=" << unsigned(race) << '\n';
}

void CheckDescent()
{
    bool const baseline = std::getenv("LEGION_CRAGPLUME_DESCENT_BASELINE") != nullptr;
    LoadDescent(baseline);
    CheckRoute(RACE_HUMAN, baseline);
    CheckRoute(RACE_ORC, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDescent, false); }

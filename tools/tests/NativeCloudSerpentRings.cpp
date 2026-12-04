#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ArboretumSerpent.h"
#include "AreaTrigger.h"
#include "AreaTriggerData.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <filesystem>

void AddSC_the_jade_forest();

struct LoadRingObjectiveRows
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadRingObjectiveRows);
};
template struct FixtureAccess<LoadRingObjectiveRows, &Player::_LoadQuestStatusObjectives>;

struct SaveRingQuestRows
{
    using Type = void (Player::*)(CharacterDatabaseTransaction&);
    friend Type Access(SaveRingQuestRows);
};
template struct FixtureAccess<SaveRingQuestRows, &Player::_SaveQuestStatus>;

namespace
{
constexpr uint32 MapId = 870, Growing = 30143, Rings = 30144, Speed = 30145, Windblade = 58420;
constexpr uint32 RingActor = 58423, RingCredit = 58426, RingField = 110669, FleetWinds = 110668;
constexpr uint64 WindbladeSpawn = 226405;
constexpr std::array<uint32, 3> Deliveries{30139, 30140, 30141};

void LoadRingTraining()
{
    LoadBarrensQuests(
#include "NativeCloudSerpentRings.inc"
        , 7);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN "
        "(226405,226378,226775,226777,226780,227357,224526,227360,227065,227048)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30144,30145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(30144,30145)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(58441,58442,58443)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_scripts AS SELECT * FROM legion_world.areatrigger_scripts WHERE entry=61");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template AS SELECT * FROM legion_world.areatrigger_template WHERE entry=134");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_data AS SELECT * FROM legion_world.areatrigger_data WHERE entry=134 OR customEntry=61");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_actions AS SELECT * FROM legion_world.areatrigger_actions WHERE entry=134 OR customEntry=61");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template_circle AS SELECT * FROM legion_world.areatrigger_template_circle WHERE entry=134");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE areatrigger_template_sequence AS SELECT * FROM legion_world.areatrigger_template_sequence WHERE entry=134");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_the_jade_forest();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadNPCSpellClickSpells();
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 401000);
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 10000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature& Trainer(Map& map)
{
    auto spawn = sObjectMgr->GetCreatureData(WindbladeSpawn);
    Require(spawn && spawn->mapid == map.GetId() && spawn->id == Windblade, "The original Windblade placement is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Windblade, WindbladeSpawn));
    Require(actor && actor->IsAlive(), "The original training instructor failed world admission");
    return *actor;
}

void Walk(Player& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void ClickMount(LootPlayer& player, Creature const& mount)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = mount.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Tick(player, 300);
}

void Fly(Player& player, Creature& mount, Position const& site, bool flying = true)
{
    Require(player.GetUnitBeingMoved() == &mount, "The server did not assign the owned mount as the active mover");
    WorldPackets::Movement::ClientPlayerMovement move{WorldPacket(CMSG_MOVE_HEARTBEAT)};
    move.movementInfo.Guid = mount.GetGUID();
    move.movementInfo.Pos = site;
    move.movementInfo.ClientMoveTime = getMSTime();
    move.movementInfo.MoveTime = GameTime::GetGameTimeMS();
    move.movementInfo.SetMovementFlags(flying ? MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING : MOVEMENTFLAG_CAN_FLY);
    player.GetSession()->HandleMovementOpcodes(move);
    player.GetMap()->MoveAllCreaturesInMoveList();
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    if (mount.GetExactDist(site) >= 1.0f)
        std::cout << "Flight movement: target error=" << mount.GetExactDist(site)
            << ", received position error=" << mount.m_movementInfo.Pos.GetExactDist(&site)
            << ", active=" << mount.isActiveObject() << ", same seat=" << (player.GetVehicleBase() == &mount) << '\n';
    Require(mount.GetExactDist(site) < 1.0f, "The assigned mover did not accept the vehicle's normal position packet");
}

void TickUntilLanded(Creature& mount, LootPlayer& player)
{
    for (uint8 tick = 0; tick < 100 && !mount.HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK); ++tick)
    {
        mount.Update(100);
        Tick(player, 100);
    }
    Require(mount.HasFlag64(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) &&
        !mount.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE), "The original training landing never opened its seat");
}

void CheckSavedCrossing(Player& player)
{
    auto path = sConfigMgr->GetStringDefault("NativeCloudSerpentRings.CharacterFixturePath", "");
    if (path.empty())
        return;
    auto identity = CharacterDatabase.Query("SELECT DATABASE(), @@datadir");
    Require(identity && identity->Fetch()[0].GetString() == "fixture_char" &&
        std::filesystem::equivalent(identity->Fetch()[1].GetString(), path), "Ring checkpoint needs the disposable character database");

    auto status = player.getQuestStatus(Rings);
    uint32 const visited = status->SavedScriptData;
    Require(visited && !(visited & (visited - 1)), "One completed crossing must record exactly one segment");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    auto transaction = CharacterDatabase.BeginTransaction();
    (player.*Access(SaveRingQuestRows{}))(transaction);
    CharacterDatabase.CommitTransaction(transaction);

    auto statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_QUESTSTATUS_OBJECTIVES);
    statement->setUInt32(0, player.GetSession()->GetAccountId());
    statement->setUInt64(1, player.GetGUIDLow());
    PreparedQueryResult rows;
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult result)
    {
        rows = std::move(result);
    });
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "Timed out loading the real ring checkpoint rows");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    Require(bool(rows), "The native save did not persist the ring objectives");
    auto quest = sQuestDataStore->GetQuestTemplate(Rings);
    player.SetQuestObjectiveData(quest, &quest->GetObjectives().front(), 0, true);
    status->SavedScriptData = 0;
    (player.*Access(LoadRingObjectiveRows{}))(std::move(rows));
    Require(status->SavedScriptData == visited && player.GetQuestObjectiveData(Rings, RingCredit) == 1,
        "The native objective loader did not restore both the ring identity and count");
    std::cout << "PASS ring identity and count through native character save and load\n";
}

std::vector<std::pair<Position, ObjectGuid>> Course(Player& rider, Player const& observer)
{
    std::vector<std::pair<Position, ObjectGuid>> fields;
    auto map = rider.GetMap();
    for (auto const& guid : *rider.GetSummonList(RingActor))
    {
        auto ring = map->GetCreature(guid);
        Require(ring && ring->HasQuestObjectScope() && !ring->CanTargetQuestObject(&observer), "A ring lacked its private actor");
        auto field = ring->GetAreaObject(RingField);
        Require(field && field->GetCaster() == ring && field->HasQuestObjectScope() && !field->CanTargetQuestObject(&observer),
            "A native ring actor did not publish its private 110669 field");
        auto const site = field->GetPosition();
        float const ground = map->GetHeight(site.GetPositionX(), site.GetPositionY(), site.GetPositionZ() + 2.0f, true, 250.0f);
        Require(ground < site.GetPositionZ() - 3.0f, "A ring center occupies terrain instead of the air route");
        fields.emplace_back(site, field->GetGUID());
    }
    std::sort(fields.begin(), fields.end(), [](auto const& left, auto const& right)
    {
        return left.first.GetPositionX() < right.first.GetPositionX();
    });
    return fields;
}

void CheckRingTraining()
{
    LoadRingTraining();
    auto color = sConfigMgr->GetIntDefault("NativeCloudSerpentRings.Color", 0);
    Require(color >= 0 && color < int32(Deliveries.size()), "Unknown fixture serpent color");
    uint32 const mountEntry = 58441 + color;
    bool const baseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentRings.Baseline", false);
    Map map(MapId, 614, 0, DIFFICULTY_NONE);
    auto& trainer = Trainer(map);
    LootPlayer player(KeepSession(map, "Ring Round-Up rider"), map, 8521, trainer.GetPosition());
    LootPlayer visitor(KeepSession(map, "Ring Round-Up second rider"), map, 8522, trainer.GetPosition());
    for (auto participant : {&player, &visitor})
    {
        PrepareVisitor(*participant, RACE_HUMAN);
        participant->SetLevel(90);
        auto& history = const_cast<RewardedQuestSet&>(participant->getRewardedQuests());
        history.insert(Deliveries[color]);
        history.insert(Growing);
        Accept(*participant, trainer, Rings);
        Require(participant->GetQuestStatus(Rings) == QUEST_STATUS_INCOMPLETE, "Windblade did not offer the native flight training");
    }

    auto mount = Owned(player, mountEntry);
    if (baseline)
    {
        Require(!mount, "The original Windblade unexpectedly supplied this stage's training serpent");
        std::cout << "EXPECTED COUNTERFACTUAL: accepting Ring Round-Up does not start its native vehicle lesson\n";
        return;
    }
    auto otherMount = Owned(visitor, mountEntry);
    Require(mount && otherMount && mount != otherMount && mount->GetVehicleKit() &&
        mount->GetVehicleKit()->GetVehicleInfo()->ID == 1998 && !mount->CanTargetQuestObject(&visitor),
        "Each participant did not receive its own original color and seat");
    TickUntilLanded(*mount, player);
    TickUntilLanded(*otherMount, visitor);
    Walk(player, mount->GetPosition());
    Walk(visitor, mount->GetPosition());
    ClickMount(visitor, *mount);
    Require(!visitor.GetVehicle(), "The other rider's packet boarded a private serpent");
    ClickMount(player, *mount);
    Require(player.GetVehicleBase() == mount && mount->GetVehicleKit()->GetPassenger(0) == &player && player.HasAura(110699),
        "The original 105080 spell click did not board the real training seat");

    auto fields = Course(player, visitor);
    Require(fields.size() == 8, "The native original-format rings did not publish at the eight course segments");

    Walk(visitor, otherMount->GetPosition());
    ClickMount(visitor, *otherMount);
    auto otherFields = Course(visitor, player);
    Require(otherFields.size() == 8 && otherFields.front().second != fields.front().second, "Two riders shared a training field");
    ObjectGuid const abandoned = otherMount->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = visitor.FindQuestSlot(Rings);
    visitor.GetSession()->HandleQuestLogRemoveQuest(abandon);
    map.RemoveAllObjectsInRemoveList();
    Require(!visitor.GetVehicle() && !visitor.HasAura(110699) && !map.GetCreature(abandoned) &&
        !map.GetAreaTrigger(otherFields.front().second) && map.GetAreaTrigger(fields.front().second),
        "Discarding one accepted lesson left its rider or field active, or removed the other lesson");
    Walk(visitor, trainer.GetPosition());
    Accept(visitor, trainer, Rings);
    auto replacement = Owned(visitor, mountEntry);
    Require(replacement && replacement->GetGUID() != abandoned && !visitor.GetQuestObjectiveData(Rings, RingCredit),
        "Windblade did not create an independent attempt after abandonment");

    Fly(player, *mount, fields.front().first, false);
    auto first = map.GetAreaTrigger(fields.front().second);
    Require(first && !mount->IsFlying(), "The non-flying movement counterfactual is invalid");
    first->Update(100);
    Require(!player.GetQuestObjectiveData(Rings, RingCredit), "An unflown ring awarded credit");
    auto const nearFirst = fields.front().first.GetPositionWithOffset({0.0f, 20.0f, 0.0f, 0.0f});
    Fly(player, *mount, nearFirst);
    first->Update(100);
    Require(!player.GetQuestObjectiveData(Rings, RingCredit), "A vehicle outside a ring awarded credit");

    auto const firstSite = fields.front().first;
    Fly(player, *mount, firstSite);
    first->Update(100);
    map.RemoveAllObjectsInRemoveList();
    Require(player.GetQuestObjectiveData(Rings, RingCredit) == 1 && mount->HasAura(FleetWinds), "A genuine crossing did not award native credit and Fleet Winds");
    CheckSavedCrossing(player);

    player.ExitVehicle();
    map.RemoveAllObjectsInRemoveList();
    Require(!player.GetVehicle() && !player.HasAura(110699) && player.GetSummonList(RingActor)->empty(), "Dismount left the private course or riding aura active");
    Walk(player, mount->GetPosition());
    ClickMount(player, *mount);
    fields = Course(player, visitor);
    Require(fields.size() == 7 && fields.front().first.GetExactDist(&firstSite) > 10.0f,
        "Reboarding published a ring already crossed during this attempt");

    for (size_t index = 0; index < 5; ++index)
    {
        auto const& [site, guid] = fields[index];
        Fly(player, *mount, site);
        auto field = map.GetAreaTrigger(guid);
        Require(field && mount->IsFlying(), "The moved flying serpent lost the native ring field");
        field->Update(100);
        map.RemoveAllObjectsInRemoveList();
        Require(player.GetQuestObjectiveData(Rings, RingCredit) == int32(index + 2) &&
            !visitor.GetQuestObjectiveData(Rings, RingCredit), "Ring credit was duplicated, missed a crossing or reached another player");
    }
    Require(player.GetQuestStatus(Rings) == QUEST_STATUS_COMPLETE && mount->HasAura(FleetWinds),
        "Six genuine crossings did not complete the lesson with native Fleet Winds");
    player.ExitVehicle();
    Walk(player, trainer.GetPosition());
    Reward(player, trainer, Rings);
    Accept(player, trainer, Speed);
    Require(!player.GetVehicle() && !player.HasAura(110699) &&
        player.GetQuestRewardStatus(Rings) && player.GetQuestStatus(Speed) == QUEST_STATUS_INCOMPLETE,
        "Dismount, Windblade reward or next original training offer failed");
    std::cout << "PASS original colored seat and active mover, six distinct native air crossings, Fleet Winds and the next training offer\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRingTraining);
}

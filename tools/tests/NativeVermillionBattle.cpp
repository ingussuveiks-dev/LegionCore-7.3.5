#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ConditionMgr.h"
#include "ItemEnchantmentMgr.h"
#include "MovementPackets.h"
#include "MoveSpline.h"
#include "ScriptsData.h"
#include "VermillionBattle.h"
#include <fstream>

void AddSC_vermillion_battle();

namespace
{
using namespace VermillionBattle;
constexpr uint32 Prerequisite = 28754, Next = 28171, CalenStart = 49810, CalenReturn = 47605;
constexpr uint32 Fireblast = 92915, FinishingStrike = 92918;
Position const SceneExit{-4146.0f,-3600.69f,214.271f};
std::string UpdateFile;

class VanguardVisitor : public LootPlayer
{
public:
    using LootPlayer::LootPlayer;
    ~VanguardVisitor()
    {
        sScriptMgr->OnPlayerBeforeLogout(this);
        CancelQuestObjects(QuestId);
        GetMap()->RemoveAllObjectsInRemoveList();
    }
};

class VanguardParty : public Group
{
public:
    VanguardParty(Player& driver, Player& partner) : _members{&driver, &partner}
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(QuestId, 0);
        for (auto* member : _members)
        {
            MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            member->SetGroup(this, 0);
        }
    }

    ~VanguardParty()
    {
        for (auto* member : _members)
            member->SetGroup(nullptr);
    }

private:
    std::array<Player*, 2> _members;
};

class VanguardPet : public LootPet
{
public:
    VanguardPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=0 AND (guid IN(153269,154321,118741,118742,118744,118745) OR guid BETWEEN 14622210 AND 14622228)");
    WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_movement SELECT * FROM legion_world.creature_template_movement WHERE CreatureId IN(49873,49914)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_template_movement ADD PRIMARY KEY(CreatureId)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=49910");
    WorldDatabase.DirectExecute("ALTER TABLE npc_spellclick_spells ADD PRIMARY KEY(npc_entry,spell_id)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(92932,92918)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=93065");
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(id)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=49910");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28754,28758,28171)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(28754,28758,28171)");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Vermillion Vanguard migration");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The probe did not consume the full staged migration");
    auto placement = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE map=0 AND id=49873");
    Require(placement && placement->Fetch()[0].GetUInt32() == 19, "The nineteen distinct enemy placements did not load");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(28754,28758,28171)");
    LoadBarrensQuests(sql.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, LastEnemySpawn + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    sScriptDataStore->LoadSpellScriptNames();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_vermillion_battle();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "Required Twilight Highlands actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
    Require(actor, "Required Twilight Highlands actor did not publish");
    return *actor;
}

void RefreshZone(Player& player)
{
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void Click(Player& player, Creature const& source)
{
    player.RemoveSpellCooldown(SummonVanguard);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SummonVanguard));
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = source.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void AdvanceFlight(Player& player, Map& map, uint32 milliseconds)
{
    for (uint32 elapsed = 0; elapsed < milliseconds; elapsed += 100)
    {
        player.Unit::Update(100);
        for (auto entry : {Vanguard, 51038u, 51148u, 51159u, 51171u, 51172u, 51173u})
        {
            auto const actors = *player.GetSummonList(entry);
            for (auto const& guid : actors)
                if (auto* actor = map.GetCreature(guid))
                    actor->Update(100);
        }
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
            RefreshZone(player);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void AimAt(Map& map, Creature& ride, Creature& target)
{
    Position source = target.GetNearPosition(12.0f, 0.0f);
    source.m_positionZ = target.GetPositionZ();
    map.LoadGrid(source.GetPositionX(), source.GetPositionY());
    map.CreatureRelocation(&ride, source.GetPositionX(), source.GetPositionY(), source.GetPositionZ(), source.GetAngle(target.GetPositionX(), target.GetPositionY()));
    map.MoveAllCreaturesInMoveList();
}

void Fire(Player& player, Creature& ride, Creature& victim, uint32 spell)
{
    auto* info = sSpellMgr->GetSpellInfo(spell);
    ride.RemoveCreatureSpellCooldown(spell);
    ride.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    WorldPackets::Spells::CastSpell shot{WorldPacket(CMSG_CAST_SPELL)};
    shot.Cast.SpellID = spell;
    shot.Cast.Target.Flags = TARGET_FLAG_UNIT;
    shot.Cast.Target.Unit = victim.GetGUID();
    player.GetSession()->HandleCastSpellOpcode(shot);
}

void CheckRoute(Map& map, uint8 race, unsigned firstEnemy)
{
    auto& calen = Actor(map, CalenStart, 153269);
    auto& drake = Actor(map, BoardingDrake, 118741);
    auto& receiver = Actor(map, CalenReturn, 154321);
    VanguardVisitor player(KeepSession(map, "Vermillion Vanguard"), map, 2875800 + race, calen.GetNearPosition(1.0f,0.0f));
    PrepareVisitor(player, race);
    player.SetLevel(85);
    Accept(player, calen, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Calen admitted the ride before its prerequisite");
    Move(player, drake.GetNearPosition(1.0f,0.0f));
    RefreshZone(player);
    Click(player, drake);
    AdvanceFlight(player, map, 800);
    Require(!RideOf(player), "A player without the quest boarded a combat vehicle");

    Move(player, calen.GetNearPosition(1.0f,0.0f));
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Prerequisite);
    Accept(player, calen, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Calen did not offer the native quest");
    auto const start = drake.GetNearPosition(1.0f,0.0f);
    Move(player, start);
    RefreshZone(player);
    Click(player, drake);
    AdvanceFlight(player, map, 1500);
    auto* ride = RideOf(player);
    std::cout << "SITE board " << uint32(race) << " mounted=" << bool(ride) << " candidates=" << player.GetSummonList(Vanguard)->size()
        << " mover=" << (player.GetUnitBeingMoved() ? player.GetUnitBeingMoved()->GetEntry() : 0) << '\n';
    Require(ride && player.GetUnitBeingMoved() == ride && ride->CanFly() && ride->m_templateSpells[0] == Fireblast,
        "The original click did not board the original controllable flying vehicle");
    player.ExitVehicle();
    AdvanceFlight(player, map, 1500);
    Require(!RideOf(player) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, Shadowdrake),
        "Early dismount granted combat credit or left the old vehicle active");

    Move(player, start);
    RefreshZone(player);
    Click(player, drake);
    AdvanceFlight(player, map, 1500);
    ride = RideOf(player);
    std::cout << "SITE retry " << uint32(race) << " mounted=" << bool(ride) << " candidates=" << player.GetSummonList(Vanguard)->size()
        << " mover=" << (player.GetUnitBeingMoved() ? player.GetUnitBeingMoved()->GetEntry() : 0)
        << " distance=" << drake.GetExactDist(player) << " pending=" << player.HasPendingTeleport() << '\n';
    Require(ride, "The active quest could not board a replacement Vanguard after dismount");
    std::unique_ptr<VanguardVisitor> partner;
    std::unique_ptr<VanguardParty> party;
    if (race == RACE_HUMAN)
    {
        partner = std::make_unique<VanguardVisitor>(KeepSession(map, "Vermillion Partner"), map, 2875899, calen.GetNearPosition(1.0f,0.0f));
        PrepareVisitor(*partner, race);
        partner->SetLevel(85);
        const_cast<RewardedQuestSet&>(partner->getRewardedQuests()).insert(Prerequisite);
        Accept(*partner, calen, QuestId);
        party = std::make_unique<VanguardParty>(player, *partner);
    }
    for (unsigned i = 0; i < 8; ++i)
    {
        auto& victim = Actor(map, Shadowdrake, FirstEnemySpawn + firstEnemy + i);
        AimAt(map, *ride, victim);
        if (i == 0)
        {
            auto health = victim.GetHealth();
            Fire(player, *ride, victim, FinishingStrike);
            AdvanceFlight(player, map, 1400);
            Require(victim.GetHealth() == health, "Finishing Strike killed an unweakened Shadowdrake");
            if (partner)
                Move(*partner, victim.GetNearPosition(5.0f, 0.0f));
        }
        if (partner && i == 1)
        {
            Move(*partner, start);
            RefreshZone(*partner);
            Click(*partner, drake);
            AdvanceFlight(*partner, map, 1500);
            auto* partnerRide = RideOf(*partner);
            Require(partnerRide, "Eligible group member could not mount their own Vanguard");
            AimAt(map, *partnerRide, victim);
            VanguardPet pet(player, map);
            pet.DealDamage(&victim, 100000000);
            AdvanceFlight(*partner, map, 1500);
            AdvanceFlight(player, map, 1500);
        }
        else
            for (unsigned shot = 0; shot < 14 && victim.IsAlive(); ++shot)
            {
                uint32 spell = victim.HealthBelowPct(30) ? FinishingStrike : Fireblast;
                Fire(player, *ride, victim, spell);
                AdvanceFlight(player, map, 1500);
            }
        std::cout << "SITE kill " << i + 1 << " alive=" << victim.IsAlive() << " credit=" << player.GetQuestObjectiveData(QuestId, Shadowdrake)
            << " hp=" << victim.GetHealth() << '\n';
        Require(!victim.IsAlive() && player.GetQuestObjectiveData(QuestId, Shadowdrake) == i + 1,
            "Native vehicle combat did not record the actual Shadowdrake death exactly once");
        if (partner && i == 0)
        {
            AdvanceFlight(*partner, map, 1500);
            Require(!partner->GetQuestObjectiveData(QuestId, Shadowdrake), "An unmounted group member received battle credit");
        }
        if (partner && i == 1)
        {
            Require(partner->GetQuestObjectiveData(QuestId, Shadowdrake) == 1,
                "The pet's final blow did not give the mounted group member exactly one credit");
            party.reset();
            partner.reset();
            std::cout << "PASS pet owner and mounted group credit; ground group member excluded\n";
        }
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetViewpoint() &&
        player.GetViewpoint()->GetEntry() == 51038, "The eighth actual kill did not enter the personal cutscene");
    AdvanceFlight(player, map, 146000);
    Require(!player.GetViewpoint() && !player.GetVehicle() && player.GetExactDist(SceneExit) < 3.0f,
        "The cutscene did not release its camera and land the rider at the historical exit");
    Move(player, receiver.GetNearPosition(1.0f,0.0f));
    RefreshZone(player);
    Reward(player, receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original Calen did not grant the chosen reward");
    std::cout << "PASS " << uint32(race) << " genuine boarding, flight mover, eight vehicle kills, scene arrival and Calen reward\n";
}

void CheckBattle()
{
    LoadInputs();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 331, 0, DIFFICULTY_NONE);
    CheckRoute(map, RACE_HUMAN, 0);
    CheckRoute(map, RACE_ORC, 8);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckBattle, false);
}

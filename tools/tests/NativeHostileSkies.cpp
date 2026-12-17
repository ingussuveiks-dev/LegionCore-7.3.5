#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "HostileSkies.h"
#include "LootMgr.h"
#include "VehiclePackets.h"
#include <fstream>

void AddSC_hostile_skies();

namespace
{
using namespace HostileSkies;

constexpr uint32 Previous = 30899;
constexpr uint32 GroundHelper = 62788;
constexpr uint32 GroundRewardSpawn = 379712;
Position const CanyonArrival{1186.0f, 3963.0f, 68.622f, 0.75f};
std::string UpdateFile;

void LoadNurongData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(30899,30978,30979,30980)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(238938,238948)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30899,30978,30979,30980)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30899,30978,30979,30980)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureId IN(61020,62788) AND GroupID>=10");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(121298,121299,121302,121307)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(62747,62302)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup IN(62747,62302) OR SourceEntry IN(30978,30979,30980)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Nurong migration is missing");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        auto const end = line.find_last_not_of(" \t\r");
        if (end != std::string::npos && line[end] == ';')
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }

    Require(statement.empty(), "Incomplete Nurong migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30899,30978,30979,30980)");
    LoadBarrensQuests(sql.c_str(), 4);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(30899,30978,30979,30980)");
    Require(addons && addons->GetRowCount() == 4, "The original Nurong quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_hostile_skies();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    LoadLootTemplates_Creature();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, GroundRewardSpawn + 1);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* PersonalActor(Player& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && creature->IsAlive() &&
            !creature->IsDespawn() && !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

void TickNurong(LootPlayer& player, uint32 duration)
{
    Map* map = player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        if (player.NeedPhaseRecalculate)
            player.GetPhaseMgr().Recalculate();
        if (player.NeedPhaseUpdate)
            player.GetPhaseMgr().Update();
        sScriptMgr->OnUpdate(&player, 100);
        for (auto entry : {Cannon, Swarmer, FlyingBoss, GroundHelper, GroundBoss})
        {
            auto const owned = *player.GetSummonList(entry);
            for (auto const& guid : owned)
                if (auto* actor = map->GetCreature(guid); actor && actor->IsInWorld() && !actor->IsPreDelete())
                    actor->Update(100);
        }
        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void ClickCannon(LootPlayer& player, Creature& prop)
{
    Move(player, prop.GetPosition());
    player.RemoveSpellCooldown(SummonCannon);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(SummonCannon));
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = prop.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    TickNurong(player, 1500);
}

void Fire(LootPlayer& player, Creature& cannon, Position const& target)
{
    Require(cannon.HasSpell(Shot) && player.GetUnitBeingMoved() == &cannon,
        "Nurong's cannon did not expose its original action and mover");
    cannon.SetOrientation(cannon.GetAngle(&target));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Shot;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Shot,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, cannon.GetPosition()};
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    packet.Cast.MissileTrajectory.Speed = 45.0f;
    packet.Cast.MissileTrajectory.Pitch = std::atan2(target.GetPositionZ() - cannon.GetPositionZ(),
        cannon.GetExactDist2d(target.GetPositionX(), target.GetPositionY()));
    player.GetSession()->HandleCastSpellOpcode(packet);
    TickNurong(player, 1700);
}

void CheckGallery(LootPlayer& player, Creature& nurong, Creature& prop, bool testRecovery)
{
    ClickCannon(player, prop);
    Require(!PersonalActor(player, Cannon), "A player without Hostile Skies could take the cannon");
    player.RewardQuest(sQuestDataStore->GetQuestTemplate(Previous), 0, &nurong, false);
    Move(player, nurong.GetPosition());
    Accept(player, nurong, Gallery);
    ClickCannon(player, prop);
    auto* cannon = PersonalActor(player, Cannon);
    Require(cannon && player.GetVehicleBase() == cannon && cannon->GetVehicleKit()->GetPassenger(0) == &player &&
        player.HasAura(MountCannon), "The original click did not seat the gunner");

    Position const emptySky{1213.0f, 4122.0f, 270.0f};
    Fire(player, *cannon, emptySky);
    Require(!player.GetQuestObjectiveData(Gallery, Swarmer) && !PersonalActor(player, FlyingBoss),
        "A miss or an early boss incorrectly gave credit");

    bool recovered = false;
    for (uint32 i = 0; i < 260 && player.GetQuestStatus(Gallery) == QUEST_STATUS_INCOMPLETE; ++i)
    {
        cannon = PersonalActor(player, Cannon);
        Require(cannon && player.GetVehicleBase() == cannon, "The gallery lost its gunner before completion");
        auto* target = PersonalActor(player, player.GetQuestObjectiveData(Gallery, Swarmer) >= 50 ? FlyingBoss : Swarmer);
        if (target)
        {
            if (i < 4)
                std::cout << "SITE shot " << target->GetGUIDLow() << ' ' << target->GetHealth() << ' '
                    << cannon->InSamePhase(target) << ' ' << player.InSamePhase(target) << ' '
                    << cannon->IsWithinLOSInMap(target) << ' ' << cannon->GetExactDist(*target) << std::endl;
            Fire(player, *cannon, target->GetPosition());
        }
        else
            TickNurong(player, 1400);

        auto const kills = player.GetQuestObjectiveData(Gallery, Swarmer);
        if (i % 10 == 0)
            std::cout << "SITE gallery " << i << ' ' << kills << ' ' << player.GetQuestObjectiveData(Gallery, FlyingBoss)
                << " target " << bool(target) << " mounted " << bool(player.GetVehicle()) << std::endl;
        if (!recovered && testRecovery && kills > 0 && kills < 50)
        {
            WorldPackets::Vehicle::RequestVehicleExit leave{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
            player.GetSession()->HandleRequestVehicleExit(leave);
            TickNurong(player, 1000);
            Require(!player.GetVehicle() && !PersonalActor(player, Cannon) && !PersonalActor(player, Swarmer),
                "Leaving the gallery left its private actors or vehicle behind");
            ClickCannon(player, prop);
            Require(PersonalActor(player, Cannon) && player.GetQuestObjectiveData(Gallery, Swarmer) == kills,
                "The resumed gallery lost the player's real shots");
            recovered = true;
        }
    }

    Require(player.GetQuestStatus(Gallery) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Gallery, Swarmer) == 50 &&
        player.GetQuestObjectiveData(Gallery, FlyingBoss) == 1, "The gallery did not count the real shots and downed flier");
    TickNurong(player, 1600);
    Require(!player.GetVehicle() && !player.HasAura(MountCannon) && player.GetUnitBeingMoved() == &player,
        "The completed gallery did not restore the player mover and phase");
    Move(player, nurong.GetPosition());
    Reward(player, nurong, Gallery);
    Require(player.GetQuestRewardStatus(Gallery) && player.HasItemCount(88590),
        "Nurong did not deliver the cannon quest's original reward");
    std::cout << "PASS gallery " << unsigned(player.getRace()) << " native shots, flight boss, exit and reward\n";
}

void CheckCanyon(LootPlayer& player, Creature& nurong, Creature& receiver, bool petKiller)
{
    Move(player, nurong.GetPosition());
    Accept(player, nurong, Canyon);
    Require(player.GetQuestStatus(Canyon) == QUEST_STATUS_INCOMPLETE && player.HasAura(130) &&
        !PersonalActor(player, GroundBoss), "Devastation Below advanced before the real descent or lacked its slow fall");
    Move(player, CanyonArrival);
    TickNurong(player, 1500);
    auto* boss = PersonalActor(player, GroundBoss);
    auto* helper = PersonalActor(player, GroundHelper);
    Require(boss && helper && boss->getVictim() == helper, "Nurong did not engage the wounded ground mantid");
    Require(player.IsValidAttackTarget(boss), "Voress'thalik was not a valid hostile target for the player");
    Require(!player.GetQuestObjectiveData(Canyon, GroundBoss), "Arrival in the canyon granted a kill");
    if (!petKiller)
    {
        Move(player, Position{1175.0f, 3939.0f, 69.0f, 1.0f});
        bool sawSlam = false;
        for (uint32 elapsed = 0; elapsed < 6000 && !sawSlam; elapsed += 100)
        {
            TickNurong(player, 100);
            if (Spell const* cast = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                sawSlam = cast->GetSpellInfo()->Id == 127480;
        }
        Require(sawSlam && boss->getVictim() == helper, "Voress'thalik did not start Crushing Slam while pursuing Nurong");
        Move(player, boss->GetPosition());
    }
    if (petKiller)
    {
        LootPet pet(player, *player.GetMap());
        pet.SetLevel(player.getLevel());
        pet.SetEffectiveLevel(player.GetEffectiveLevel());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        player.SetMinion(&pet, true);
        pet.DealDamage(boss, 10000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        player.DealDamage(boss, 10000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

    TickNurong(player, 1000);
    Require(player.GetQuestStatus(Canyon) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Canyon, GroundBoss) == 1,
        "The true death of the ground mantid did not complete Devastation Below");
    Move(player, receiver.GetPosition());
    Reward(player, receiver, Canyon);
    Require(player.GetQuestRewardStatus(Canyon) && receiver.hasQuest(30980) &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(30980), false),
        "The canyon's original Nurong did not award Devastation Below and open the next quest");
    std::cout << "PASS canyon " << unsigned(player.getRace()) << " real death, turn-in and reward\n";
}

void Validate()
{
    LoadNurongData();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* nurong = Spawn(map, Nurong, 238938);
    auto* cannon = Spawn(map, Pickup, PickupSpawn);
    auto* receiver = Spawn(map, GroundNurong, GroundRewardSpawn);
    for (auto race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "Nurong quests"), map, 3097800 + race, nurong->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(90);
        CheckGallery(player, *nurong, *cannon, race == RACE_HUMAN);
        CheckCanyon(player, *nurong, *receiver, race == RACE_ORC);
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, Validate, false);
}

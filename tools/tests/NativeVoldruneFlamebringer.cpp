#define EARLY_OUTLAND_NATIVE_SUPPORT_ONLY
#include "NativeOutlandEarlyQuestLoot.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include "Spell.h"
#include "SpellPackets.h"
#include "SmartScriptMgr.h"
#include "Vehicle.h"
#include "VehiclePackets.h"
#include "VoldruneFlamebringer.h"

void AddSC_grizzly_hills();
void AddSC_SmartScripts();

namespace
{
using namespace VoldruneFlamebringer;
constexpr Actor Chained{Source, SourceSpawn};
constexpr Actor AllianceGiver{27391, 64185}, HordeGiver{27388, 63828};
constexpr uint32 AllianceQuest = 12255, HordeQuest = 12259, Thane = 27377;
constexpr Actor Torvald{Thane, 62460};
constexpr uint32 FlameBreath = 48619, WingBuffet = 48620, MoltenFury = 52812;

void LoadVoldrune(char const* migration, bool combat = false)
{
    std::string const quests = "(12222,12223,12255,12256,12257,12259,41782,41783,46089,48066,48067,48079,49756,50242)";
    auto const& shadow = ShadowEarlyOutlandTable;
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    shadow("quest_template", "ID IN" + quests);
    shadow("quest_template_addon", "ID IN" + quests);
    shadow("quest_objectives", "QuestID IN" + quests);
    shadow("creature_queststarter", "quest IN" + quests);
    shadow("creature_questender", "quest IN" + quests);
    shadow("creature", "guid IN(55133,62460,63828,64185,52230)");
    shadow("creature_template", "TRUE");
    shadow("conditions", "(SourceTypeOrReferenceId=15 AND SourceGroup=9512) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(48600,48619,48620,52812)) OR "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=394)");
    shadow("gossip_menu", "MenuID=9512");
    shadow("gossip_menu_option", "MenuID=9512");
    shadow("phase_definitions", "zoneId=394");
    shadow("creature_loot_template", "Entry IN(1554,27377)");
    shadow("gameobject", "guid=103588");
    if (combat)
        shadow("smart_scripts", "entryorguid IN(27377,-62460) AND source_type=0");

    ApplyReleasedOutlandUpdate("2027_01_01_10_voldrune_alliance_prerequisites.sql");
    if (migration)
    {
        ApplyEarlyOutlandMigration(migration);
        ApplyEarlyOutlandMigration(migration);
        auto rows = WorldDatabase.Query("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=13 "
            "AND SourceEntry IN(48620,52812) AND ConditionValue2=27377");
        Require(rows && rows->Fetch()[0].GetUInt64() == 3, "The original ability conditions must be idempotent");
    }
    if (combat)
        if (char const* fix = std::getenv("LEGION_VOLDRUNE_COMBAT_MIGRATION"))
        {
            ApplyEarlyOutlandMigration(fix);
            ApplyEarlyOutlandMigration(fix);
        }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14, 50242);
    for (auto const& [id, quest] : sQuestDataStore->GetQuestTemplates())
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);

    sObjectMgr->LoadPageTexts();
    LoadMulgoreActors(false, MapId);
    if (migration)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_grizzly_hills();
        if (combat)
            AddSC_SmartScripts();
        sScriptMgr->SwapScriptContext(true);
    }
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    if (combat)
        sSmartScriptMgr->LoadSmartAIFromDB();
}

bool OpenGossip(LootPlayer& player, Creature& chained)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = chained.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& gossip = player.PlayerTalkClass->GetGossipMenu();
    return gossip.GetMenuId() == Menu && gossip.GetItem(0);
}

void SelectUnchain(LootPlayer& player, Creature& chained)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = chained.GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature* PersonalRide(LootPlayer& player, Map& map)
{
    Creature* result = nullptr;
    for (ObjectGuid const& guid : *player.GetSummonList(Ride))
        if (Creature* ride = map.GetCreature(guid); ride && !ride->IsDespawn())
        {
            Require(!result, "More than one unchained ride was published for a player");
            result = ride;
        }
    return result;
}

void TickRide(LootPlayer& player, Creature& ride, uint32 time)
{
    player.m_Events.Update(time);
    ride.Update(time);
    player.m_Events.Update(time);
    ride.m_Events.Update(time);
}

void CheckSeat(LootPlayer& player, Creature& ride, uint32 quest)
{
    for (uint8 tick = 0; tick < 10 && !player.GetVehicle(); ++tick)
        TickRide(player, ride, 100);
    auto* kit = ride.GetVehicleKit();
    Require(kit && kit->GetVehicleInfo()->ID == 50 && kit->GetPassenger(DriverSeat) == &player &&
        player.GetVehicleCreatureBase() == &ride && player.GetUnitBeingMoved() == &ride,
        "The real 48600 control aura did not put the quest owner in the driver seat");
    Require(ride.HasAura(Flight), "The boarded actor did not acquire the original flight aura");
    Require(ride.HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY), "The original flight aura did not enable the movement flag");
    Require(ride.HasSpell(48619) && ride.HasSpell(48620) && ride.HasSpell(52812), "The original action bar did not load");
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(quest, Thane),
        "Boarding improperly counted as defeating the Thane");
}

void LeaveRide(LootPlayer& player, Creature& ride, Map& map)
{
    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    auto const guid = ride.GetGUID();
    player.GetSession()->HandleRequestVehicleExit(exit);
    TickRide(player, ride, 100);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(guid) && !player.GetVehicle() && player.GetUnitBeingMoved() == &player,
        "Dismount left the private vehicle or retained the vehicle mover");
}

void FlyRideTo(LootPlayer& rider, Creature& ride, Position const& destination, uint32 direction)
{
    auto& map = *rider.GetMap();
    Position const origin = ride.GetPosition();
    constexpr uint32 interval = 250;
    float const distancePerStep = ride.GetSpeed(MOVE_FLIGHT) * (interval / 1000.f);
    Require(distancePerStep > 0.f && ride.HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY), "The active vehicle must have native flight movement");
    uint32 const steps = std::max(1u, uint32(std::ceil(origin.GetExactDist(&destination) / distancePerStep)));
    MovementInfo movement = ride.m_movementInfo;
    movement.Guid = ride.GetGUID();
    movement.MoveFlags[0] = MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING | direction;
    for (uint32 step = 1; step <= steps; ++step)
    {
        float const fraction = float(step) / steps;
        Position const expected(
            origin.GetPositionX() + (destination.GetPositionX() - origin.GetPositionX()) * fraction,
            origin.GetPositionY() + (destination.GetPositionY() - origin.GetPositionY()) * fraction,
            origin.GetPositionZ() + (destination.GetPositionZ() - origin.GetPositionZ()) * fraction,
            destination.GetOrientation());
        movement.Pos = expected;
        movement.ClientMoveTime += interval;
        map.LoadGrid(movement.Pos.GetPositionX(), movement.Pos.GetPositionY());
        rider.GetSession()->HandleMovementOpcode(CMSG_MOVE_HEARTBEAT, movement);
        map.MoveAllCreaturesInMoveList();
        rider.Unit::Update(interval);
        ride.Update(interval);
        Require(ride.GetExactDist(&expected) < 0.1f && rider.GetVehicleCreatureBase() == &ride &&
            rider.GetUnitBeingMoved() == &ride && rider.GetExactDist(&ride) < 6.0f,
            "The driver's normal movement packet must advance both vehicle and passenger");
    }

    movement.MoveFlags[0] = MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING;
    rider.GetSession()->HandleMovementOpcode(CMSG_MOVE_STOP, movement);
}

void TickFight(LootPlayer& rider, Creature& ride, Creature& thane, uint32 duration)
{
    for (uint32 time = 0; time < duration; time += 100)
    {
        GameTime::UpdateGameTimers();
        rider.Unit::Update(100);
        ride.Update(100);
        thane.Update(100);
        rider.GetMap()->MoveAllCreaturesInMoveList();
    }
}

void CastRideSpell(LootPlayer& rider, Creature& ride, Creature& target, uint32 spell)
{
    auto const* info = sSpellMgr->GetSpellInfo(spell);
    Require(info && ride.HasSpell(spell), "The matching vehicle action must be present");
    ride.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    ride.RemoveCreatureSpellCooldown(spell);
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    if (spell == FlameBreath)
    {
        packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
        packet.Cast.Target.SrcLocation.emplace().Location = ride.GetPosition();
        packet.Cast.Target.DstLocation.emplace().Location = target.GetPosition();
        packet.Cast.MissileTrajectory.Speed = 30.0f;
    }
    rider.GetSession()->HandleCastSpellOpcode(packet);
    TickFight(rider, ride, target, 2300);
}

void AcceptVoldruneFight(LootPlayer& player, uint8 race, Creature& giver, uint32 quest)
{
    PrepareVisitor(player, race);
    player.SetLevel(75);
    player.SetFullHealth();
    player.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    player.GetSession()->SetServerControlledPlayer();
    player.SetRewardedQuest(quest == AllianceQuest ? 12222 : 12256);
    player.SetRewardedQuest(quest == AllianceQuest ? 12223 : 12257);
    AcceptAt(player, giver, quest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The faction giver must admit the Thane quest");
}

void CheckCompanionCredit(uint8 race, Actor placement, uint32 quest, bool guardian)
{
    Map map(MapId, 327, 0, DIFFICULTY_NONE);
    auto& giver = FindOutlandActor(map, placement);
    auto& thane = FindOutlandActor(map, Torvald);
    uint32 const guid = guardian ? 361416 : 361413;
    LootPlayer owner(KeepSession(map, "Voldrune companion owner"), map, guid, giver.GetPosition());
    LootPlayer member(KeepSession(map, "Voldrune party member"), map, guid + 1, giver.GetPosition());
    LootPlayer outsider(KeepSession(map, "Voldrune bystander"), map, guid + 2, giver.GetPosition());
    Group group;
    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(guid, 0);
    struct RemoveParty
    {
        Group& Party;
        Player& Owner;
        Player& Nearby;
        ~RemoveParty()
        {
            Owner.SetGroup(nullptr);
            Nearby.SetGroup(nullptr);
            sGroupMgr->RemoveGroup(&Party);
        }
    } cleanup{group, owner, member};
    sGroupMgr->AddGroup(&group);
    for (auto* subject : {&owner, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = subject->GetGUID();
        slot.Class = subject->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        subject->SetGroup(&group, 0);
    }

    for (auto* subject : {&owner, &member, &outsider})
    {
        AcceptVoldruneFight(*subject, race, giver, quest);
        VisitMulgore(*subject, thane);
    }

    auto finish = [&](Unit& companion)
    {
        Require(companion.GetCharmerOrOwnerPlayerOrPlayerItself() == &owner && companion.IsValidAttackTarget(&thane),
            "The companion must have the native player owner and be able to attack the Thane");
        KillQuestLootSource(owner, thane, companion);
        Advance(member, 200);
        Advance(outsider, 200);
        Require(owner.GetQuestObjectiveData(quest, Thane) == 1 && member.GetQuestObjectiveData(quest, Thane) == 1 &&
            outsider.GetQuestObjectiveData(quest, Thane) == 0 && outsider.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
            "A companion killing blow must credit its owner and nearby group without crediting a bystander");
        FinishAt(owner, giver, quest);
        FinishAt(member, giver, quest);
        Abandon(outsider, quest);
    };

    if (guardian)
    {
        auto const* nativeSummon = sSpellMgr->GetSpellInfo(49206)->GetEffect(EFFECT_1);
        auto const* properties = sSummonPropertiesStore.LookupEntry(nativeSummon->MiscValueB);
        auto* summon = map.SummonCreature(nativeSummon->MiscValue, owner.GetPosition(), properties, 10000, &owner);
        Require(summon && summon->HasUnitTypeMask(UNIT_MASK_GUARDIAN), "The matching gargoyle must use native guardian ownership");
        finish(*summon);
        summon->UnSummon();
        map.RemoveAllObjectsInRemoveList();
    }
    else
    {
        LootPet pet(owner, map);
        pet.SetOwnerGUID(ObjectGuid::Empty);
        owner.SetMinion(&pet, true);
        pet.SetOwnerGUID(owner.GetGUID());
        pet.setFaction(owner.getFaction());
        finish(pet);
        owner.SetMinion(&pet, false);
    }
    std::cout << "PASS quest " << quest << (guardian ? " guardian" : " pet") << " owner and group credit, bystander exclusion and turn-in\n";
}

void CheckVoldruneFight()
{
    char const* boarding = std::getenv("LEGION_VOLDRUNE_FLAMEBRINGER_MIGRATION");
    bool const fixed = std::getenv("LEGION_VOLDRUNE_COMBAT_MIGRATION") != nullptr;
    Require(boarding, "The released boarding migration is required for the combat probe");
    LoadVoldrune(boarding, true);
    auto run = [fixed](uint8 race, Actor giverPlacement, uint32 quest)
    {
        Map map(MapId, 327, 0, DIFFICULTY_NONE);
        auto& giver = FindOutlandActor(map, giverPlacement);
        auto& chained = FindOutlandActor(map, Chained);
        auto& thane = FindOutlandActor(map, Torvald);
        LootPlayer rider(KeepSession(map, "Voldrune combat rider"), map, race == RACE_HUMAN ? 361411 : 361412, giver.GetPosition());
        AcceptVoldruneFight(rider, race, giver, quest);
        Reward(rider, giver, quest);
        Require(!rider.GetQuestRewardStatus(quest), "The giver rewarded the quest before the Thane died");
        VisitMulgore(rider, chained);
        Require(OpenGossip(rider, chained), "An eligible rider must be able to unchain Flamebringer");
        SelectUnchain(rider, chained);
        auto* ride = PersonalRide(rider, map);
        Require(ride, "The original gossip must summon Flamebringer");
        CheckSeat(rider, *ride, quest);

        Position approach = thane.GetPosition();
        approach.m_positionX -= 10.0f;
        approach.m_positionZ += 3.0f;
        approach.SetOrientation(approach.GetAngle(&thane));
        Position climb = ride->GetPosition();
        climb.m_positionZ = approach.GetPositionZ() + 25.0f;
        Position aboveApproach = approach;
        aboveApproach.m_positionZ = climb.GetPositionZ();
        climb.SetOrientation(climb.GetAngle(&aboveApproach));
        FlyRideTo(rider, *ride, climb, MOVEMENTFLAG_ASCENDING);
        FlyRideTo(rider, *ride, aboveApproach, MOVEMENTFLAG_FORWARD);
        FlyRideTo(rider, *ride, approach, MOVEMENTFLAG_DESCENDING);
        Require(ride->IsWithinLOSInMap(&thane) && ride->IsValidAttackTarget(&thane), "Flamebringer must be able to attack the Thane's tower");
        uint64 const normalHealth = thane.GetMaxHealth();
        std::cout << "SITE Torvald quest=" << quest << " health=" << normalHealth << " ride health=" << ride->GetHealth()
            << " distance=" << ride->GetExactDist(&thane) << " AI=" << thane.GetAIName() << '\n';
        if (!fixed)
        {
            CastRideSpell(rider, *ride, thane, WingBuffet);
            Require(thane.GetAIName().empty() && thane.GetHealth() == normalHealth && !rider.IsAlive() && !rider.GetVehicle() &&
                rider.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !rider.GetQuestObjectiveData(quest, Thane),
                "The old Wing Buffet damage must reproduce killing its own driver without Thane credit");
            Abandon(rider, quest);
            std::cout << "PASS expected counterfactual Wing Buffet killed the driver of quest " << quest << '\n';
            return;
        }

        Require(thane.GetAIName() == "SmartAI", "The original boss must use his preserved combat script");
        auto& bystander = FindOutlandActor(map, {27260, 52230});
        bystander.SetReactState(REACT_PASSIVE);
        Position const beside = thane.GetPositionWithOffset(Position(0.f, 3.0f, 0.f));
        map.CreatureRelocation(&bystander, beside.GetPositionX(), beside.GetPositionY(), beside.GetPositionZ(), beside.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        Require(ride->IsValidAttackTarget(&bystander), "The nearby control target must be an attackable enemy");
        uint64 const bystanderHealth = bystander.GetHealth();
        // Leave enough health to observe all three native effects on this same
        // actor before exercising the separate killing blow below.
        thane.SetMaxHealth(normalHealth * 10);
        for (uint32 spell : {FlameBreath, WingBuffet, MoltenFury})
        {
            thane.SetFullHealth();
            uint64 const thaneBefore = thane.GetHealth();
            uint64 const riderBefore = rider.GetHealth();
            CastRideSpell(rider, *ride, thane, spell);
            std::cout << "SITE action=" << spell << " HP " << thaneBefore << " to " << thane.GetHealth()
                << " control=" << ride->HasAura(Control) << '\n';
            Require(thane.GetHealth() < thaneBefore && rider.GetHealth() == riderBefore && bystander.GetHealth() == bystanderHealth &&
                rider.GetVehicleCreatureBase() == ride && !rider.GetQuestObjectiveData(quest, Thane),
                "A Flamebringer attack must hit the living Thane without splash, ejecting its driver or giving credit");
            if (spell == WingBuffet)
                Require(thane.HasAura(WingBuffet, ride->GetGUID()), "Wing Buffet must apply its original stun to the Thane");
            if (spell == MoltenFury)
                Require(thane.HasAura(MoltenFury, ride->GetGUID()), "Molten Fury must apply its original periodic effect");
        }
        uint64 const beforePeriodic = thane.GetHealth();
        TickFight(rider, *ride, thane, 3500);
        Require(thane.GetHealth() < beforePeriodic, "Molten Fury's native periodic effect did not tick");
        TickFight(rider, *ride, thane, 8000);
        Require(ride->IsAlive() && ride->GetHealth() < ride->GetMaxHealth(), "The living Thane must return fire against Flamebringer");

        thane.SetMaxHealth(normalHealth);
        thane.SetFullHealth();
        for (uint32 spell : {WingBuffet, FlameBreath, MoltenFury, FlameBreath, WingBuffet})
            if (thane.IsAlive() && rider.GetVehicleCreatureBase() == ride)
                CastRideSpell(rider, *ride, thane, spell);
        TickFight(rider, *ride, thane, 500);
        std::cout << "SITE death HP=" << thane.GetHealth() << " credit=" << rider.GetQuestObjectiveData(quest, Thane) << '\n';
        Require(!thane.IsAlive() && rider.GetQuestObjectiveData(quest, Thane) == 1 &&
            rider.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "A real vehicle killing blow must complete the original objective once");

        Position returnCruise = approach;
        returnCruise.m_positionZ = std::max(aboveApproach.GetPositionZ(), giver.GetPositionZ() + 35.0f);
        Position aboveGiver = giver.GetPosition();
        aboveGiver.m_positionZ = returnCruise.GetPositionZ();
        returnCruise.SetOrientation(returnCruise.GetAngle(&aboveGiver));
        aboveGiver.SetOrientation(returnCruise.GetOrientation());
        FlyRideTo(rider, *ride, returnCruise, MOVEMENTFLAG_ASCENDING);
        FlyRideTo(rider, *ride, aboveGiver, MOVEMENTFLAG_FORWARD);
        LeaveRide(rider, *ride, map);
        auto& wrongGiver = FindOutlandActor(map, quest == AllianceQuest ? HordeGiver : AllianceGiver);
        VisitMulgore(rider, wrongGiver);
        Reward(rider, wrongGiver, quest);
        Require(!rider.GetQuestRewardStatus(quest), "The other faction's receiver must not deliver the reward");
        FinishAt(rider, giver, quest);
        uint64 const rewardedMoney = rider.GetMoney();
        Reward(rider, giver, quest);
        Require(rider.GetMoney() == rewardedMoney, "Repeated reward packets must not pay out again");
        std::cout << "PASS quest " << quest << " Flamebringer flight, actions, real Thane death and faction turn-in\n";
    };
    run(RACE_HUMAN, AllianceGiver, AllianceQuest);
    run(RACE_ORC, HordeGiver, HordeQuest);
    if (fixed)
    {
        CheckCompanionCredit(RACE_HUMAN, AllianceGiver, AllianceQuest, false);
        CheckCompanionCredit(RACE_ORC, HordeGiver, HordeQuest, true);
    }
}

void CheckVoldruneBoarding()
{
    char const* migration = std::getenv("LEGION_VOLDRUNE_FLAMEBRINGER_MIGRATION");
    LoadVoldrune(migration);
    auto const* nativeSummon = sSpellMgr->GetSpellInfo(Summon)->GetEffect(EFFECT_0);
    Require(nativeSummon->MiscValue == Ride && nativeSummon->MiscValueB == SummonProperties &&
        sSpellMgr->GetSpellInfo(Unchain)->GetEffect(EFFECT_0)->TriggerSpell == Summon &&
        sSpellMgr->GetSpellInfo(RideCue)->GetEffect(EFFECT_0)->TriggerSpell == Control &&
        sSpellMgr->GetSpellInfo(Control)->HasAura(SPELL_AURA_CONTROL_VEHICLE), "The matching native spell graph changed");

    Map map(MapId, 327, 0, DIFFICULTY_NONE);
    auto& chained = FindOutlandActor(map, Chained);
    auto& drake = FindOutlandActor(map, AllianceGiver);
    auto& nazgrim = FindOutlandActor(map, HordeGiver);
    LootPlayer alliance(KeepSession(map, "Alliance Flamebringer rider"), map, 361409, drake.GetPosition());
    LootPlayer horde(KeepSession(map, "Horde Flamebringer rider"), map, 361410, nazgrim.GetPosition());
    for (auto* player : {&alliance, &horde})
    {
        PrepareVisitor(*player, player == &alliance ? RACE_HUMAN : RACE_ORC);
        player->SetLevel(75);
        player->SetFullHealth();
        player->GetSession()->SetServerControlledPlayer();
        VisitMulgore(*player, chained);
        Require(!OpenGossip(*player, chained), "Flamebringer offered unchaining before quest acceptance");
    }

    alliance.SetRewardedQuest(12222);
    alliance.SetRewardedQuest(12223);
    horde.SetRewardedQuest(12256);
    horde.SetRewardedQuest(12257);
    AcceptAt(alliance, drake, AllianceQuest);
    AcceptAt(horde, nazgrim, HordeQuest);
    Require(alliance.IsActiveQuest(AllianceQuest) && horde.IsActiveQuest(HordeQuest), "The respective Thane offers must be accepted");

    VisitMulgore(alliance, chained);
    VisitMulgore(horde, chained);
    bool const allianceOption = OpenGossip(alliance, chained);
    bool const hordeOption = OpenGossip(horde, chained);
    if (!migration)
    {
        Require(!allianceOption && !hordeOption && !sObjectMgr->GetCreatureTemplate(Ride)->VehicleId,
            "The original data did not reproduce both missing options and the missing vehicle kit");
        std::cout << "PASS expected counterfactual 12255 and 12259 have no unchain option or ride vehicle kit\n";
        return;
    }

    Require(allianceOption && hordeOption, "Both active quests must expose the same original unchain option");
    auto* fixedTemplate = sObjectMgr->GetCreatureTemplate(Ride);
    Require(fixedTemplate && fixedTemplate->VehicleId == 50, "The summoned actor's vehicle data did not load");

    Move(alliance, drake.GetPosition());
    SelectUnchain(alliance, chained);
    Require(!PersonalRide(alliance, map), "A stale out-of-range gossip selection published a ride");
    VisitMulgore(alliance, chained);
    Require(OpenGossip(alliance, chained), "The stale selection blocked a fresh attempt");
    Require(CanUnchain(&alliance, &chained) && CanUnchain(&horde, &chained) &&
        chained.GetCreatureTemplate()->ScriptID != 0, "The original gossip actor must admit both players through the registered AI");
    SelectUnchain(alliance, chained);
    auto* interrupted = PersonalRide(alliance, map);
    Require(interrupted, "The unchain cue did not publish the pending ride");
    auto const interruptedGuid = interrupted->GetGUID();
    Move(alliance, drake.GetPosition());
    Require(!CanBoard(&alliance, interrupted), "The pending ride must lose its boarding range when its owner leaves");
    TickRide(alliance, *interrupted, 2000);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(interruptedGuid) && !alliance.GetVehicle(), "A lost boarding attempt left an actor or a seat");
    VisitMulgore(alliance, chained);
    Require(OpenGossip(alliance, chained), "A failed board prevented the owner from retrying");
    SelectUnchain(alliance, chained);
    Require(!alliance.PlayerTalkClass->GetGossipMenu().GetItem(0), "Alliance selection did not reach the unchain action");
    SelectUnchain(alliance, chained);
    SelectUnchain(horde, chained);
    Require(!horde.PlayerTalkClass->GetGossipMenu().GetItem(0), "Horde selection did not reach the unchain action");
    chained.m_Events.Update(100);
    alliance.m_Events.Update(100);
    horde.m_Events.Update(100);
    auto* allianceRide = PersonalRide(alliance, map);
    auto* hordeRide = PersonalRide(horde, map);
    Require(allianceRide && hordeRide && allianceRide != hordeRide, "The real unchain cue did not publish independent actors");
    Require(allianceRide->HasQuestObjectScope() && allianceRide->IsInPersonnalVisibilityList(alliance.GetGUID()) &&
        !allianceRide->IsInPersonnalVisibilityList(horde.GetGUID()) && !hordeRide->IsInPersonnalVisibilityList(alliance.GetGUID()),
        "A rider could see another player's unchained actor");
    Require(!allianceRide->HasAura(Flight) && !hordeRide->HasAura(Flight), "Flight began before either seat was occupied");
    horde.EnterVehicle(allianceRide, DriverSeat);
    horde.m_Events.Update(100);
    Require(!horde.GetVehicle() && !allianceRide->GetVehicleKit()->GetPassenger(DriverSeat),
        "The native seat accepted a different eligible player");

    CheckSeat(alliance, *allianceRide, AllianceQuest);
    CheckSeat(horde, *hordeRide, HordeQuest);
    LeaveRide(alliance, *allianceRide, map);
    Require(horde.GetVehicleCreatureBase() == hordeRide, "Alliance dismount interrupted the Horde passenger");

    auto const oldHordeRide = hordeRide->GetGUID();
    Abandon(horde, HordeQuest);
    // Abandonment can remove the scoped actor synchronously.
    if (auto* lingering = map.GetCreature(oldHordeRide))
        lingering->Update(100);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(oldHordeRide) && !horde.GetVehicle() && horde.GetUnitBeingMoved() == &horde,
        "Abandonment retained an occupied ride or its mover");
    VisitMulgore(horde, chained);
    Require(!OpenGossip(horde, chained), "Horde retained the unchain option after abandonment");
    AcceptAt(horde, nazgrim, HordeQuest);
    VisitMulgore(horde, chained);
    Require(OpenGossip(horde, chained), "A fresh Horde attempt could not reopen the original gossip");
    SelectUnchain(horde, chained);
    hordeRide = PersonalRide(horde, map);
    Require(hordeRide && hordeRide->GetGUID() != oldHordeRide, "Re-acceptance reused the canceled actor");
    CheckSeat(horde, *hordeRide, HordeQuest);
    LeaveRide(horde, *hordeRide, map);
    Abandon(horde, HordeQuest);
    Abandon(alliance, AllianceQuest);
    std::cout << "PASS Alliance 12255 and Horde 12259 native gossip, private summon, owner seat, flight, dismount and re-acceptance\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, std::getenv("LEGION_VOLDRUNE_TEST_COMBAT") ? CheckVoldruneFight : CheckVoldruneBoarding, false);
}

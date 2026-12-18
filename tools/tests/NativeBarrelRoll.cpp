#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "BarrelRoll.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LootMgr.h"
#include "VehiclePackets.h"
#include <fstream>

void AddSC_do_a_barrel_roll();

namespace
{
using namespace BarrelRoll;

constexpr uint32 Fuse = 120842;
constexpr uint32 LaoChinsLastMug = 88531;
constexpr uint32 NextQuest = 30992;
std::string UpdateFile;

void LoadOxGate()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(30750,30751,30991,30992,30994)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(30750,30751,30991,30992,30994)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE (map=870 AND id=60455) OR guid=212185");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30750,30751,30991,30992,30994)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30750,30751,30991,30992,30994)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(116913,120841,120842,120843)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=60553");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=18 AND SourceGroup=60553 OR SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(30750,30751,30991,30992,30994)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Ox Gate migration is missing");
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
    Require(statement.empty(), "Incomplete Ox Gate migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30750,30751,30991,30992,30994)");
    LoadBarrensQuests(sql.c_str(), 5);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(30750,30751,30991,30992,30994)");
    Require(addons && addons->GetRowCount() == 5, "The Ox Gate quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    } while (addons->NextRow());

    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_do_a_barrel_roll();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadNPCSpellClickSpells();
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
    sObjectMgr->LoadCreatureTemplateAddons();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 900912056);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void Steer(LootPlayer& player, Creature& keg, Position const& destination)
{
    WorldPackets::Movement::ClientPlayerMovement move{WorldPacket(CMSG_MOVE_HEARTBEAT)};
    move.movementInfo.Guid = keg.GetGUID();
    move.movementInfo.Pos = destination;
    move.movementInfo.ClientMoveTime = getMSTime();
    move.movementInfo.MoveTime = GameTime::GetGameTimeMS();
    player.GetSession()->HandleMovementOpcodes(move);
    player.GetMap()->MoveAllCreaturesInMoveList();
    Require(keg.GetExactDist(destination) < 1.0f, "The keg ignored the actual rider's movement packet");
}

void Cast(LootPlayer& player, Creature& keg, uint32 spell)
{
    // The test advances movement ticks independently of the cooldown clock.
    player.RemoveSpellCooldown(spell);
    keg.RemoveCreatureSpellCooldown(spell);
    keg.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleCastSpellOpcode(packet);
}

void TickKeg(LootPlayer& player, uint32 duration)
{
    auto* map = player.GetMap();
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

        auto const rides = *player.GetSummonList(KegVehicle);
        for (auto const& guid : rides)
            if (auto* keg = map->GetCreature(guid); keg && keg->IsInWorld() && !keg->IsPreDelete())
                keg->Update(100);

        map->MoveAllCreaturesInMoveList();
        map->RemoveAllObjectsInRemoveList();
    }
}

void ClickKeg(LootPlayer& player, Creature& source)
{
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = source.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    TickKeg(player, 300);
}

Creature& Mount(LootPlayer& player, Creature& source)
{
    Move(player, source.GetNearPosition(1.0f, 0.0f));
    ClickKeg(player, source);
    auto* keg = player.GetVehicleCreatureBase();
    Require(keg && keg->GetEntry() == KegVehicle && keg->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetUnitBeingMoved() == keg && keg->HasSpell(Fuse) && keg->HasQuestObjectScope(),
        "The Ox Gate keg did not give its owner a motion-controlled vehicle and action bar");
    return *keg;
}

void RollAndIgnite(LootPlayer& player, Creature& keg, Position const& destination)
{
    player.GetMap()->LoadGrid(destination.GetPositionX(), destination.GetPositionY());
    Steer(player, keg, destination);
    auto const guid = keg.GetGUID();
    auto const before = player.GetQuestObjectiveData(QuestId, Invader);
    auto const launchers = player.GetQuestObjectiveData(QuestId, Treelauncher);
    keg.CastSpell(&keg, Detonation, true);
    Require(player.GetVehicleBase() == &keg && before == player.GetQuestObjectiveData(QuestId, Invader) &&
        launchers == player.GetQuestObjectiveData(QuestId, Treelauncher), "A direct detonation bypassed the fuse");
    Cast(player, keg, Fuse);
    TickKeg(player, 300);
    Require(keg.HasAura(Fuse) && player.GetVehicleBase() == &keg, "Lighting the fuse prematurely ended the ride");
    TickKeg(player, 3900);
    Require(!player.GetVehicle() && !player.GetMap()->GetCreature(guid) && player.GetUnitBeingMoved() == &player &&
        player.GetExactDist2d(3107.42f, 2846.02f) < 2.0f, "The detonation did not remove the keg and return the rider");
    std::cout << "SITE blast " << unsigned(player.getRace()) << ' ' << destination.GetPositionX() << ' '
        << destination.GetPositionY() << ' ' << player.GetQuestObjectiveData(QuestId, Invader) << ' '
        << player.GetQuestObjectiveData(QuestId, Treelauncher) << '\n';
}

void CheckGroupBlast(LootPlayer& rider, Creature& gate, Creature& source, Position const& destination)
{
    auto& map = *rider.GetMap();
    Group group;
    LootPlayer member(KeepSession(map, "Ox Gate group member"), map, 3099111, gate.GetPosition());
    LootPlayer outsider(KeepSession(map, "Ox Gate outsider"), map, 3099121, gate.GetPosition());
    LootPlayer rejoining(KeepSession(map, "Ox Gate restarted quest"), map, 3099131, gate.GetPosition());
    for (auto* observer : {&member, &outsider, &rejoining})
    {
        PrepareVisitor(*observer, rider.getRace());
        observer->SetLevel(90);
        observer->RewardQuest(sQuestDataStore->GetQuestTemplate(30994), 0, &gate, false);
        Accept(*observer, gate, QuestId);
        Require(observer->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The observer did not accept the barrel quest");
        Position beside = destination;
        beside.m_positionX += observer == &member ? 7.0f : 10.0f;
        Move(*observer, beside);
    }

    group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(30991, 0);
    for (auto* participant : {&rider, &member, &rejoining})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    auto& keg = Mount(rider, source);
    Require(!keg.IsInPersonnalVisibilityList(member.GetGUID()) && !keg.IsInPersonnalVisibilityList(outsider.GetGUID()),
        "The private keg was shared with other players");
    RollAndIgnite(rider, keg, destination);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = rejoining.FindQuestSlot(QuestId);
    rejoining.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Move(rejoining, gate.GetNearPosition(1.0f,0.0f));
    Accept(rejoining, gate, QuestId);
    TickKeg(rejoining, 500);
    TickKeg(member, 500);
    TickKeg(outsider, 500);
    rider.SetGroup(nullptr);
    member.SetGroup(nullptr);
    rejoining.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    std::cout << "SITE group counts " << rider.GetQuestObjectiveData(QuestId, Invader) << ' '
        << rider.GetQuestObjectiveData(QuestId, Treelauncher) << ' ' << member.GetQuestObjectiveData(QuestId, Invader) << ' '
        << member.GetQuestObjectiveData(QuestId, Treelauncher) << ' ' << outsider.GetQuestObjectiveData(QuestId, Invader) << ' '
        << outsider.GetQuestObjectiveData(QuestId, Treelauncher) << '\n';
    Require(rider.GetQuestObjectiveData(QuestId, Invader) > 0 && rider.GetQuestObjectiveData(QuestId, Treelauncher) == 1 &&
        rider.GetQuestObjectiveData(QuestId, Invader) == member.GetQuestObjectiveData(QuestId, Invader) &&
        member.GetQuestObjectiveData(QuestId, Treelauncher) == 1 && !outsider.GetQuestObjectiveData(QuestId, Invader) &&
        !outsider.GetQuestObjectiveData(QuestId, Treelauncher), "Blast deaths gave incorrect shared credit or leaked it to an outsider");
    Require(rejoining.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !rejoining.GetQuestObjectiveData(QuestId, Invader) &&
        !rejoining.GetQuestObjectiveData(QuestId, Treelauncher), "Delayed blast credit leaked into a different acceptance of the quest");
    std::cout << "PASS shared kills counted for a nearby eligible group member only\n";
}

void CheckFaction(uint8 race)
{
    Map map(MapId, 300 + race, 0, DIFFICULTY_NONE);
    auto* gate = Spawn(map, LaoChin, GateLaoChin);
    auto* wall = Spawn(map, LaoChin, 212185);
    auto* source = Spawn(map, KegSource, GateKeg);
    LootPlayer player(KeepSession(map, "Ox Gate Barrel Roll"), map, 3099100 + race, gate->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);

    Require(wall->hasQuest(30751) && wall->hasInvolvedQuest(30751) && !gate->hasQuest(30751),
        "The new gate station changed the original wall quest");
    Move(player, source->GetNearPosition(1.0f,0.0f));
    ClickKeg(player, *source);
    Require(!player.GetVehicle() && player.GetSummonList(KegVehicle)->empty(), "The keg launched without the quest");
    Move(player, gate->GetNearPosition(1.0f,0.0f));
    Accept(player, *gate, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The barrel quest ignored Lao-Chin's Gambit");
    player.RewardQuest(sQuestDataStore->GetQuestTemplate(30994), 0, gate, false);
    Move(player, wall->GetPosition());
    Accept(player, *wall, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "The wall station offered the downhill quest");
    Move(player, gate->GetNearPosition(1.0f,0.0f));
    Accept(player, *gate, NextQuest);
    Require(player.GetQuestStatus(NextQuest) == QUEST_STATUS_NONE, "Finish This opened before the barrel ride");
    Accept(player, *gate, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Lao-Chin did not open the barrel quest");

    auto& first = Mount(player, *source);
    auto const firstGuid = first.GetGUID();
    ClickKeg(player, *source);
    Require(player.GetSummonList(KegVehicle)->size() == 1, "A second click created another free keg");
    Cast(player, first, Fuse);
    WorldPackets::Vehicle::RequestVehicleExit leave{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    auto const* seat = first.GetVehicleKit()->GetSeatForPassenger(&player);
    Require(seat && seat->ID == 11031 && !seat->CanEnterOrExit(), "The original keg seat no longer locks during the ride");
    player.GetSession()->HandleRequestVehicleExit(leave);
    Require(player.GetVehicleBase() == &first, "The client bypassed the original keg seat lock");
    // Exercise aura loss separately from the intentionally locked client exit button.
    player.ExitVehicle();
    TickKeg(player, 5000);
    Require(!player.GetVehicle() && !map.GetCreature(firstGuid) && !player.GetQuestObjectiveData(QuestId, Invader),
        "Dismount left a live keg or delivered fuse credit");

    auto& abandoned = Mount(player, *source);
    auto const abandonedGuid = abandoned.GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
    TickKeg(player, 600);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !player.GetVehicle() && !map.GetCreature(abandonedGuid),
        "Abandoning left the player mounted");
    Move(player, gate->GetNearPosition(1.0f,0.0f));
    Accept(player, *gate, QuestId);

    Position const firstLaunch{3097.34f,2871.26f,470.85f,3.8f};
    if (race == RACE_HUMAN)
        CheckGroupBlast(player, *gate, *source, firstLaunch);
    else
        RollAndIgnite(player, Mount(player, *source), firstLaunch);

    for (Position const destination : {Position{3052,2881,445.64f,4.2f},
             Position{3018.13f,2908.65f,429.21f,4.5f}, Position{2980,2930,418.63f,5.0f},
             Position{3017,2866,443,3.6f}, Position{2985,2892,425,3.4f}, Position{3058,2917,439,4},
             Position{3008,2955,419.6f,4.8f}, Position{2935,2958,410,3.4f}, Position{3113,2934,496,1.5f}})
    {
        if (player.GetQuestStatus(QuestId) != QUEST_STATUS_INCOMPLETE)
            break;
        auto& keg = Mount(player, *source);
        RollAndIgnite(player, keg, destination);
    }

    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Invader) == 50 &&
        player.GetQuestObjectiveData(QuestId, Treelauncher) == 4, "The Ox Gate did not count exactly 50 invaders and four launchers");
    Move(player, wall->GetNearPosition(1.0f,0.0f));
    Reward(player, *wall, QuestId);
    Require(!player.HasItemCount(LaoChinsLastMug) && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The wrong Lao-Chin could turn in the barrel quest");
    Move(player, gate->GetNearPosition(1.0f,0.0f));
    Reward(player, *gate, QuestId);
    Require(player.HasItemCount(LaoChinsLastMug) && player.GetQuestRewardStatus(QuestId), "The gate station did not award Lao Chin's Last Mug");
    Accept(player, *gate, NextQuest);
    Require(player.GetQuestStatus(NextQuest) == QUEST_STATUS_INCOMPLETE, "Finish This did not open after the barrel reward");
    std::cout << "PASS faction " << unsigned(race) << " 50 invaders, 4 treelaunchers, mug and follow-up\n";
}

void Validate()
{
    LoadOxGate();
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
    CheckFaction(RACE_HUMAN);
    CheckFaction(RACE_ORC);

    Map map(MapId, 309, 0, DIFFICULTY_NONE);
    auto* gate = Spawn(map, LaoChin, GateLaoChin);
    auto* launcher = Spawn(map, Treelauncher, 900912052);
    LootPlayer hunter(KeepSession(map, "Ox Gate pet owner"), map, 3099141, gate->GetPosition());
    PrepareVisitor(hunter, RACE_ORC);
    hunter.SetLevel(90);
    hunter.RewardQuest(sQuestDataStore->GetQuestTemplate(30994), 0, gate, false);
    Accept(hunter, *gate, QuestId);
    Move(hunter, launcher->GetNearPosition(1.0f,0.0f));
    LootPet pet(hunter, map);
    pet.SetLevel(hunter.getLevel());
    pet.SetEffectiveLevel(hunter.GetEffectiveLevel());
    pet.SetOwnerGUID(ObjectGuid::Empty);
    hunter.SetMinion(&pet, true);
    pet.DealDamage(launcher, launcher->GetMaxHealth() * 2, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    TickKeg(hunter, 500);
    Require(!launcher->IsAlive() && hunter.GetQuestObjectiveData(QuestId, Treelauncher) == 1,
        "A real pet final blow to a Treelauncher missed ordinary owner credit");
    std::cout << "PASS native owner credit for a pet final blow\n";
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, Validate, false);
}

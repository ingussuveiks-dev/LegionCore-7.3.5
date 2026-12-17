#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GameTime.h"
#include "KovokRampage.h"
#include "SmartScriptMgr.h"
#include "MoveSpline.h"
#include "VehiclePackets.h"
#include <array>
#include <fstream>

void AddSC_kovok_rampage();

struct KlaxxiDailyReset
{
    using Type = time_t World::*;
    friend Type Access(KlaxxiDailyReset);
};
template struct FixtureAccess<KlaxxiDailyReset, &World::m_NextDailyQuestReset>;

namespace
{
constexpr uint32 MapId = 870, QuestId = 31808, DarkSkies = 31216, PoisonedMind = 31211;
constexpr uint32 Kaztik = 63758, Kovok = 63765, Destroyer = 64834, PhaseSpell = 131780;
constexpr uint32 Poison = 126742, GroundSlam = 129948, Slice = 126747;
constexpr uint32 Mantid = 67034;
Position const Hub{139.707f,3235.76f,212.406f};
std::string UpdateFile;
void LoadKovokData()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(31808,31211,31216)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(372219,239711)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(31808,31211,31216)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(31808,31211,31216)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_questender ADD PRIMARY KEY(id,quest)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureId IN(63758,63765,64834)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_text ADD PRIMARY KEY(CreatureID,GroupID,ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(131780,126742,129948,126747)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("ALTER TABLE creature_queststarter ADD PRIMARY KEY(id,quest)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID=131780");
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY(id)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(67034,67035)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=63765");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=18 AND SourceGroup=63765 OR SourceEntry IN(31808,31216,126742,129948,126747)");
    WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
    std::ifstream update(UpdateFile);
    Require(bool(update), "The staged Kovok migration is missing");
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
    Require(statement.empty(), "Incomplete Kovok migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(31808,31211,31216)");
    LoadBarrensQuests(sql.c_str(), 3);
    auto addons = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,RequiredMinRepValue,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(31808,31211,31216)");
    Require(addons && addons->GetRowCount() == 3, "The original Kovok quest addon rows are missing");
    do
    {
        auto fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    } while (addons->NextRow());
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kovok_rampage();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadNPCSpellClickSpells();
    sSpellMgr->LoadSpellTargetPositions();
    sSmartScriptMgr->LoadSmartAIFromDB();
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
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    sObjectMgr->LoadCreatures();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

Creature* Mount(Player& player)
{
    for (auto const& guid : *player.GetSummonList(Destroyer))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

void TickRampage(LootPlayer& player, uint32 duration)
{
    auto& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        if (auto* ride = Mount(player))
        {
            ride->Update(100);
            for (auto entry : KovokRampage::Enemies)
            {
                std::list<Creature*> targets;
                ride->GetCreatureListWithEntryInGrid(targets, entry, 65.0f);
                for (auto* target : targets)
                    if (target->GetCreatorGUID() == ride->GetGUID() && !target->IsDespawn())
                        target->Update(100);
            }
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Click(LootPlayer& player, Creature& kovok)
{
    Move(player, kovok.GetNearPosition(1.0f,0.0f));
    player.RemoveSpellCooldown(PhaseSpell);
    if (auto const* info = sSpellMgr->GetSpellInfo(PhaseSpell))
        player.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = kovok.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    TickRampage(player, 1500);
}

void Steer(LootPlayer& player, Creature& ride, Position const& destination)
{
    WorldPackets::Movement::ClientPlayerMovement move{WorldPacket(CMSG_MOVE_HEARTBEAT)};
    move.movementInfo.Guid = ride.GetGUID();
    move.movementInfo.Pos = destination;
    move.movementInfo.ClientMoveTime = getMSTime();
    move.movementInfo.MoveTime = GameTime::GetGameTimeMS();
    player.GetSession()->HandleMovementOpcodes(move);
    player.GetMap()->MoveAllCreaturesInMoveList();
    Require(ride.GetExactDist(destination) < 1.0f, "Kovok ignored an ordinary movement packet from the rider");
}

void Cast(LootPlayer& player, uint32 spell)
{
    auto* ride = player.GetVehicleCreatureBase();
    Require(ride && KovokRampage::IsRide(ride) && player.GetUnitBeingMoved() == ride && ride->HasSpell(spell),
        "The original Kovok action bar or controlling seat is missing");
    // The test advances movement ticks independently of the cooldown clock.
    player.RemoveSpellCooldown(spell);
    ride->RemoveCreatureSpellCooldown(spell);
    if (auto const* info = sSpellMgr->GetSpellInfo(spell))
        ride->GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, spell,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleCastSpellOpcode(packet);
}

Creature* Target(Creature& ride)
{
    float distance = 80.0f;
    Creature* result = nullptr;
    for (auto entry : KovokRampage::Enemies)
    {
        std::list<Creature*> targets;
        ride.GetCreatureListWithEntryInGrid(targets, entry, distance);
        for (auto* target : targets)
            if (target->IsAlive() && target->GetCreatorGUID() == ride.GetGUID() && !target->IsDespawn())
            {
                float const candidate = ride.GetExactDist(target);
                if (candidate < distance)
                {
                    result = target;
                    distance = candidate;
                }
            }
    }
    return result;
}

void AimAt(LootPlayer& player, Creature& ride, Creature const& target)
{
    auto& map = *player.GetMap();
    float const angle = ride.GetAngle(&target);
    float const stride = std::min(22.0f, std::max(0.0f, ride.GetExactDist2d(&target) - 6.0f));
    Position destination = ride.GetNearPosition(stride, angle - ride.GetOrientation());
    destination.SetOrientation(angle);
    float const ground = map.GetHeight(destination.GetPositionX(), destination.GetPositionY(),
        ride.GetPositionZ() + 8.0f, true, 30.0f);
    if (ground != INVALID_HEIGHT)
        destination.Relocate(destination.GetPositionX(), destination.GetPositionY(), ground, angle);
    Steer(player, ride, destination);
}

void CheckRecovery(LootPlayer& player, Creature& kaztik, Creature& kovok)
{
    auto* ride = Mount(player);
    for (uint8 attempt = 0; attempt < 8 && !player.GetQuestObjectiveData(QuestId, Mantid); ++attempt)
        if (auto* victim = Target(*ride))
        {
            AimAt(player, *ride, *victim);
            Cast(player, Slice);
            TickRampage(player, 2000);
        }
    int32 const kills = player.GetQuestObjectiveData(QuestId, Mantid);
    Require(kills > 0 && kills < 200, "The recovery check must start after genuine kills");
    auto const firstRide = ride->GetGUID();
    WorldPackets::Vehicle::RequestVehicleExit leave{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    player.GetSession()->HandleRequestVehicleExit(leave);
    TickRampage(player, 1800);
    Require(!player.GetVehicle() && !Mount(player) && player.GetExactDist(kovok) < 3.0f &&
        !player.HasAura(PhaseSpell) && player.GetQuestObjectiveData(QuestId, Mantid) == kills,
        "Leaving Kovok did not restore the player or preserve the accepted attempt");
    Click(player, kovok);
    auto* resumed = Mount(player);
    std::cout << "SITE reboard " << bool(resumed) << ' ' << player.isInCombat() << ' '
        << player.GetQuestObjectiveData(QuestId, Mantid) << ' ' << kills << '\n';
    Require(resumed && resumed->GetGUID() != firstRide && player.GetVehicleBase() == resumed &&
        player.GetQuestObjectiveData(QuestId, Mantid) == kills, "The player could not reboard after leaving Kovok");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    TickRampage(player, 1800);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !Mount(player) &&
        !player.GetVehicle() && !player.HasAura(PhaseSpell), "Abandonment retained Kovok or his phase");
    Move(player, kaztik.GetPosition());
    Accept(player, kaztik, QuestId);
    Click(player, kovok);
    Require(Mount(player) && player.GetVehicleBase() == Mount(player) &&
        player.GetQuestObjectiveData(QuestId, Mantid) == 0, "A new Kovok attempt retained the abandoned kill counter");
}

void CheckRotation(LootPlayer& player, Creature& kaztik)
{
    auto const* rampage = sQuestDataStore->GetQuestTemplate(QuestId);
    auto const* dark = sQuestDataStore->GetQuestTemplate(DarkSkies);
    auto const* faction = sFactionStore.LookupEntry(1337);
    auto& reset = (*sWorld).*Access(KlaxxiDailyReset{});
    time_t const even = (time_t(GameTime::GetGameTime() / DAY) / 2 + 1) * 2 * DAY;
    reset = even + DAY;
    Require(player.CanTakeQuest(rampage, false) && !player.CanTakeQuest(dark, false),
        "The dark skies day removed the pre-Revered Kovok offer");
    player.GetReputationMgr().SetReputation(faction, 21000);
    player.RewardQuest(sQuestDataStore->GetQuestTemplate(PoisonedMind), 0, &kaztik, false);
    Require(!player.CanTakeQuest(rampage, false) && player.CanTakeQuest(dark, false),
        "Revered players did not receive Dark Skies on its rotation day");
    reset = even;
    Require(player.CanTakeQuest(rampage, false) && !player.CanTakeQuest(dark, false),
        "Revered players received both vehicle quests on the Kovok day");
}

void CheckKovok()
{
    LoadKovokData();
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* kaztik = Spawn(map, Kaztik, 239711);
    auto* kovok = Spawn(map, Kovok, 372219);
    Require(kaztik && kovok, "Kaz'tik or the original Kovok click target is missing");
    for (auto race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "Kovok native rider"), map, 3180800 + race, Hub);
        PrepareVisitor(player, race);
        player.SetLevel(90);
        Click(player, *kovok);
        Require(!Mount(player) && !player.GetVehicle() && !player.HasAura(PhaseSpell),
            "The public Kovok click admitted a rider without the quest");
        Move(player, kaztik->GetPosition());
        CheckRotation(player, *kaztik);
        Accept(player, *kaztik, QuestId);
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Kaz'tik did not offer the selected daily");
        Click(player, *kovok);
        auto* ride = Mount(player);
        Require(ride && ride == player.GetVehicleBase() && ride->GetVehicleKit()->GetPassenger(0) == &player &&
            player.GetQuestObjectiveData(QuestId, Kovok) == 1, "The original Kovok click did not seat the rider and grant the location objective");
        std::cout << "SITE mount " << unsigned(race) << ' ' << ride->GetHealth() << ' ' << ride->GetPositionZ() << '\n';
        if (race == RACE_HUMAN)
            CheckRecovery(player, *kaztik, *kovok);
        for (uint32 attempt = 0; attempt < 220 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; ++attempt)
        {
            ride = Mount(player);
            Require(ride && player.GetVehicleBase() == ride, "Kovok was lost during the scar patrol");
            auto* next = Target(*ride);
            ObjectGuid victim;
            uint64 before = 0;
            uint32 action = Slice;
            if (next)
            {
                AimAt(player, *ride, *next);
                victim = next->GetGUID();
                before = next->GetHealth();
                action = attempt % 8 == 0 ? Poison : attempt % 8 == 1 ? GroundSlam : Slice;
                Cast(player, action);
            }
            TickRampage(player, 2600);
            if (attempt < 12 && victim)
            {
                auto* remaining = map.GetCreature(victim);
                std::cout << "SITE strike " << action << ' ' << before << ' ' << (remaining ? remaining->GetHealth() : 0) << '\n';
            }
            if (attempt % 10 == 0)
                std::cout << "SITE damage " << attempt << ' ' << player.GetQuestObjectiveData(QuestId, Mantid) << '\n';
        }
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Mantid) == 200,
            "The original Kovok attacks did not generate 200 native kill credits");
        TickRampage(player, 1500);
        Require(!player.GetVehicle() && !Mount(player) && player.GetUnitBeingMoved() == &player &&
            player.GetExactDist(Hub) < 5.0f && !player.HasAura(PhaseSpell), "The finisher did not return the pilot from the Scar");
        Reward(player, *kaztik, QuestId);
        Require(player.IsQuestDailyRewarded(QuestId), "Kaz'tik did not deliver the original daily reward");
        std::cout << "PASS Kovok faction " << unsigned(race) << " click, weapon bar, 200 kills, return and reward\n";
    }
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckKovok, false);
}

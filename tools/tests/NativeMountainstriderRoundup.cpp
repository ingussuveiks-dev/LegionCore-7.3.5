#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "SmartAI.h"
#include "Vehicle.h"
#include "Group.h"
#include "SmartScriptMgr.h"
#include "VehiclePackets.h"

namespace
{
constexpr uint32 Highmountain = 1220;
constexpr uint32 QuestId = 42596;
constexpr uint32 Prerequisite = 38909;
constexpr uint32 Liza = 97854;
constexpr uint64 LizaSpawn = 283817;
constexpr uint32 Strider = 107680;
constexpr uint64 FirstStrider = 371031;
constexpr uint32 RideMoose = 214322;

struct RoundupParty : Group
{
    RoundupParty(LootPlayer& leader, LootPlayer& partner) : Members{&leader, &partner}
    {
        for (auto player : Members)
        {
            MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            player->SetGroup(this, 0);
        }
    }

    ~RoundupParty()
    {
        for (auto player : Members)
            player->SetGroup(nullptr);
    }

    std::array<LootPlayer*, 2> Members;
};

void LoadRoundup()
{
    LoadBarrensQuests(
#include "NativeMountainstriderRoundup.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1220 AND (guid=283817 OR guid BETWEEN 371031 AND 371041)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=42596");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN (107680,97854,9785400)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=18 AND SourceGroup IN (107680,116315)) OR (SourceTypeOrReferenceId=22 AND SourceEntry=97854)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=42596");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(107680,116315)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    Require(sObjectMgr->LoadTrinityStrings(), "The native quest messages did not load");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Highmountain,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Highmountain,{}}});
}


Creature& FindActor(Map& map, uint32 entry, uint64 spawnId)
{
    auto spawn = sObjectMgr->GetCreatureData(spawnId);
    Require(spawn && spawn->id == entry, "An original Thunder Totem actor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Highmountain, entry, spawnId));
    Require(actor && actor->IsAlive(), "The original Thunder Totem actor did not load");
    return *actor;
}

void Walk(LootPlayer& player, Position const& position)
{
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}


void Click(LootPlayer& player, Creature const& strider)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = strider.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    Advance(player, 200);
}

void Arrive(Creature& strider, Creature& liza)
{
    auto* map = strider.GetMap();
    map->CreatureRelocation(&strider, liza.GetPositionX() + 1.0f, liza.GetPositionY(), liza.GetPositionZ(), liza.GetOrientation());
    map->MoveAllCreaturesInMoveList();
    Require(liza.IsWithinDistInMap(&strider, 3.0f) && liza.IsWithinLOSInMap(&strider), "The fixture did not reach Liza's stable");
    liza.AI()->MoveInLineOfSight_Safe(&strider);
    if (auto* seat = strider.GetVehicleKit()->GetPassenger(0))
        liza.AI()->MoveInLineOfSight_Safe(seat);
    for (unsigned i = 0; i < 10; ++i)
        liza.Update(100);
}

void CheckOriginalRoundup()
{
    Map map(Highmountain, 543, 0, DIFFICULTY_NONE);
    auto& liza = FindActor(map, Liza, LizaSpawn);
    auto& strider = FindActor(map, Strider, FirstStrider);
    Require(liza.hasQuest(QuestId) && liza.hasInvolvedQuest(QuestId) && strider.GetVehicleKit(),
        "Native Liza offer, turn-in or vehicle missing");
    LootPlayer player(KeepSession(map, "Mounted Thunder Totem visitor"), map, 846, liza.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(100);
    Accept(player, liza, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Original early offer was not available");
    Walk(player, strider.GetPosition());
    Click(player, strider);
    Require(player.GetVehicleBase() == &strider && strider.GetVehicleKit()->GetPassenger(0) == &player,
        "Native spellclick did not board the original strider");
    std::cout << "SITE real seat and aura " << player.HasAura(RideMoose) << '/' << strider.HasAura(RideMoose)
              << " mover " << (player.GetUnitBeingMoved() == &strider) << '\n';
    Arrive(strider, liza);
    uint32 count = player.GetQuestObjectiveData(QuestId, Strider);
    std::cout << "SITE original returned " << count << " seat " << (player.GetVehicleBase() == &strider)
              << " player aura " << player.HasAura(RideMoose) << '\n';
    Require(count == 0 && player.GetVehicleBase() == &strider, "The original stable arrival unexpectedly completed");
    std::cout << "EXPECTED COUNTERFACTUAL: early offer, real boarding and a stable arrival without return credit or dismount\n";
}

void CheckRestoredRoundup(uint8 race)
{
    Map map(Highmountain, (race == RACE_HUMAN ? 543 : 544), 0, DIFFICULTY_NONE);
    auto& liza = FindActor(map, Liza, LizaSpawn);
    auto& first = FindActor(map, Strider, FirstStrider);
    auto& second = FindActor(map, Strider, FirstStrider + 1);
    auto& third = FindActor(map, Strider, FirstStrider + 2);
    auto& spare = FindActor(map, Strider, FirstStrider + 3);
    LootPlayer rider(KeepSession(map, "Mountainstrider rider"), map, 846, liza.GetPosition());
    LootPlayer partner(KeepSession(map, "Mountainstrider group member"), map, 847, liza.GetPosition());
    LootPlayer stranger(KeepSession(map, "Mountainstrider independent visitor"), map, 848, liza.GetPosition());
    for (auto player : {&rider, &partner, &stranger})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(100);
        Accept(*player, liza, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Liza offered the round-up before Get to High Ground");
    }
    Walk(stranger, first.GetPosition());
    Click(stranger, first);
    Require(!stranger.GetVehicle(), "A player without the quest boarded the strider");
    for (auto player : {&rider, &partner, &stranger})
    {
        Walk(*player, liza.GetPosition());
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(Prerequisite);
        Accept(*player, liza, QuestId);
        Require(player->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Liza did not offer the unlocked quest");
    }

    Click(rider, first);
    Require(!rider.GetVehicle(), "A distant click boarded the strider");
    Walk(rider, spare.GetPosition());
    rider.DealDamage(&spare, std::max(spare.GetHealth(), spare.GetHealth(&rider)));
    Advance(rider, 200);
    Require(!rider.GetQuestObjectiveData(QuestId, Strider), "Killing an animal counted as returning it");

    Walk(rider, first.GetPosition());
    Click(rider, first);
    Require(rider.GetVehicleBase() == &first, "The real ride did not start");
    WorldPackets::Vehicle::RequestVehicleExit exit{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    rider.GetSession()->HandleRequestVehicleExit(exit);
    Advance(rider, 200);
    Require(!rider.GetVehicle() && !rider.GetQuestObjectiveData(QuestId, Strider) && !first.IsDespawn(),
        "A voluntary dismount consumed or credited the strider");

    {
        RoundupParty group(rider, partner);
        Walk(rider, first.GetPosition());
        Click(rider, first);
        Require(first.GetVehicleKit()->GetPassenger(0) == &rider && rider.GetUnitBeingMoved() == &first,
            "Native remount did not restore the rider's seat and mover");
        Walk(stranger, second.GetPosition());
        Click(stranger, second);
        Require(stranger.GetVehicleBase() == &second, "The other participant could not ride a different animal");
        auto stableEdge = liza.GetPosition();
        stableEdge.m_positionX += 5.0f;
        map.CreatureRelocation(&second, stableEdge.GetPositionX(), stableEdge.GetPositionY(), stableEdge.GetPositionZ(), stableEdge.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        Arrive(first, liza);
        Require(rider.GetQuestObjectiveData(QuestId, Strider) == 1 && partner.GetQuestObjectiveData(QuestId, Strider) == 1 &&
            !stranger.GetQuestObjectiveData(QuestId, Strider) && !rider.GetVehicle() && !rider.HasAura(RideMoose) &&
            rider.GetUnitBeingMoved() == &rider && first.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE),
            "A return did not credit just the rider and eligible group or restore control");
        Require(stranger.GetVehicleBase() == &second && !second.IsDespawn(), "Returning one animal released a different nearby rider");
        liza.AI()->MoveInLineOfSight_Safe(&first);
        Require(rider.GetQuestObjectiveData(QuestId, Strider) == 1, "A second arrival notification repeated the first return");
        Walk(partner, first.GetPosition());
        Click(partner, first);
        Require(!partner.GetVehicle(), "The returned animal could be boarded before its native despawn");
        for (unsigned i = 0; i < 10 && first.IsAlive(); ++i)
            first.Update(200);
        Require(first.IsDespawn() && !first.IsAlive(), "The returned animal did not finish its native despawn");

        WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        remove.Entry = stranger.FindQuestSlot(QuestId);
        stranger.GetSession()->HandleQuestLogRemoveQuest(remove);
        Require(!stranger.GetVehicle() && !stranger.HasAura(RideMoose) && !second.IsDespawn(),
            "Abandoning left a shared animal occupied or consumed");
    }

    Walk(rider, third.GetPosition());
    Click(rider, third);
    Require(rider.GetVehicleBase() == &third, "The timed ride did not board");
    for (unsigned i = 0; i < 61; ++i)
    {
        third.Update(1000);
        Advance(rider, 1000);
    }
    Require(!rider.GetVehicle() && rider.GetQuestObjectiveData(QuestId, Strider) == 1 && !third.IsDespawn(),
        "Timer expiry consumed or delivered a strider away from the stable");

    for (Creature* animal : {&second, &third})
    {
        Walk(rider, animal->GetPosition());
        Click(rider, *animal);
        Require(rider.GetVehicleBase() == animal, "An incomplete round-up could not retry a released animal");
        Arrive(*animal, liza);
    }
    Require(rider.GetQuestObjectiveData(QuestId, Strider) == 3 && rider.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "Three distinct arrivals did not complete the quest");
    Walk(rider, liza.GetPosition());
    Reward(rider, liza, QuestId);
    Require(rider.GetQuestRewardStatus(QuestId) && !rider.GetVehicle(), "Liza did not reward the completed round-up");
    std::cout << "PASS faction " << unsigned(race) << " prerequisite, real mount and mover, group return, dismount, expiry, abandonment and three returns through Liza's reward\n";
}

void CheckRoundup()
{
    LoadRoundup();
    auto spell = sSpellMgr->GetSpellInfo(RideMoose);
    Require(spell && spell->GetEffect(EFFECT_0)->ApplyAuraName == SPELL_AURA_CONTROL_VEHICLE &&
        spell->GetDuration() == 60000, "The original control aura or timer is missing");
    if (std::getenv("MOUNTAINSTRIDER_BASELINE"))
        CheckOriginalRoundup();
    else
        for (auto race : {RACE_HUMAN, RACE_ORC})
            CheckRestoredRoundup(race);
}
}
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRoundup, false); }

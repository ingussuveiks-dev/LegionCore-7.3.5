#define BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
#include "NativeToGuldan.cpp"
#undef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY

#include "BladefuryInfiltration.h"
#include "GameObjectPackets.h"
#include "MiscPackets.h"
#include "MovementPackets.h"

namespace
{
namespace Route = BladefuryInfiltration;
constexpr uint32 CoverSpell = Route::Cover, ExtraAction = 179792;
constexpr uint32 SoundAlarm = 179822;
constexpr uint32 IntelSpawn = 25394104, HidingSpawn = 25394105;
Position const Entry{4210.f, 1734.f, 133.6f};
Position const GuardLane{4204.4f, 1716.3f, 147.8f};
Position const IntelFloor{4316.f, 1609.f, 122.6f};
Position const HidingFloor{4212.f, 1717.f, 146.72f};

void At(Map& map, LootPlayer& player, Position const& position)
{
    MoveVisitor(map, player, position);
    if (auto* guide = Route::FindGuide(player))
    {
        map.CreatureRelocation(guide, position.GetPositionX(), position.GetPositionY(), position.GetPositionZ(), position.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        guide->AI()->UpdateAI(500);
    }
}

void Use(LootPlayer& player, GameObject& object, bool report = false)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse packet{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        packet.Guid = object.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(packet);
    }
    else
    {
        WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
        packet.Guid = object.GetGUID();
        player.GetSession()->HandleGameObjectUse(packet);
    }
}

void CompleteMovie(LootPlayer& player)
{
    WorldPackets::Misc::CompleteMovie packet{WorldPacket(CMSG_COMPLETE_MOVIE)};
    player.GetSession()->HandleCompleteMovie(packet);
}

void ArriveAtCamp(LootPlayer& player)
{
    Require(player.IsBeingTeleportedNear() && player.GetTeleportDest().GetExactDist(&CampApproach) < 2.0f,
        "The original extraction spell did not send the player to the grounded scout camp");
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
    Require(!player.HasPendingTeleport() && player.GetExactDist(&CampApproach) < 2.0f,
        "The native extraction movement acknowledgement did not arrive at camp");
}

void TurnIn(LootPlayer& player, Creature& scout)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = scout.GetGUID();
    reward.QuestID = InsideJob;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(InsideJob), "The original scout did not accept the completed infiltration");
}

Creature* LocalGuard(LootPlayer& owner, uint32 entry, Player const* foreign = nullptr, Creature const* exclude = nullptr)
{
    std::list<Creature*> local;
    owner.GetCreatureListWithEntryInGrid(local, entry, 65.0f);
    for (auto* guard : local)
        if (guard != exclude && Route::IsPrivateGuard(*guard) && guard->IsAlive() && owner.GetExactDist(guard) <= 23.f)
            if (auto const scope = guard->GetQuestObjectScope().lock(); scope &&
                scope->Owner == (foreign ? foreign->GetGUID() : owner.GetGUID()) && owner.IsWithinLOSInMap(guard))
                return guard;
    return nullptr;
}

void CheckInsideJob()
{
    auto const* scoutUpdate = std::getenv("LEGION_BLADEFURY_SCOUT_UPDATE");
    auto const* infiltration = std::getenv("LEGION_BLADEFURY_INFILTRATION_UPDATE");
    Require(scoutUpdate, "The released northern Khadgar migration is required");
    LoadBladefury(scoutUpdate, infiltration);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(ScoutSpawn + 64);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ScoutSpawn + 512);

    Map map(MapId, 337, 0, DIFFICULTY_NONE);
    map.LoadGrid(CampApproach.GetPositionX(), CampApproach.GetPositionY());
    auto* scout = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Scout, ScoutSpawn));
    Require(scout && scout->hasQuest(InsideJob) && scout->hasInvolvedQuest(InsideJob), "The original scout must offer and receive An Inside Job");
    LootPlayer human(KeepSession(map, "Alliance infiltration"), map, 360410, CampApproach);
    LootPlayer orc(KeepSession(map, "Horde infiltration"), map, 360411, CampApproach);
    LootPlayer visitor(KeepSession(map, "Shared-world visitor"), map, 360412, CampApproach);
    for (auto* player : {&human, &orc, &visitor})
    {
        PrepareVisitor(*player, player == &orc ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetMaxHealth(1000000);
        player->SetHealth(player->GetMaxHealth());
        Accept(*player, *scout, InsideJob);
        Require(!player->IsActiveQuest(InsideJob) && !Route::FindGuide(*player), "Unrewarded travel admitted infiltration");
    }
    for (auto* player : {&human, &orc})
    {
        player->SetRewardedQuest(ToGuldan);
        Accept(*player, *scout, InsideJob);
        Require(player->IsActiveQuest(InsideJob), "The real scout did not accept the quest start");
    }
    if (!infiltration)
    {
        auto objects = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE id IN (239978,240010)");
        Require(objects && objects->Fetch()[0].GetUInt64() == 0 && !Route::FindGuide(human) && !human.HasAura(CoverSpell),
            "The original missing cover and both missing objective objects did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the actual accepted quest has no Garona cover or objective objects\n";
        return;
    }
    Require(!scout->hasQuest(40501), "Khadgar offered the retired duplicate instead of the original quest");
    orc.CompleteQuest(InsideJob);
    auto const* insideJob = sQuestDataStore->GetQuestTemplate(InsideJob);
    Require(!orc.CanRewardQuest(insideJob, false) && orc.GetQuestStatus(InsideJob) == QUEST_STATUS_INCOMPLETE,
        "A stale complete quest log could bypass the three real objectives");

    for (auto* player : {&human, &orc})
    {
        auto* guide = Route::FindGuide(*player);
        Require(guide && guide->GetEntry() == Route::Garona && player->HasAura(CoverSpell),
            "The real scout did not provide the native cover and its owned Garona");
        Require(!player->GetQuestObjectiveData(InsideJob, Route::Infiltrated), "Khadgar granted entry before the compound");
        At(map, *player, Entry);
        std::cout << "POINT entry area " << player->GetAreaId() << " guide area " << guide->GetAreaId()
            << " distance " << guide->GetExactDist(player) << " LOS " << guide->IsWithinLOSInMap(player)
            << " aura " << player->HasAura(32615, guide->GetGUID()) << " quest " << player->GetQuestStatus(InsideJob)
            << " objective " << player->GetQuestObjectiveData(InsideJob, Route::Infiltrated) << '\n';
        Require(player->GetQuestObjectiveData(InsideJob, Route::Infiltrated) == 1, "The actual grounded entry did not grant its objective");
        Require(player->HasAura(32615, guide->GetGUID()), "Actual Garona did not provide her nearby cover");
    }
    At(map, visitor, Entry);
    Require(!Route::FindGuide(visitor), "A visitor received someone else's cover");

    At(map, human, GuardLane);
    At(map, orc, GuardLane);
    auto* privateGuard = LocalGuard(human, 85456);
    auto* otherGuard = LocalGuard(human, 85456, &orc);
    auto* publicGuard = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 85456, 326603));
    Require(privateGuard, "The Alliance guard must be present in reach and line of sight");
    Require(otherGuard, "The separate Horde guard must be present at the same route");
    Require(publicGuard, "The public guard must remain loaded in the original camp");
    Require(!publicGuard->AI()->CanBeVisibleFor(&human) && publicGuard->AI()->CanBeVisibleFor(&visitor),
        "Shared guard visibility changed for the visitor or exposed a duplicate to the owner");
    Require(human.CastSpell(otherGuard, ExtraAction, true) != SPELL_CAST_OK &&
        human.CastSpell(publicGuard, ExtraAction, true) != SPELL_CAST_OK, "Assassinate admitted a foreign or shared guard");
    Require(human.CastSpell(privateGuard, ExtraAction, true) == SPELL_CAST_OK, "The live private guard did not admit Assassinate");
    Require(!privateGuard->IsAlive() && otherGuard->IsAlive() && publicGuard->IsAlive(),
        "Garona did not kill only the selected guard through the original lethal spell");
    Require(!privateGuard->GetLootRecipient(), "The private guard exposed repeatable ordinary loot");

    auto* alarmGuard = LocalGuard(orc, 85456);
    Require(alarmGuard, "A living Horde guard must be available to sound the alarm");
    Position const inFront{alarmGuard->GetPositionX() + 2.0f * std::cos(alarmGuard->GetOrientation()),
        alarmGuard->GetPositionY() + 2.0f * std::sin(alarmGuard->GetOrientation()), alarmGuard->GetPositionZ() + 0.3f};
    At(map, orc, inFront);
    alarmGuard->AI()->UpdateAI(250);
    Require(alarmGuard->FindCurrentSpellBySpellId(SoundAlarm), "A scoped guard did not start its native interruptible alarm");
    alarmGuard->InterruptNonMeleeSpells(false, SoundAlarm);
    for (uint32 elapsed = 0; elapsed < 6300; elapsed += 100)
        alarmGuard->Unit::Update(100);
    Require(!orc.HasPendingTeleport() && Route::FindGuide(orc), "An interrupted alarm sent the player out anyway");

    auto* secondAlarm = LocalGuard(orc, 85456, nullptr, alarmGuard);
    Require(secondAlarm, "A second living Horde guard must be available after the interrupted cast");
    Position const towardSecond{secondAlarm->GetPositionX() + 2.0f * std::cos(secondAlarm->GetOrientation()),
        secondAlarm->GetPositionY() + 2.0f * std::sin(secondAlarm->GetOrientation()), secondAlarm->GetPositionZ() + 0.3f};
    At(map, orc, towardSecond);
    secondAlarm->AI()->UpdateAI(250);
    Require(secondAlarm->FindCurrentSpellBySpellId(SoundAlarm), "A separate witness did not start its own alarm");
    for (uint32 elapsed = 0; elapsed < 5900; elapsed += 100)
        secondAlarm->Unit::Update(100);
    Require(!orc.HasPendingTeleport(), "The native six-second alarm extracted before the cast completed");
    for (uint32 elapsed = 0; elapsed < 500 && !orc.HasPendingTeleport(); elapsed += 100)
        secondAlarm->Unit::Update(100);
    Require(!Route::FindGuide(orc) && !orc.HasAura(CoverSpell) && Route::FindGuide(human) && !human.HasPendingTeleport() &&
        orc.GetQuestObjectiveData(InsideJob, Route::Infiltrated) == 1 && !orc.GetQuestObjectiveData(InsideJob, Route::Intel),
        "A completed alarm failed to reset only the Horde encounter or granted unheard objectives");
    ArriveAtCamp(orc);
    map.RemoveAllObjectsInRemoveList();
    Open(orc, *scout);
    Require(Route::FindGuide(orc) && orc.HasAura(CoverSpell), "Khadgar did not allow a genuine retry after a finished alarm");

    sScriptMgr->OnPlayerBeforeLogout(&orc);
    Require(!Route::FindGuide(orc) && !orc.HasAura(CoverSpell) && orc.GetQuestObjectiveData(InsideJob, Route::Infiltrated) == 1,
        "Logout did not retire the private guide while preserving genuine entry credit");
    map.RemoveAllObjectsInRemoveList();
    Require(orc.GetCurrentAreaID() == scout->GetAreaId(), "The recovered player must start at the actual camp");
    map.PlayerRelocation(&orc, Entry.GetPositionX(), Entry.GetPositionY(), Entry.GetPositionZ(), Entry.GetOrientation());
    uint32 entryZone, entryArea;
    orc.GetZoneAndAreaId(entryZone, entryArea);
    Require(entryZone == orc.GetCurrentZoneID() && entryArea == Route::Compound && entryArea != orc.GetCurrentAreaID(),
        "The fixture must exercise an area-only transition in Talador");
    sScriptMgr->OnUpdate(&orc, 1000);
    Require(!Route::FindGuide(orc) && !orc.HasAura(CoverSpell), "Cover recovery ran before the native area cache was updated");
    orc.UpdateArea(entryArea);
    orc.AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    sScriptMgr->OnUpdate(&orc, 1000);
    Require(!Route::FindGuide(orc) && !orc.HasAura(CoverSpell), "An airborne player resumed the infiltration");
    orc.RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    sScriptMgr->OnUpdate(&orc, 1000);
    if (std::getenv("LEGION_BLADEFURY_RECOVERY_BASELINE"))
    {
        Require(!Route::FindGuide(orc) && !orc.HasAura(CoverSpell), "The old build unexpectedly recovered cover on area-only re-entry");
        std::cout << "EXPECTED COUNTERFACTUAL re-entry into the compound in the same zone stranded an active quest without Garona or cover\n";
        return;
    }
    Require(Route::FindGuide(orc) && orc.HasAura(CoverSpell) && orc.GetQuestObjectiveData(InsideJob, Route::Infiltrated) == 1 &&
        !orc.GetQuestObjectiveData(InsideJob, Route::Intel) && !orc.GetQuestObjectiveData(InsideJob, Route::HidingSpot),
        "Grounded area-only re-entry did not restore Garona and cover without synthesizing objectives");
    auto const recoveredGuide = Route::FindGuide(orc)->GetGUID();
    sScriptMgr->OnUpdate(&orc, 1000);
    Require(Route::FindGuide(orc) && Route::FindGuide(orc)->GetGUID() == recoveredGuide && !Route::FindGuide(visitor),
        "Repeating recovery replaced the owned guide or gave the visitor a guide");

    map.LoadGrid(IntelFloor.GetPositionX(), IntelFloor.GetPositionY());
    map.LoadGrid(HidingFloor.GetPositionX(), HidingFloor.GetPositionY());
    auto* intel = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Route::Intel, IntelSpawn));
    auto* hiding = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Route::HidingSpot, HidingSpawn));
    Require(intel && hiding && intel->GetGOInfo()->GetLockId() == 1690 && hiding->GetGOInfo()->GetLockId() == 1690,
        "Both original locked goober objects must exist at their actual quest locations");
    At(map, human, HidingFloor);
    Use(human, *hiding);
    Require(!human.isWatchingMovie() && !human.GetQuestObjectiveData(InsideJob, Route::HidingSpot), "The hiding spot opened before obtaining intel");
    At(map, visitor, IntelFloor);
    auto const initialIntelState = intel->getLootState();
    Use(visitor, *intel, true);
    Require(intel->getLootState() == initialIntelState, "An unrelated visitor activated the shared intel object");
    At(map, human, IntelFloor);
    Use(human, *intel);
    Require(human.GetQuestObjectiveData(InsideJob, Route::Intel) == 1 && !orc.GetQuestObjectiveData(InsideJob, Route::Intel),
        "Real dispatches did not grant exclusively the owner's native GO objective");
    CompleteMovie(human);
    Require(!human.GetQuestObjectiveData(InsideJob, Route::HidingSpot), "An unsolicited movie acknowledgement credited the quest");

    At(map, human, HidingFloor);
    Use(human, *hiding, true);
    Require(human.isWatchingMovie() && !human.GetQuestObjectiveData(InsideJob, Route::HidingSpot), "The hiding place failed to launch the native movie before credit");
    human.SendMovieStart(Route::Movie);
    CompleteMovie(human);
    Require(!human.GetQuestObjectiveData(InsideJob, Route::HidingSpot), "A replaced movie inherited the previous use receipt");
    Use(human, *hiding);
    Require(human.isWatchingMovie() && !human.GetQuestObjectiveData(InsideJob, Route::HidingSpot), "The real hiding place did not allow retry");
    CompleteMovie(human);
    Require(human.GetQuestStatus(InsideJob) == QUEST_STATUS_COMPLETE && human.GetQuestObjectiveData(InsideJob, Route::HidingSpot) == 1 &&
        !human.HasAura(CoverSpell) && !Route::FindGuide(human), "Real movie acknowledgement did not award once or clean up covered actors");
    CompleteMovie(human);
    Require(human.GetQuestObjectiveData(InsideJob, Route::HidingSpot) == 1, "Duplicate movie acknowledgement repeated credit");
    ArriveAtCamp(human);
    TurnIn(human, *scout);

    std::this_thread::sleep_for(std::chrono::seconds(4));
    GameTime::UpdateGameTimers();
    intel->Update(4100);
    intel->Update(100);
    At(map, orc, IntelFloor);
    Use(orc, *intel, true);
    Require(orc.GetQuestObjectiveData(InsideJob, Route::Intel) == 1, "The Horde retry could not collect the same shared dispatches");
    At(map, orc, HidingFloor);
    Use(orc, *hiding);
    Require(orc.isWatchingMovie(), "The Horde retry did not begin its own movie");
    CompleteMovie(orc);
    ArriveAtCamp(orc);
    TurnIn(orc, *scout);
    std::cout << "PASS both factions native cover, scoped Assassinate, interrupted and completed alarms, movie retry, extraction and real turn-in\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckInsideJob, false); }

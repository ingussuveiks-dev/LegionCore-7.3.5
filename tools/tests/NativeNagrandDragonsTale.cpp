#define KAIROZDORMU_TRAIL_PROBE
#define main FugitiveDragonProbeMain
#include "NativeNagrandFugitiveDragon.cpp"
#undef main

struct LoadTrailObjectivesTag
{
    using Type = void (Player::*)(PreparedQueryResult);
    friend Type Access(LoadTrailObjectivesTag);
};
template struct FixtureAccess<LoadTrailObjectivesTag, &Player::_LoadQuestStatusObjectives>;

namespace
{
constexpr uint32 Body = 86302, DiscoverySpell = 169363, Ogre = 86279, Bunny = 84725;
constexpr uint64 BodyGuid = 315880;
constexpr uint32 TemporalAnomalyVisual = 171925;
std::array<Position, 5> const TrailPoints{{
    {3579.0f, 4853.0f, 102.847f, 4.71f},
    {3579.0f, 4708.0f, 122.709f, 4.70f},
    {3542.0f, 4585.0f, 157.503f, 4.42f},
    {3478.0f, 4387.0f, 224.658f, 4.68f},
    {3574.0f, 4208.0f, 210.639f, 5.20f}
}};
Position const UnderBridge{3542.0f, 4585.0f, 111.419f, 4.42f};
Position const BodyPoint{3726.06f, 4065.42f, 216.823f, 0.0f};

void At(LootPlayer& player, Position const& location)
{
    Move(player, location);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    if (zone != player.GetCurrentZoneID() || area != player.GetCurrentAreaID())
        player.UpdateZone(zone, area);
    sScriptMgr->OnUpdate(&player, 1000);
}

void CheckCounters(Player const& player, size_t count)
{
    for (size_t i = 0; i < Trail::ClueCredits.size(); ++i)
        Require(player.GetQuestObjectiveData(Trail::DragonsTale, Trail::ClueCredits[i]) == (i < count ? 1 : 0),
            "The original clue count or sequence changed");
}

Creature* FindActorAt(Player& player, uint32 entry, Position const& site)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            creature->GetHomePosition().GetExactDist(&site) < 5.0f)
            return creature;
    return nullptr;
}

void TakeTrail(LootPlayer& player)
{
    At(player, Trail::Crossroads);
    auto* khadgar = FindActorAt(player, Trail::Khadgar, Trail::Crossroads);
    Require(khadgar, "The retained crossroads receiver did not publish");
    Accept(player, *khadgar, Trail::DragonsTale);
    Require(player.GetQuestStatus(Trail::DragonsTale) == QUEST_STATUS_INCOMPLETE, "The native trail did not start incomplete");
    CheckCounters(player, 0);
}

void CheckAmbush(LootPlayer& traveler, LootPlayer& observer, bool petFinisher)
{
    auto* ogre = PersonalActor(traveler, Ogre);
    Require(ogre && ogre->HasQuestObjectScope() && ogre->HasAura(172157) && ogre->getVictim() == &traveler,
        "The original Time-Lost Gordunni Ogre did not engage its traveler");
    At(observer, TrailPoints[3]);
    Require(!observer.canSeeOrDetect(ogre), "An unrelated bystander can see the personal ambush");
    uint32 damage = 1;
    ogre->AI()->DamageTaken(&observer, damage, DIRECT_DAMAGE);
    Require(!damage, "The ambush accepted damage from a foreign participant");
    if (petFinisher)
    {
        LootPet pet(traveler, *traveler.GetMap());
        pet.*Access(CoinPetOwner{}) = true;
        damage = ogre->GetHealth();
        ogre->AI()->DamageTaken(&pet, damage, DIRECT_DAMAGE);
        Require(damage == ogre->GetHealth(), "The eligible traveler's pet could not hit the ambush");
        pet.Kill(ogre, false);
    }
    else
    {
        ogre->LowerPlayerDamageReq(ogre->GetHealth());
        traveler.Kill(ogre, false);
    }
    Require(!ogre->IsAlive(), "The private ambush did not complete through the native kill dispatch");
    CheckCounters(traveler, 4);
    CheckCounters(observer, 0);
}

void FinishTrail(LootPlayer& traveler, LootPlayer& observer, bool petFinisher, bool legacyBaseline = false)
{
    for (size_t i = 0; i < TrailPoints.size(); ++i)
    {
        if (i == 2)
        {
            At(traveler, UnderBridge);
            CheckCounters(traveler, 2);
        }
        Position approach = TrailPoints[i];
        approach.m_positionX += 12.0f;
        At(traveler, approach);
        auto* orb = PersonalActor(traveler, Trail::ClueCredits[i]);
        Require(orb && orb->HasAura(TemporalAnomalyVisual) && orb->HasQuestObjectScope(), "A native temporal anomaly did not publish");
        CheckCounters(traveler, i);
        At(traveler, TrailPoints[i]);
        sScriptMgr->OnUpdate(&traveler, 1000);
        CheckCounters(traveler, i + 1);
        if (i == 3)
            CheckAmbush(traveler, observer, petFinisher);
    }

    Require(traveler.GetQuestStatus(Trail::DragonsTale) == QUEST_STATUS_INCOMPLETE &&
        !traveler.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit), "The fifth clue prematurely awarded discovery");

    // Reproduce a legacy completed log with five persisted clues and no body objective.
    traveler.CompleteQuest(Trail::DragonsTale);
    auto const slot = traveler.FindQuestSlot(Trail::DragonsTale);
    Require(slot < MAX_QUEST_LOG_SIZE && (traveler.GetQuestSlotState(slot) & QUEST_STATE_COMPLETE),
        "The fixture did not create an old complete log entry");
    At(traveler, Trail::Glade);
    auto* gladeKhadgar = FindActorAt(traveler, Trail::Khadgar, Trail::Glade);
    Require(gladeKhadgar && !traveler.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit),
        "The legacy entry did not reach the private questgiver without discovery");
    if (petFinisher || legacyBaseline)
        (traveler.*Access(LoadTrailObjectivesTag{}))({});
    if (!petFinisher || legacyBaseline)
        Reward(traveler, *gladeKhadgar, Trail::DragonsTale);

    if (legacyBaseline)
    {
        Require(traveler.GetQuestRewardStatus(Trail::DragonsTale), "The retained baseline did not reproduce a reward without discovery");
        std::cout << "EXPECTED COUNTERFACTUAL the native objective load retained false completion and the Glade receiver rewarded it without discovery\n";
        return;
    }
    Require(traveler.GetQuestStatus(Trail::DragonsTale) == QUEST_STATUS_INCOMPLETE &&
        !(traveler.GetQuestSlotState(slot) & QUEST_STATE_COMPLETE) && !traveler.GetQuestRewardStatus(Trail::DragonsTale) &&
        !traveler.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit), "The old trail status did not reopen without awarding progress");
    CheckCounters(traveler, TrailPoints.size());

    At(observer, BodyPoint);
    At(traveler, BodyPoint);
    Require(traveler.GetCurrentAreaID() == 7377 && sSpellMgr->GetSpellInfo(DiscoverySpell)->CheckLocation(
        traveler.GetMapId(), traveler.GetCurrentZoneID(), traveler.GetCurrentAreaID(), &traveler) == SPELL_CAST_OK,
        "The original discovery location check requires the actual Time-Lost Glade area");
    for (uint32 update = 0; update < 5 && traveler.GetQuestStatus(Trail::DragonsTale) == QUEST_STATUS_INCOMPLETE; ++update)
    {
        sScriptMgr->OnUpdate(&traveler, 100);
        Tick(traveler, 100);
    }
    auto* khadgar = FindActorAt(traveler, Trail::Khadgar, Trail::Glade);
    Require(khadgar && !observer.canSeeOrDetect(khadgar), "The private Glade receiver is missing");
    if (traveler.GetQuestStatus(Trail::DragonsTale) != QUEST_STATUS_COMPLETE)
    {
        auto* body = traveler.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(Trail::MapId, Body, BodyGuid));
        auto castFlags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DONT_REPORT_CAST_ERROR);
        std::cerr << "Discovery state=" << uint32(traveler.GetQuestStatus(Trail::DragonsTale))
            << " body nearby=" << (body && traveler.IsWithinDistInMap(body, 12.0f))
            << " body line of sight=" << (body && traveler.IsWithinLOSInMap(body))
            << " Chromie=" << bool(FindActorAt(traveler, Trail::Chromie, Trail::Glade))
            << " native cast result=" << uint32(traveler.CastSpell(BodyPoint.GetPositionX(), BodyPoint.GetPositionY(),
                BodyPoint.GetPositionZ(), DiscoverySpell, castFlags)) << '\n';
        Require(false, "The original discovery callback did not complete when the traveler approached the body");
    }
    Require(traveler.GetQuestStatus(Trail::DragonsTale) == QUEST_STATUS_COMPLETE &&
        traveler.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit) == 1, "The real body did not grant its native discovery");
    Require(!observer.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit), "A party member without the five clues received discovery");
    Require(PersonalActor(traveler, Bunny) && PersonalActor(traveler, Bunny)->HasQuestObjectScope(),
        "The original discovery conversation did not publish in the accepted quest scope");
    sScriptMgr->OnUpdate(&traveler, 1000);
    Require(traveler.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit) == 1, "Discovery was credited twice");
    (traveler.*Access(LoadTrailObjectivesTag{}))({});
    Require(traveler.GetQuestStatus(Trail::DragonsTale) == QUEST_STATUS_COMPLETE &&
        (traveler.GetQuestSlotState(slot) & QUEST_STATE_COMPLETE), "Loading objectives lost genuine trail completion");
    At(traveler, Trail::Glade);
    Reward(traveler, *khadgar, Trail::DragonsTale);
    Reward(traveler, *khadgar, Trail::DragonsTale);
    Require(traveler.GetQuestRewardStatus(Trail::DragonsTale), "Nagrand Khadgar did not reward the full trail");
    Accept(traveler, *khadgar, Trail::TarnishedBronze);
    Require(traveler.GetQuestStatus(Trail::TarnishedBronze) == QUEST_STATUS_INCOMPLETE,
        "The native combat follow-up did not open after finding Kairozdormu");
}

void CheckDragonsTale()
{
    LoadFugitiveDragon(true);
    Map draenor(Trail::MapId, 327, 0, DIFFICULTY_NONE);
    draenor.LoadGrid(BodyPoint.GetPositionX(), BodyPoint.GetPositionY());
    auto* body = draenor.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Trail::MapId, Body, BodyGuid));
    Require(body && body->HasAura(159474), "The original Kairozdormu corpse or its feign-death aura is missing");

    LootPlayer alliance(KeepSession(draenor, "Dragon's Tale Alliance"), draenor, 360004, Trail::Crossroads);
    LootPlayer horde(KeepSession(draenor, "Dragon's Tale Horde"), draenor, 360005, Trail::Crossroads);
    LootPlayer observer(KeepSession(draenor, "Dragon's Tale observer"), draenor, 360006, Trail::Crossroads);
    for (auto* player : {&alliance, &horde, &observer})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    }
    for (auto* player : {&alliance, &horde})
    {
        player->SetRewardedQuest(Trail::FugitiveDragon);
        TakeTrail(*player);
    }
    At(observer, TrailPoints[0]);
    Require(!PersonalActor(observer, Trail::ClueCredits[0]), "A bystander without the accepted quest spawned an anomaly");

#ifdef KAIROZDORMU_TRAIL_BASELINE
    for (auto const& point : TrailPoints)
        At(alliance, point);
    CheckCounters(alliance, 0);
    At(alliance, BodyPoint);
    Require(!alliance.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit),
        "The prior inputs unexpectedly granted the missing body credit");
    std::cout << "EXPECTED COUNTERFACTUAL all original clue coordinates and the original body had no progression\n";
    return;
#endif

    observer.SetRewardedQuest(Trail::FugitiveDragon);
    TakeTrail(observer);
    sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.0f);
    Group squad;
    squad.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(36206, 0);
    sGroupMgr->AddGroup(&squad);
    alliance.SetGroup(&squad, 0);
    observer.SetGroup(&squad, 0);
    struct Detach
    {
        Group& Party;
        Player& First;
        Player& Second;
        ~Detach()
        {
            First.SetGroup(nullptr, 0);
            Second.SetGroup(nullptr, 0);
            sGroupMgr->RemoveGroup(&Party);
        }
    } detach{squad, alliance, observer};

    At(alliance, TrailPoints[2]);
    CheckCounters(alliance, 0);
    At(alliance, BodyPoint);
    alliance.CastSpell(BodyPoint, DiscoverySpell, true);
    Require(!alliance.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit) && !PersonalActor(alliance, Bunny),
        "The body gave credit or conversation before the five clues");
    At(alliance, TrailPoints[0]);
    CheckCounters(alliance, 1);
    auto* original = PersonalActor(alliance, Trail::FirstClue);
    Require(original, "The first clue prematurely removed its original marker");
    auto receipt = alliance.GetQuestCancellationReceipt(Trail::DragonsTale);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = alliance.FindQuestSlot(Trail::DragonsTale);
    alliance.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(receipt->load() && original->IsQuestObjectExpired(), "Abandonment retained the prior clue scope");
    original->Update(10);
    draenor.RemoveAllObjectsInRemoveList();
    TakeTrail(alliance);
    Require(alliance.GetQuestCancellationReceipt(Trail::DragonsTale) != receipt, "Reacceptance reused a canceled scope");
    bool const legacyBaseline = std::getenv("LEGION_NAGRAND_TRAIL_RECOVERY_BASELINE") != nullptr;
    FinishTrail(alliance, observer, false, legacyBaseline);
    if (legacyBaseline)
        return;
    FinishTrail(horde, observer, true);
    Require(!observer.GetQuestObjectiveData(Trail::DragonsTale, Trail::BodyCredit), "A nearby bystander received body credit");
    std::cout << "PASS recovery at objective load and on native reward preserved the five clues and genuine completion\n";
    std::cout << "PASS both factions followed all five actual anomalies, passed the scoped ambush, found the original body and turned in\n";
}
}

#if !defined(KAIROZDORMU_BRONZE_PROBE) && !defined(KAIROZDORMU_POWER_PROBE)
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDragonsTale, false); }
#endif

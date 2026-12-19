#define NESPIRAH_CONTACT_NATIVE_SUPPORT_ONLY
#include "NativeNespirahContact.cpp"
#include "NespirahEscape.h"

namespace
{
Creature* PersonalEscapeActor(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (Creature* actor = player.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsDespawn() && !actor->IsQuestObjectExpired())
            return actor;
    return nullptr;
}

void ClickEscape(LootPlayer& player, Creature& departure)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = departure.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void UpdateEscape(LootPlayer& player, Creature& duarn, uint32 mount, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        duarn.Update(100);
        for (uint32 entry : {NespirahEscape::Voice, NespirahEscape::Erunak})
            if (Creature* actor = PersonalEscapeActor(player, entry))
                actor->Update(100);
        auto const horses = *player.GetSummonList(mount);
        for (auto const& guid : horses)
            if (Creature* horse = duarn.GetMap()->GetCreature(guid))
                horse->Update(100);
        duarn.GetMap()->MoveAllCreaturesInMoveList();
        duarn.GetMap()->RemoveAllObjectsInRemoveList();
        if (std::getenv("LEGION_NESPIRAH_TRAVEL_POINTS") && elapsed % 2000 == 0)
            if (Creature* horse = PersonalEscapeActor(player, mount))
                std::cout << "POINT ride " << elapsed << ' ' << horse->GetPositionX() << ' ' << horse->GetPositionY()
                    << ' ' << horse->GetPositionZ() << " moving=" << !horse->movespline->Finalized() << " area=" << horse->GetAreaId() << '\n';
    }
}

void CheckEscape()
{
    char const* migration = std::getenv("LEGION_NESPIRAH_ESCAPE_MIGRATION");
    LoadContact(std::getenv("LEGION_NESPIRAH_CONTACT_MIGRATION"), true, std::getenv("LEGION_NESPIRAH_QUARRY_MIGRATION"),
        std::getenv("LEGION_NESPIRAH_CAPTURE_MIGRATION"), std::getenv("LEGION_NESPIRAH_RITUAL_MIGRATION"), true, migration);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    uint32 const quest = horde ? NespirahEscape::HordeQuest : NespirahEscape::AllianceQuest;
    uint32 const mount = horde ? NespirahEscape::HordeSeahorse : NespirahEscape::AllianceSeahorse;
    auto& duarn = Actor(map, Duarn, DuarnSpawn);
    auto& departure = Actor(map, NespirahEscape::Departure, NespirahEscape::DepartureSpawn);
    auto& receiver = horde ? Actor(map, 40917, 161693) : Actor(map, 40642, 160842);
    Position standing = duarn.GetPosition();
    standing.m_positionZ += 1.f;
    LootPlayer player(KeepSession(map, "Nespirah escape listener"), map, 6601996, standing);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(horde ? 25995 : 25921);
    RefreshZone(player);
    Accept(player, duarn, quest);
    Require(player.IsActiveQuest(quest), "The native Duarn offer did not follow the real Overseer reward state");

    if (!migration)
    {
        BeginContact(player, duarn, false, 2);
        Move(player, departure.GetPosition());
        RefreshZone(player);
        ClickEscape(player, departure);
        Require(!player.GetQuestObjectiveData(quest, Duarn) && !PersonalEscapeActor(player, mount) && !player.GetVehicle(),
            "The original missing conversation or vehicle no longer reproduces");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL Duarn had no original departure choice and Swiftfin could not board a rider\n";
        return;
    }

    LootPlayer visitor(KeepSession(map, "Nespirah escape bystander"), map, 6601997, standing);
    PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
    visitor.SetLevel(82);
    RefreshZone(visitor);
    BeginContact(visitor, duarn, false, 2);

    Move(player, departure.GetPosition());
    RefreshZone(player);
    ClickEscape(player, departure);
    Require(!PersonalEscapeActor(player, mount) && !player.GetQuestObjectiveData(quest, NespirahEscape::Departure),
        "Swiftfin launched before the real Duarn dialogue");
    Move(player, standing);
    RefreshZone(player);
    BeginContact(player, duarn, true, 2);
    UpdateEscape(player, duarn, mount, 1200);
    Creature* voice = PersonalEscapeActor(player, NespirahEscape::Voice);
    Creature* erunak = PersonalEscapeActor(player, NespirahEscape::Erunak);
    Require(voice && erunak && voice->HasAura(89194) && voice->HasQuestObjectScope() && erunak->HasQuestObjectScope(),
        "The real Duarn selection failed to publish the two native private actors");
    for (Creature* actor : {voice, erunak})
        Require(actor->IsInPersonnalVisibilityList(player.GetGUID()) && !actor->CanTargetQuestObject(&visitor),
            "The two private dialogue actors must only be available to their own listener");
    Require(!player.GetQuestObjectiveData(quest, Duarn), "The first line gave early dialogue credit");

    Position away = standing;
    away.m_positionX += 35.f;
    Move(player, away);
    RefreshZone(player);
    UpdateEscape(player, duarn, mount, 800);
    Require(!PersonalEscapeActor(player, NespirahEscape::Voice) && !player.GetQuestObjectiveData(quest, Duarn),
        "Leaving the chamber retained the incomplete dialogue");
    Move(player, standing);
    RefreshZone(player);
    BeginContact(player, duarn, true, 2);
    UpdateEscape(player, duarn, mount, 1200);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Require(!player.IsActiveQuest(quest), "The native abandon packet retained the escape attempt");
    Accept(player, duarn, quest);
    UpdateEscape(player, duarn, mount, 2000);
    Require(player.IsActiveQuest(quest) && !PersonalEscapeActor(player, NespirahEscape::Voice) && !player.GetQuestObjectiveData(quest, Duarn),
        "A previous attempt's speakers progressed the newly accepted quest");
    BeginContact(player, duarn, true, 2);
    UpdateEscape(player, duarn, mount, 34000);
    Require(player.GetQuestObjectiveData(quest, Duarn) == 1 && !player.GetQuestObjectiveData(quest, NespirahEscape::Departure),
        "The complete dialogue did not award precisely its own objective");

    Move(player, departure.GetPosition());
    RefreshZone(player);
    for (uint32 elapsed = 0; elapsed < 60000; elapsed += 500)
    {
        auto* guide = PersonalEscapeActor(player, NespirahEscape::Erunak);
        if (guide && guide->GetExactDist(&departure) < 4.f)
            break;
        UpdateEscape(player, duarn, mount, 500);
    }
    erunak = PersonalEscapeActor(player, NespirahEscape::Erunak);
    Require(erunak && erunak->GetExactDist(&departure) < 4.f, "The genuine Erunak guide did not reach the seahorse departure");

    Move(visitor, departure.GetPosition());
    RefreshZone(visitor);
    ClickEscape(visitor, departure);
    Require(!PersonalEscapeActor(visitor, mount) && !visitor.GetVehicle(), "Swiftfin launched for the unaccepted bystander");
    ClickEscape(player, departure);
    UpdateEscape(player, duarn, mount, 2500);
    auto* horse = PersonalEscapeActor(player, mount);
    Require(horse && horse->GetVehicleKit() && horse->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetVehicleBase() == horse && player.GetQuestObjectiveData(quest, NespirahEscape::Departure) == 1,
        "The real Swiftfin click did not board the original faction seahorse and acknowledge the seat");
    Require(horse->IsInPersonnalVisibilityList(player.GetGUID()) && !horse->CanTargetQuestObject(&visitor),
        "The real Swiftfin vehicle leaked to the unaccepted bystander");
    player.ExitVehicle();
    UpdateEscape(player, duarn, mount, 1000);
    Require(!player.GetVehicle() && !PersonalEscapeActor(player, mount), "Early dismount left the original vehicle active");
    Require(player.movespline->Finalized(), "The native vehicle exit movement did not settle before attempting to return");
    Move(player, departure.GetPosition());
    RefreshZone(player);
    ClickEscape(player, departure);
    UpdateEscape(player, duarn, mount, 2600);
    Require(player.GetVehicleCreatureBase() == PersonalEscapeActor(player, mount) && player.GetVehicle(),
        "Interrupted travel could not be restarted at the original seahorse");
    UpdateEscape(player, duarn, mount, 55000);
    std::cout << "POINT arrival area=" << player.GetAreaId() << " receiver range=" << player.GetExactDist(&receiver) << '\n';
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player && !PersonalEscapeActor(player, mount) &&
        player.GetAreaId() == (horde ? 4970u : 4969u) &&
        player.IsWithinDistInMap(&receiver, INTERACTION_DISTANCE), "The native spline did not dismount at the actual faction receiver");
    Reward(player, receiver, quest);
    Require(player.GetQuestRewardStatus(quest), "The actual faction NPC did not reward the completed escape");
    player.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS honest dialogue, real Swiftfin click and seat, early exit retry, native spline arrival and faction reward\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEscape, false); }

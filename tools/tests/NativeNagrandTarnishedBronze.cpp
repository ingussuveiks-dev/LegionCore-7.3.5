#define KAIROZDORMU_BRONZE_PROBE
#include "NativeNagrandDragonsTale.cpp"
#include "AreaTrigger.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"

namespace
{
constexpr uint32 Spirit = 84744, SpiritCredit = 89324, RoleMenu = 16887, DragonForm = 177428;
constexpr uint32 VictorySpell = 170975, Ripples = 176464, Bomb = 88360, GreaterSands = 88366;
constexpr uint32 BreathChannel = 176470, BreathStack = 176473, Petrified = 176475;
Position const Arena{3742.f, 4070.f, 216.742f, 3.27f};
constexpr std::array<uint32, 3> RoleAuras{170940, 170989, 170990};
constexpr std::array<uint32, 3> KhadgarRoles{85591, 85591, 85616};
constexpr std::array<uint32, 3> ChromieRoles{85592, 85618, 85592};

void OpenRoleMenu(LootPlayer& player, Creature& khadgar)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = khadgar.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void SelectRole(LootPlayer& player, Creature& khadgar, uint32 role)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = khadgar.GetGUID();
    select.GossipID = RoleMenu;
    select.GossipIndex = role;
    player.GetSession()->HandleGossipSelectOption(select);
}

Creature& AcceptBronze(LootPlayer& player)
{
    player.SetRewardedQuest(Trail::DragonsTale);
    At(player, Trail::Glade);
    auto* khadgar = FindActorAt(player, Trail::Khadgar, Trail::Glade);
    Require(khadgar, "The original Glade receiver did not publish");
    Accept(player, *khadgar, Trail::TarnishedBronze);
    Require(player.GetQuestStatus(Trail::TarnishedBronze) == QUEST_STATUS_INCOMPLETE, "Glade Khadgar did not start Tarnished Bronze");
    return *khadgar;
}

Creature& BeginFight(LootPlayer& player, Creature& giver, uint32 role)
{
    SelectRole(player, giver, role);
    Require(!FindActorAt(player, Spirit, Arena), "An unsolicited role packet began the fight");
    OpenRoleMenu(player, giver);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == RoleMenu && menu.GetItem(0) && menu.GetItem(1) && menu.GetItem(2),
        "The authored role menu did not publish all three options");
    SelectRole(player, giver, 9);
    Require(!FindActorAt(player, Spirit, Arena), "An unissued role began the fight");
    SelectRole(player, giver, role);
    auto* spirit = FindActorAt(player, Spirit, Arena);
    Require(spirit && spirit->IsAIEnabled && spirit->HasQuestObjectScope() && player.HasAura(RoleAuras[role]),
        "A genuine role selection did not publish its private boss and native role aura");
    SelectRole(player, giver, role);
    Require(FindActorAt(player, Spirit, Arena) == spirit, "A repeated role selection replaced the active fight");
    return *spirit;
}

Creature* EncounterActor(LootPlayer& player, uint32 entry)
{
    for (auto const& guid : *player.GetSummonList(entry))
        if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() &&
            creature->HasQuestObjectScope() && !creature->IsQuestObjectExpired())
            return creature;
    return nullptr;
}

void TickEncounter(LootPlayer& player, Creature& spirit, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration && !spirit.IsDespawn(); elapsed += 250)
    {
        spirit.Update(250);
        Tick(player, 250);
        for (auto entry : {Bomb, GreaterSands, 88384u, 88398u, 85591u, 85592u, 85616u, 85618u})
        {
            auto const actors = *player.GetSummonList(entry);
            for (auto const& guid : actors)
                if (auto* actor = player.GetMap()->GetCreature(guid); actor && !actor->IsDespawn())
                    actor->Update(250);
        }
    }
}

Position FindCover(LootPlayer& traveler, Creature& spirit)
{
    auto& map = *traveler.GetMap();
    for (float distance = 10.f; distance < 46.f; distance += 1.f)
        for (float bearing = 0.f; bearing < 6.28f; bearing += .1f)
        {
            float const x = Arena.GetPositionX() + std::cos(bearing) * distance;
            float const y = Arena.GetPositionY() + std::sin(bearing) * distance;
            float const floor = map.GetHeight(x, y, Arena.GetPositionZ() + 2.5f, true, 6.f);
            if (floor <= INVALID_HEIGHT || std::abs(floor - Arena.GetPositionZ()) > 2.f ||
                map.GetAreaId(x, y, floor + .3f) != 7377)
                continue;
            Move(traveler, {x, y, floor, 0.f});
            if (!spirit.IsWithinLOSInMap(&traveler))
            {
                std::cout << "POINT extracted Glade cover " << x << ' ' << y << ' ' << floor << '\n';
                return traveler.GetPosition();
            }
        }
    throw std::runtime_error("No usable native rock cover was found inside the Glade arena");
}

void CheckPetrifyingBreath(LootPlayer& traveler, LootPlayer& observer, Creature& spirit, bool breathBaseline)
{
    At(traveler, Trail::Glade);
    At(observer, Trail::Glade);
    ObjectGuid const source = spirit.GetGUID();
    float const front = spirit.GetAngle(&traveler);
    spirit.SetOrientation(front + float(M_PI));
    Require(spirit.CastSpell(&spirit, BreathStack, true) == SPELL_CAST_OK && !traveler.HasAura(BreathStack, source),
        "A breath pulse reached the participant behind the dragon");

    spirit.SetOrientation(front);
    auto const cast = spirit.CastSpell(&spirit, BreathChannel, false);
    if (cast != SPELL_CAST_OK)
        throw std::runtime_error("The native dragon breath cast failed with result " + std::to_string(cast));
    uint16 highestStack = 0;
    bool channelStarted = false;
    for (uint32 elapsed = 0; elapsed < 10500 && highestStack < 5; elapsed += 250)
    {
        spirit.Unit::Update(250);
        channelStarted |= spirit.HasAura(BreathChannel);
        if (auto* stack = traveler.GetAura(BreathStack, source))
            highestStack = std::max(highestStack, stack->GetStackAmount());
        Tick(traveler, 250);
        if (highestStack < 5)
            Require(!traveler.HasAura(Petrified), "The breath petrified its target below the authored threshold");
    }
    Tick(traveler, 500);
    Require(channelStarted && highestStack == 5 && !observer.HasAura(BreathStack) && !observer.HasAura(Petrified),
        "The original breath must reach five stacks on the participant alone");
    if (breathBaseline)
    {
        Require(traveler.HasAura(BreathStack, source) && !traveler.HasAura(Petrified),
            "The retained encounter unexpectedly petrified the target");
        std::cout << "EXPECTED COUNTERFACTUAL Kairozdormu applied five native breath stacks without petrification\n";
        return;
    }
    Require(traveler.HasAura(Petrified, source) && traveler.HasUnitState(UNIT_STATE_STUNNED) &&
        !traveler.HasAura(BreathStack, source), "The fifth stack did not produce and consume the native Petrified effect");
    std::cout << "PASS the original breath petrified at five stacks and excluded the rear arc and nearby outsider\n";
}

void CheckRole(Map& map, uint32 role, LootPlayer& observer)
{
    LootPlayer traveler(KeepSession(map, "Tarnished Bronze role"), map, 360008 + role, Trail::Glade);
    PrepareVisitor(traveler, role == 1 ? RACE_ORC : RACE_HUMAN);
    traveler.SetLevel(role == 2 ? 98 : 100);
    traveler.SetMaxHealth(350000);
    traveler.SetFullHealth();
    traveler.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    auto& giver = AcceptBronze(traveler);
    At(observer, Trail::Glade);
    Group party;
    struct Detach
    {
        Group& Party;
        Player& Traveler;
        Player& Observer;
        ~Detach()
        {
            if (Party.GetGUID().IsEmpty())
                return;
            Traveler.SetGroup(nullptr, 0);
            Observer.SetGroup(nullptr, 0);
            sGroupMgr->RemoveGroup(&Party);
        }
    } detach{party, traveler, observer};
    if (role == 0)
    {
        party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(35995, 0);
        sGroupMgr->AddGroup(&party);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 74.f);
        for (auto* player : {&traveler, &observer})
        {
            player->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
    }
    OpenRoleMenu(observer, giver);
    SelectRole(observer, giver, role);
    Require(!FindActorAt(observer, Spirit, Arena), "A different player started another owner's role");

#ifdef KAIROZDORMU_BRONZE_BASELINE
    OpenRoleMenu(traveler, giver);
    Require(traveler.PlayerTalkClass->GetGossipMenu().GetMenuId() != RoleMenu,
        "The old executable unexpectedly opened the authored role menu");
    SelectRole(traveler, giver, role);
    Require(!FindActorAt(traveler, Spirit, Arena), "The old executable unexpectedly started the encounter");
    std::cout << "EXPECTED COUNTERFACTUAL the native Glade Khadgar offered no combat choice\n";
    return;
#endif

    Creature& spirit = BeginFight(traveler, giver, role);
    auto* khadgar = PersonalActor(traveler, KhadgarRoles[role]);
    auto* chromie = PersonalActor(traveler, ChromieRoles[role]);
    Require(khadgar && chromie && khadgar->GetQuestObjectScope().lock() == spirit.GetQuestObjectScope().lock() &&
        chromie->GetQuestObjectScope().lock() == spirit.GetQuestObjectScope().lock(), "The real role companions are missing");
    Require(!observer.canSeeOrDetect(&spirit) && !observer.canSeeOrDetect(khadgar) && !observer.canSeeOrDetect(chromie),
        "A nearby owner saw another accepted attempt's combatants");
    traveler.CastSpell(&traveler, VictorySpell, true);
    Require(!traveler.GetQuestObjectiveData(Trail::TarnishedBronze, SpiritCredit), "A cast without a real death can award the quest");
    auto const initialHealth = spirit.GetHealth();
    Require(initialHealth == 3424890, "The spirit inherited the wrong era's health multiplier");
    std::cout << "POINT spirit and companions' native health " << initialHealth << ' ' << khadgar->GetHealth()
        << ' ' << chromie->GetHealth() << '\n';
    traveler.DealDamage(&spirit, uint32(initialHealth));
    Require(spirit.GetHealth() == initialHealth, "An opening hit raced the spirit's introduction");
    TickEncounter(traveler, spirit, 9500);
    auto* elemental = EncounterActor(traveler, 88398);
    auto* tank = role == 2 ? static_cast<Unit*>(&traveler) : elemental;
    Require(spirit.getVictim() == tank, "Kairoz did not engage the selected tank");
    observer.DealDamage(&spirit, uint32(initialHealth));
    Require(spirit.GetHealth() == initialHealth, "A foreign player could damage the private spirit");
    Require(!observer.HasAura(RoleAuras[role]), "A foreign player received the native role aura");

    if (role == 0)
    {
        TickEncounter(traveler, spirit, 16000);
        auto* field = spirit.GetAreaObject(176461);
        Require(field && field->HasQuestObjectScope() && !observer.canSeeOrDetect(field),
            "The original Stinging Sands area trigger did not publish privately");
        At(traveler, field->GetPosition());
        At(observer, field->GetPosition());
        field->Update(200);
        Require(traveler.HasAura(176119, spirit.GetGUID()) && !observer.HasAura(176119, spirit.GetGUID()),
            "The original field did not affect just its encounter");
        Position clear = field->GetPosition();
        clear.m_positionY += 7.f;
        At(traveler, clear);
        field->Update(200);
        Require(!traveler.HasAura(176119, spirit.GetGUID()), "Stinging Sands remained after leaving the field");
        TickEncounter(traveler, spirit, 16000);
        Require(EncounterActor(traveler, Bomb) && EncounterActor(traveler, GreaterSands),
            "The first phase did not publish its time bombs and sand elementals");
        auto* bomb = EncounterActor(traveler, Bomb);
        auto const bombHealth = bomb->GetHealth();
        observer.DealDamage(bomb, uint32(bombHealth));
        Require(bomb->GetHealth() == bombHealth, "A foreign attacker altered the bomb's lifetime");
        traveler.DealDamage(bomb, uint32(bombHealth));
        Require(bomb->GetHealth() == bombHealth, "A physical hit destroyed the bomb instead of lifting it");
    }

    auto const beforeStrike = spirit.GetHealth();
    traveler.DealDamage(&spirit, uint32(beforeStrike * 2));
    Require(spirit.IsAlive() && spirit.GetHealthPct() <= 50.1f &&
        !traveler.GetQuestObjectiveData(Trail::TarnishedBronze, SpiritCredit), "A scaled one-hit attack skipped the dragon phase");
    TickEncounter(traveler, spirit, 7000);
    Require(spirit.HasAura(DragonForm), "The native dragon transformation was not acknowledged");
    if (role == 2)
    {
        bool const breathBaseline = std::getenv("LEGION_NAGRAND_BRONZE_BREATH_BASELINE") != nullptr;
        CheckPetrifyingBreath(traveler, observer, spirit, breathBaseline);
        if (breathBaseline)
            return;
    }
    if (role == 1)
    {
        auto const cover = FindCover(traveler, spirit);
        At(traveler, cover);
        auto const health = traveler.GetHealth();
        Require(spirit.CastSpell(&spirit, Ripples, true) == SPELL_CAST_OK && traveler.GetHealth() == health,
            "The native Ripples area cast reached a player behind an extracted rock");
        At(traveler, Trail::Glade);
        Require(spirit.IsWithinLOSInMap(&traveler), "Expected an exposed position in the actual clearing");
        Require(spirit.CastSpell(&spirit, Ripples, true) == SPELL_CAST_OK && traveler.GetHealth() < health &&
            traveler.IsAlive(), "The same Ripples spell did not damage the exposed player");
        traveler.SetFullHealth();
    }
    if (role == 1)
    {
        LootPet pet(traveler, map);
        pet.*Access(CoinPetOwner{}) = true;
        Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &traveler, "The pet's native owner could not be resolved");
        pet.DealDamage(&spirit, uint32(spirit.GetHealth() * 2));
    }
    else
        traveler.DealDamage(&spirit, uint32(spirit.GetHealth() * 2));
    Require(!spirit.IsAlive() && traveler.GetQuestStatus(Trail::TarnishedBronze) == QUEST_STATUS_COMPLETE &&
        traveler.GetQuestObjectiveData(Trail::TarnishedBronze, SpiritCredit) == 1 &&
        !observer.GetQuestObjectiveData(Trail::TarnishedBronze, SpiritCredit), "The transformed boss death did not credit exactly its owner");
    Require(!traveler.HasAura(RoleAuras[role]), "A completed attempt retained the role aura");
    Require(!traveler.HasAura(BreathStack, spirit.GetGUID()) && !traveler.HasAura(Petrified, spirit.GetGUID()),
        "A completed attempt retained the defeated spirit's breath effects");
    At(traveler, Trail::Glade);
    auto* receiver = FindActorAt(traveler, Trail::Khadgar, Trail::Glade);
    Require(receiver && receiver != &giver, "The authentic Glade receiver did not return after combat");
    Reward(traveler, *receiver, Trail::TarnishedBronze);
    Require(traveler.GetQuestRewardStatus(Trail::TarnishedBronze), "Khadgar did not reward the actual victory");
    if (role == 2)
    {
        Accept(traveler, *receiver, Trail::PowerUnleashed);
        Require(!traveler.IsActiveQuest(Trail::PowerUnleashed), "The level 100 follow-up opened at 98");
        traveler.SetLevel(100);
    }
    Accept(traveler, *receiver, Trail::PowerUnleashed);
    Require(traveler.IsActiveQuest(Trail::PowerUnleashed), "Power Unleashed did not open after the combat reward");
    std::cout << "PASS native Tarnished Bronze role " << role << " completed and unlocked Power Unleashed\n";
}

void CheckFailedAttempts(Map& map)
{
    LootPlayer traveler(KeepSession(map, "Tarnished Bronze retry"), map, 360011, Trail::Glade);
    PrepareVisitor(traveler, RACE_HUMAN);
    traveler.SetLevel(100);
    traveler.SetMaxHealth(350000);
    traveler.SetFullHealth();
    auto& first = BeginFight(traveler, AcceptBronze(traveler), 0);
    auto receipt = traveler.GetQuestCancellationReceipt(Trail::TarnishedBronze);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = traveler.FindQuestSlot(Trail::TarnishedBronze);
    traveler.GetSession()->HandleQuestLogRemoveQuest(abandon);
    first.Update(100);
    map.RemoveAllObjectsInRemoveList();
    sScriptMgr->OnUpdate(&traveler, 100);
    Require(receipt->load() && !traveler.HasAura(RoleAuras[0]) &&
        !FindActorAt(traveler, Spirit, Arena), "Abandonment retained an active fight or role aura");
    auto& second = BeginFight(traveler, AcceptBronze(traveler), 1);
    Require(traveler.GetQuestCancellationReceipt(Trail::TarnishedBronze) != receipt, "Reaccepted fight reused the canceled scope");
    At(traveler, Trail::Crossroads);
    if (!second.IsDespawn() || traveler.HasAura(RoleAuras[1]))
        std::cerr << "Departure aura=" << traveler.HasAura(RoleAuras[1]) << " despawn=" << second.IsDespawn()
            << " distance=" << traveler.GetExactDist(&Arena) << " active=" << traveler.IsActiveQuest(Trail::TarnishedBronze)
            << " scope expired=" << second.IsQuestObjectExpired() << " AI=" << second.IsAIEnabled << '\n';
    Require(second.IsDespawn() && !traveler.HasAura(RoleAuras[1]) && !traveler.GetQuestObjectiveData(Trail::TarnishedBronze, SpiritCredit),
        "Leaving the fight retained the phase or awarded credit");
    map.RemoveAllObjectsInRemoveList();
    At(traveler, Trail::Glade);
    auto* giver = FindActorAt(traveler, Trail::Khadgar, Trail::Glade);
    if (!giver)
    {
        std::cerr << "Return state=" << uint32(traveler.GetQuestStatus(Trail::TarnishedBronze))
            << " alive=" << traveler.IsAlive() << " in world=" << traveler.IsInWorld()
            << " trail rewarded=" << traveler.GetQuestRewardStatus(Trail::DragonsTale)
            << " follow-up rewarded=" << traveler.GetQuestRewardStatus(Trail::PowerUnleashed)
            << " distance=" << traveler.GetExactDist(&Trail::Glade)
            << " arena spirit=" << bool(FindActorAt(traveler, Spirit, Arena)) << '\n';
        Require(false, "Returning after a canceled attempt did not restore the role menu");
    }
    auto& third = BeginFight(traveler, *giver, 2);
    auto* guide = PersonalActor(traveler, ChromieRoles[2]);
    TickEncounter(traveler, third, 9000);
    Require(guide && guide->IsAlive(), "The intended healer is missing before the failed-fight check");
    third.Kill(guide, false);
    third.Update(100);
    Require(!traveler.HasAura(RoleAuras[2]) && traveler.GetQuestStatus(Trail::TarnishedBronze) == QUEST_STATUS_INCOMPLETE &&
        !FindActorAt(traveler, Spirit, Arena), "Companion death did not cancel the battle without credit");
    At(traveler, Trail::Glade);
    giver = FindActorAt(traveler, Trail::Khadgar, Trail::Glade);
    Require(giver, "The Glade role giver is missing after the real companion death");
    BeginFight(traveler, *giver, 2);
    sScriptMgr->OnPlayerBeforeLogout(&traveler);
    Require(!traveler.HasAura(RoleAuras[2]) && !FindActorAt(traveler, Spirit, Arena),
        "Logout retained the transient combat role or boss");
    std::cout << "PASS abandonment, departure, companion death and logout restored a clean retry\n";
}

void CheckBronze()
{
    LoadFugitiveDragon(true);
    sObjectMgr->LoadNPCText();
    sQuestDataStore->LoadPointsOfInterest();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    VMAP::VMapFactory::createOrGetVMapManager()->setEnableLineOfSightCalc(true);
    Map draenor(Trail::MapId, 327, 0, DIFFICULTY_NONE);
    draenor.LoadGrid(Arena.GetPositionX(), Arena.GetPositionY());
    LootPlayer observer(KeepSession(draenor, "Tarnished Bronze independent owner"), draenor, 360012, Trail::Glade);
    PrepareVisitor(observer, RACE_HUMAN);
    observer.SetLevel(100);
    AcceptBronze(observer);
    CheckRole(draenor, 0, observer);
#ifndef KAIROZDORMU_BRONZE_BASELINE
    CheckRole(draenor, 1, observer);
    CheckRole(draenor, 2, observer);
    if (std::getenv("LEGION_NAGRAND_BRONZE_BREATH_BASELINE"))
        return;
    CheckFailedAttempts(draenor);
#endif
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBronze, false); }

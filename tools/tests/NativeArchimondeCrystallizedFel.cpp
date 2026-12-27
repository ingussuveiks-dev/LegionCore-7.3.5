#define main RetainedDarknessMain
#include "NativeDarknessIncarnate.cpp"
#undef main
#include "DraenorRingInfusion.h"
#include "SpellPackets.h"

struct FelQuestResetTag { using Type = time_t World::*; friend Type Access(FelQuestResetTag); };
template struct FixtureAccess<FelQuestResetTag, &World::m_NextWeeklyReset>;
struct FelReceiptLoadTag { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(FelReceiptLoadTag); };
template struct FixtureAccess<FelReceiptLoadTag, &Player::_LoadLootCooldown>;

namespace
{
constexpr uint32 FelCrystal = DraenorRingInfusion::Crystal;
constexpr uint32 FelReceipt = DraenorRingInfusion::SpellId;
constexpr uint32 FirstFelPlayer = 361040;

void GiveFelRing(LootPlayer& player, uint32 entry, uint32 ceremony)
{
    RequireChaos(player.AddItem(entry, 1), "Could not store a real legendary ring for the fixture");
    auto* ring = player.GetItemByEntry(entry);
    RequireChaos(ring != nullptr, "The original legendary ring must exist");
    ring->SetBinding(true);
    if (ceremony)
        player.SetRewardedQuest(ceremony);
}

void ReloadFelReceipt(LootPlayer& player)
{
    player.ResetLootCooldown();
    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_PLAYER_LOOTCOOLDOWN);
    statement->setUInt64(0, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&](PreparedQueryResult rows)
    {
        (player.*Access(FelReceiptLoadTag{}))(std::move(rows));
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        RequireChaos(std::chrono::steady_clock::now() < deadline, "The native loot receipt query did not finish");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void CheckFelRaid()
{
    if (std::getenv("LEGION_ARCHIMONDE_RETAINED_DARKNESS"))
    {
        CheckDarknessIncarnate();
        return;
    }
    bool const baseline = std::getenv("LEGION_ARCHIMONDE_FEL_BASELINE") != nullptr;
    LoadChaosTomes(false, false, false, true);
    time_t const weeklyReset = GameTime::GetGameTime() + 5 * DAY;
    sWorld->*Access(FelQuestResetTag{}) = weeklyReset;
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361040000);
    Map city(1, 320, 0, DIFFICULTY_NONE);
    Position const cityHome{1147.14f, -4418.26f, 19.09f};
    LootPlayer leader(KeepSession(city, "Archimonde ring owner"), city, FirstFelPlayer, cityHome);
    LootPlayer member(KeepSession(city, "Archimonde banked ring owner"), city, FirstFelPlayer + 1, cityHome);
    LootPlayer late(KeepSession(city, "Archimonde late ceremony"), city, FirstFelPlayer + 2, cityHome);
    LootPlayer ringless(KeepSession(city, "Archimonde no ring"), city, FirstFelPlayer + 3, cityHome);
    LootPlayer outsider(KeepSession(city, "Archimonde untapped owner"), city, FirstFelPlayer + 4, cityHome);
    LootPlayer heroic(KeepSession(city, "Archimonde fresh Heroic owner"), city, FirstFelPlayer + 5, cityHome);
    LootPlayer mythic(KeepSession(city, "Archimonde fresh Mythic owner"), city, FirstFelPlayer + 6, cityHome);
    std::array<LootPlayer*, 7> players{&leader, &member, &late, &ringless, &outsider, &heroic, &mythic};
    for (auto* player : players)
    {
        PrepareHighmaul(*player, player == &member ? RACE_ORC : RACE_HUMAN);
        player->GetSession()->SetServerControlledPlayer();
    }
    GiveFelRing(leader, 124634, LightBeWithYou);
    GiveFelRing(member, 124637, DraenorsBlessing);
    GiveFelRing(late, 124635, 0);
    GiveFelRing(outsider, 124636, LightBeWithYou);
    GiveFelRing(heroic, 124638, LightBeWithYou);
    GiveFelRing(mythic, 124637, LightBeWithYou);
    ringless.SetRewardedQuest(LightBeWithYou);
    auto* bankRing = member.GetItemByEntry(124637);
    member.SwapItem(bankRing->GetPos(), uint16(INVENTORY_SLOT_BAG_0 << 8 | BANK_SLOT_ITEM_START));
    RequireChaos(!member.GetItemByEntry(124637) && member.GetItemByEntry(124637, true) == bankRing,
        "The genuine banked ring must be in the actual bank slot");
    leader.AddQuest(sQuestDataStore->GetQuestTemplate(Darkness), nullptr);

    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(FirstFelPlayer, 0);
    sGroupMgr->AddGroup(&party);
    party.ConvertToRaid(false);
    auto detach = Trinity::make_unique_ptr_with_deleter(&party, [&players](Group* group) {
        for (auto* player : players)
            player->SetGroup(nullptr, 0);
        sGroupMgr->RemoveGroup(group);
    });
    for (auto* player : players)
    {
        if (player == &outsider)
            continue;
        player->SetGroup(&party, 0);
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
    }

    MapInstanced host(CitadelMap, 320);
    uint32 instance = FirstFelPlayer * 10;
    auto kill = [&](Difficulty mode, std::span<LootPlayer*> present, bool pet, auto check) {
        InstanceMap raid(CitadelMap, 320, ++instance, mode, &host);
        auto* save = sInstanceSaveMgr->AddInstanceSave(CitadelMap, instance, mode, 0, {}, 0, true, true);
        RequireChaos(save != nullptr, "Missing a private Archimonde encounter save");
        raid.CreateInstanceData(save);
        RaidVisit visit{raid, city, cityHome, present};
        auto const* placement = sObjectMgr->GetCreatureData(Archimonde.Spawn);
        RequireChaos(placement && placement->mapid == CitadelMap, "Missing the authentic Archimonde spawn");
        raid.LoadGrid(placement->posX, placement->posY);
        for (auto* player : present)
            Visit(*player, raid, Location(*placement));
        if (!pet)
        {
            check(DefeatBoss(leader, raid, Archimonde));
            return;
        }

        auto* boss = leader.FindNearestCreature(Archimonde.Entry, 15.f);
        RequireChaos(boss && boss->IsAlive() && boss->GetDBTableGUIDLow() == Archimonde.Spawn, "Missing the authentic live pet target");
        boss->SetLootRecipient(&leader);
        boss->LowerPlayerDamageReq(boss->GetHealth());
        LootPet guardian(leader, raid);
        guardian.*Access(CoinPetOwner{}) = true;
        RequireChaos(guardian.GetCharmerOrOwnerPlayerOrPlayerItself() == &leader, "Missing pet ownership");
        guardian.Kill(boss, false);
        auto const* record = sDungeonEncounterStore.LookupEntry(Archimonde.Encounter);
        RequireChaos(!boss->IsAlive() && record && (raid.GetInstanceScript()->GetCompletedEncounterMask() & (1u << record->Bit)),
            "The pet's final blow did not reach native Archimonde completion");
        check(*boss);
    };

    party.SetLootMethod(PERSONAL_LOOT);
    std::span const firstGroup = std::span(players).first<5>();
    auto noCrystal = [](LootPlayer& player, Creature& boss) { return !ContainsQuestLoot(player, boss, FelCrystal); };
    auto hasReceipt = [](LootPlayer& player) { return player.IsPlayerLootCooldown(FelReceipt, TYPE_SPELL, DIFFICULTY_NONE); };
    kill(DIFFICULTY_LFR_RAID, firstGroup, false, [&](Creature& boss) {
        for (auto* player : firstGroup)
            RequireChaos(noCrystal(*player, boss) && !hasReceipt(*player), "Raid Finder offered or blocked the crystal");
    });
    kill(DIFFICULTY_NORMAL_RAID, firstGroup, true, [&](Creature& boss) {
        RequireChaos(noCrystal(late, boss) && noCrystal(ringless, boss) && noCrystal(outsider, boss),
            "A character without both prerequisites or an untapped visitor received a crystal");
        if (baseline)
        {
            RequireChaos(noCrystal(leader, boss) && noCrystal(member, boss), "The old executable unexpectedly granted crystals");
            return;
        }
        RequireChaos(!leader.GetQuestRewardStatus(Darkness) && !leader.GetItemCount(FelCrystal),
            "The item must be available on the corpse before Darkness Incarnate is turned in");
        RequireChaos(ContainsQuestLoot(leader, boss, FelCrystal, true, true) && ContainsQuestLoot(member, boss, FelCrystal, true),
            "Either real owner lost their separate personal slot, including retry after full bags");
        RequireChaos(leader.GetItemCount(FelCrystal) == 1 && member.GetItemCount(FelCrystal) == 1 &&
            noCrystal(leader, boss) && noCrystal(member, boss), "The corpse paid a wrong quantity or permitted a duplicate");
    });
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL the genuine Normal kill had no Crystallized Fel for qualified ring owners\n";
        return;
    }

    leader.ResetLootCooldown(true);
    RequireChaos(hasReceipt(leader), "The instance reset cleared a still-active weekly quest receipt");
    ReloadFelReceipt(leader);
    RequireChaos(hasReceipt(leader) && hasReceipt(late) && !hasReceipt(outsider), "The weekly receipt lost its kill snapshot or tap admission");
    late.SetRewardedQuest(LightBeWithYou);

    party.SetLootMethod(MASTER_LOOT);
    kill(DIFFICULTY_HEROIC_RAID, std::span(players).first<6>(), false, [&](Creature& boss) {
        RequireChaos(noCrystal(leader, boss) && noCrystal(member, boss) && noCrystal(late, boss),
            "A difficulty change or late ceremony reopened the weekly crystal");
        RequireChaos(ContainsQuestLoot(heroic, boss, FelCrystal, true) && heroic.GetItemCount(FelCrystal) == 1,
            "A newly eligible Heroic player could not claim their personal crystal under master loot");
    });
    party.SetLootMethod(PERSONAL_LOOT);
    kill(DIFFICULTY_MYTHIC_RAID, players, false, [&](Creature& boss) {
        RequireChaos(noCrystal(heroic, boss) && ContainsQuestLoot(mythic, boss, FelCrystal, true) && mythic.GetItemCount(FelCrystal) == 1,
            "A new Mythic participant and a saved Heroic player did not get different personal results");
    });

    CharacterDatabase.DirectPExecute("UPDATE character_loot_cooldown SET respawnTime=%u WHERE guid=%u AND type=%u AND entry=%u AND difficultyID=0",
        uint32(GameTime::GetGameTime() - 1), FirstFelPlayer, uint32(TYPE_SPELL), FelReceipt);
    ReloadFelReceipt(leader);
    RequireChaos(!hasReceipt(leader), "The native loader still applied the expired receipt");
    sWorld->*Access(FelQuestResetTag{}) = weeklyReset + WEEK;
    kill(DIFFICULTY_NORMAL_RAID, firstGroup, false, [&](Creature& boss) {
        RequireChaos(ContainsQuestLoot(leader, boss, FelCrystal, true) && leader.GetItemCount(FelCrystal) == 2 && noCrystal(member, boss),
            "The next weekly period did not reopen only the expired participant");
    });

    Item* crystal = leader.GetItemByEntry(FelCrystal);
    auto* ring = leader.GetItemByEntry(124634);
    RequireChaos(crystal && ring && ring->GetItemLevel() == 735, "Missing the looted crystal or its original ring target");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = crystal->GetGUID();
    use.bagIndex = crystal->GetBagSlot();
    use.slot = crystal->GetSlot();
    use.Cast.SpellID = FelReceipt;
    use.Cast.Target.Flags = TARGET_FLAG_ITEM;
    use.Cast.Target.Item = ring->GetGUID();
    leader.SetMovedUnit(&leader);
    leader.GetSession()->HandleUseItemOpcode(use);
    Tick(leader, 7000);
    RequireChaos(ring->GetItemLevel() == 738 && leader.GetItemCount(FelCrystal) == 1 && hasReceipt(leader),
        "Using an actual raid crystal did not upgrade its target or retain the drop lockout");
    std::cout << "PASS crystal from the real encounter upgrades its owner ring through native item use\n";
    std::cout << "PASS original Archimonde in four modes, pet owner, personal and master loot, inventory retry and persisted weekly receipt\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFelRaid, false); }

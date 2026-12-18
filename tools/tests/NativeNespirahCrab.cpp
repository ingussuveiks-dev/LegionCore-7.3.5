#define NESPIRAH_CONTACT_NATIVE_SUPPORT_ONLY
#include "NativeNespirahContact.cpp"

namespace
{
constexpr uint32 AllianceCapture = 25909;
constexpr uint32 HordeCapture = 25989;
constexpr uint32 Crab = 41520;
constexpr uint32 CrabItem = 56182;
constexpr uint32 Net = 56184;
constexpr uint32 ThrowNet = 77682;

void UseQuarryItem(LootPlayer& player, uint32 itemId, uint32 spell, WorldObject* target = nullptr)
{
    auto* item = player.GetItemByEntry(itemId);
    Require(item, "The provided Nespirah quest item is missing from the player's bags");
    auto const* info = sSpellMgr->GetSpellInfo(spell);
    player.RemoveSpellCooldown(spell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = spell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, spell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    if (target)
    {
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = target->GetGUID();
    }
    player.GetSession()->HandleUseItemOpcode(use);
    for (uint32 elapsed = 0; elapsed < 2100; elapsed += 100)
        player.Unit::Update(100);
}

void ClickCrab(LootPlayer& player, Creature& crab)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = crab.GetGUID();
    player.GetSession()->HandleSpellClick(click);
    for (uint32 elapsed = 0; elapsed < 1200; elapsed += 100)
    {
        player.Unit::Update(100);
        crab.Update(100);
    }
}

void CheckCrabCapture(LootPlayer& player, Creature& duarn, bool fixed, bool horde)
{
    auto& map = *player.GetMap();
    auto& crab = Actor(map, Crab, 160685);
    auto const quest = horde ? HordeCapture : AllianceCapture;
    Move(player, crab.GetPosition());
    RefreshZone(player);
    ClickCrab(player, crab);
    if (!fixed)
    {
        Require(player.HasItemCount(CrabItem), "The original click must reproduce a pickup without the quest and the net");
        std::cout << "EXPECTED COUNTERFACTUAL a raw native click granted the real crab item before the quest or net\n";
        return;
    }
    Require(!player.HasItemCount(CrabItem) && !crab.IsDespawn(), "A player without the accepted quest and net consumed a wild crab");

    LootPlayer visitor(KeepSession(map, "Nespirah competing capturer"), map, 6601997, duarn.GetPosition());
    PrepareVisitor(visitor, horde ? RACE_ORC : RACE_HUMAN);
    visitor.SetLevel(82);
    for (LootPlayer* capturer : {&player, &visitor})
    {
        capturer->SetRewardedQuest(SlaveLabor);
        capturer->SetRewardedQuest(StickItToThem);
        Move(*capturer, duarn.GetPosition());
        RefreshZone(*capturer);
        Accept(*capturer, duarn, quest);
        Require(capturer->IsActiveQuest(quest) && capturer->HasItemCount(Net), "Duarn did not provide the native net for the faction capture quest");
        Move(*capturer, crab.GetPosition());
        RefreshZone(*capturer);
    }

    ClickCrab(player, crab);
    Require(!player.HasItemCount(CrabItem) && !crab.IsDespawn(), "An accepted quest bypassed the actual net");
    UseQuarryItem(player, Net, ThrowNet, &crab);
    Require(crab.HasAura(ThrowNet, player.GetGUID()) && crab.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "The original net never opened manual pickup on its real target");
    ClickCrab(visitor, crab);
    UseQuarryItem(visitor, Net, ThrowNet, &crab);
    Require(!visitor.HasItemCount(CrabItem) && !crab.HasAura(ThrowNet, visitor.GetGUID()) && crab.HasAura(ThrowNet, player.GetGUID()),
        "A second eligible player stole or replaced an active capture");

    Move(player, duarn.GetPosition());
    RefreshZone(player);
    ClickCrab(player, crab);
    Require(!player.HasItemCount(CrabItem) && !crab.IsDespawn(), "The caster could take their crab across the chamber");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Accept(player, duarn, quest);
    Require(player.IsActiveQuest(quest), "Duarn did not admit a fresh crab attempt after abandonment");
    Move(player, crab.GetPosition());
    RefreshZone(player);
    ClickCrab(player, crab);
    Require(!player.HasItemCount(CrabItem) && !crab.IsDespawn(), "An old net counted for the new quest attempt");

    uint8 filledSlot = 0;
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
        if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemPosCountVec position;
            Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, position, 2589, 200) == EQUIP_ERR_OK &&
                player.StoreNewItem(position, 2589, true), "The native crab probe could not fill a bag slot");
            filledSlot = slot;
        }
    Require(filledSlot, "The full-bag check did not establish a native backpack");
    UseQuarryItem(player, Net, ThrowNet, &crab);
    Require(crab.HasAura(ThrowNet, player.GetGUID()), "The fresh attempt did not apply the original net");
    ClickCrab(player, crab);
    Require(!player.HasItemCount(CrabItem) && !crab.IsDespawn() && crab.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "A failed inventory store consumed or lost the captured crab");
    player.DestroyItem(INVENTORY_SLOT_BAG_0, filledSlot, true);
    player.RemoveSpellCooldown(77684);
    ClickCrab(player, crab);
    Require(player.GetItemCount(CrabItem) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "Manual retry did not store the actual native crab item exactly once");
    ClickCrab(player, crab);
    Require(player.GetItemCount(CrabItem) == 1, "A second selection duplicated the caught crab");
    Move(player, duarn.GetPosition());
    RefreshZone(player);
    Reward(player, duarn, quest);
    Require(player.GetQuestRewardStatus(quest), "Duarn did not accept the actual captured crab");
    Accept(player, duarn, horde ? 25990 : 25916);
    Require(player.IsActiveQuest(horde ? 25990 : 25916), "The true capture reward did not unlock the original Breaking Through offer");

    auto& expiryCrab = Actor(map, Crab, 160686);
    Move(visitor, expiryCrab.GetPosition());
    RefreshZone(visitor);
    UseQuarryItem(visitor, Net, ThrowNet, &expiryCrab);
    Require(expiryCrab.HasAura(ThrowNet, visitor.GetGUID()), "The second original crab did not receive the visitor's net");
    for (uint32 elapsed = 0; elapsed < 16000; elapsed += 100)
    {
        visitor.Unit::Update(100);
        expiryCrab.Update(100);
    }
    ClickCrab(visitor, expiryCrab);
    Require(!visitor.HasItemCount(CrabItem) && !expiryCrab.IsDespawn() && !expiryCrab.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "An expired net left a crab available for pickup");
    UseQuarryItem(visitor, Net, ThrowNet, &expiryCrab);
    ClickCrab(visitor, expiryCrab);
    Require(visitor.GetItemCount(CrabItem) == 1, "A wild crab could not be caught again after the net expired");
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS actual native net, owned and nearby pickup, cancelled and expired nets, full-bag retry, Duarn reward and Breaking Through admission\n";
}

void CheckCrab()
{
    char const* prior = std::getenv("LEGION_NESPIRAH_CONTACT_MIGRATION");
    char const* quarry = std::getenv("LEGION_NESPIRAH_QUARRY_MIGRATION");
    char const* capture = std::getenv("LEGION_NESPIRAH_CAPTURE_MIGRATION");
    bool const fixed = capture && *capture;
    Require(prior && *prior, "The crab probe requires the previously deployed Making Contact data");
    LoadContact(prior, true, quarry && *quarry ? quarry : nullptr, fixed ? capture : nullptr);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    auto& duarn = Actor(map, Duarn, 160680);
    bool const horde = std::getenv("LEGION_NESPIRAH_HORDE") != nullptr;
    LootPlayer player(KeepSession(map, "Nespirah crab"), map, 6601996, duarn.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(82);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(QuestId);
    CheckCrabCapture(player, duarn, fixed, horde);
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCrab, false); }

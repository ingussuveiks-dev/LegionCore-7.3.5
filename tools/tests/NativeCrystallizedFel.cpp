#define HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
#include "NativeHighmaulRingLoot.cpp"
#undef HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
#include "DraenorRingInfusion.h"
#include "SpellPackets.h"

namespace
{
using namespace DraenorRingInfusion;

constexpr uint32 OlderRing = 118300;
constexpr uint32 FirstCharacter = 402570;

void StartInfusion(LootPlayer& player, ObjectGuid target)
{
    Item* crystal = player.GetItemByEntry(Crystal);
    Require(crystal, "The fixture lacks a real Crystallized Fel item");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = crystal->GetGUID();
    use.bagIndex = crystal->GetBagSlot();
    use.slot = crystal->GetSlot();
    use.Cast.SpellID = SpellId;
    if (target)
    {
        use.Cast.Target.Flags = TARGET_FLAG_ITEM;
        use.Cast.Target.Item = target;
    }
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
}

void Infuse(LootPlayer& player, ObjectGuid target)
{
    StartInfusion(player, target);
    Tick(player, 7000);
}

Item& CarryBoundRing(LootPlayer& player, uint32 entry)
{
    Require(player.AddItem(entry, 1), "Could not store the original ring");
    auto* ring = player.GetItemByEntry(entry);
    Require(ring, "The original ring did not reach inventory");
    ring->SetBinding(true);
    return *ring;
}

void VerifyBonuses(Item const& ring, uint32 expectedBonus)
{
    auto const& bonuses = ring.GetDynamicValues(ITEM_DYNAMIC_FIELD_BONUS_LIST_IDS);
    Require(std::count_if(bonuses.begin(), bonuses.end(), [](uint32 bonus) {
            return bonus >= BaseBonus && bonus <= FinalBonus;
        }) == 1 && std::find(bonuses.begin(), bonuses.end(), expectedBonus) != bonuses.end(),
        "The original ring does not have exactly one correct upgrade bonus");
}

void CheckInfusion()
{
    bool const baseline = std::getenv("LEGION_CRYSTALLIZED_FEL_BASELINE") != nullptr;
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original item interaction strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Player, FirstCharacter + 2);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402570000);

    auto const* native = sSpellMgr->GetSpellInfo(SpellId);
    auto const* crystal = sObjectMgr->GetItemTemplate(Crystal);
    Require(crystal && crystal->Effects.size() == 1 && crystal->Effects.front()->SpellID == SpellId &&
        crystal->Effects.front()->Charges == -1 && native && (native->GetExplicitTargetMask() & TARGET_FLAG_ITEM) &&
        native->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_CHANGE_ITEM_BONUSES &&
        native->GetEffect(EFFECT_0)->MiscValue == 328 && native->GetEffect(EFFECT_0)->MiscValueB == 328,
        "The original crystal item and item-target spell payload changed");
    for (uint32 bonusId = BaseBonus + 1; bonusId <= FinalBonus; ++bonusId)
    {
        auto const* bonuses = sDB2Manager.GetItemBonusList(bonusId);
        Require(bonuses && bonuses->size() == 1 && bonuses->front()->Type == ITEM_BONUS_ITEM_LEVEL &&
            bonuses->front()->Value[0] == int32(bonusId - BaseBonus) * LevelStep,
            "The original item bonus progression does not match the deployed spell");
    }

    Map map(1, 324, 0, DIFFICULTY_NONE);
    Position const position{1147.14f, -4418.26f, 19.09f};
    LootPlayer player(KeepSession(map, "Crystallized Fel ring owner"), map, FirstCharacter, position);
    LootPlayer visitor(KeepSession(map, "Crystallized Fel other owner"), map, FirstCharacter + 1, position);
    PrepareHighmaul(player, RACE_HUMAN);
    PrepareHighmaul(visitor, RACE_HUMAN);
    player.SetCanModifyStats(true);
    constexpr uint32 EquippedRing = 124634, SocketBonus = 1808;
    Item& ring = CarryBoundRing(player, EquippedRing);
    ring.AddBonuses(BaseBonus);
    ring.AddBonuses(SocketBonus);
    Require(ring.GetItemLevel() == 735 && ring.GetBonus()->SocketColor[0] != 0, "The ring must start at its original level with a preserved socket bonus");
    Require(player.AddItem(Crystal, 2) && player.GetItemCount(Crystal) == 2, "Could not stock two real crystal items");

    if (baseline)
    {
        Infuse(player, ring.GetGUID());
        Require(ring.GetItemLevel() == 735 && player.GetItemCount(Crystal) == 1,
            "The unchanged spell did not reproduce spending a crystal without upgrading the ring");
        std::cout << "EXPECTED COUNTERFACTUAL the old effect consumed the real crystal and left the ring unchanged\n";
        return;
    }

    Item& older = CarryBoundRing(player, OlderRing);
    Item& foreign = CarryBoundRing(visitor, EquippedRing);
    Infuse(player, ObjectGuid::Empty);
    Infuse(player, older.GetGUID());
    Infuse(player, foreign.GetGUID());
    Require(player.GetItemCount(Crystal) == 2 && foreign.GetItemLevel() == 735,
        "An absent, older or foreign ring accepted the crystal");

    StartInfusion(player, ring.GetGUID());
    player.InterruptNonMeleeSpells(false);
    Tick(player, 7000);
    Require(player.GetItemCount(Crystal) == 2 && ring.GetItemLevel() == 735, "An interrupted cast changed or charged the ring");

    player.SwapItem(ring.GetPos(), uint16(INVENTORY_SLOT_BAG_0 << 8 | EQUIPMENT_SLOT_FINGER1));
    Require(ring.IsEquipped(), "Could not equip the ring through its original inventory slot");
    float const originalStamina = player.GetModifierValue(UNIT_MOD_STAT_STAMINA, BASE_VALUE);
    Require(originalStamina > 0.0f, "The fixture did not apply the original equipped modifiers");
    for (uint32 step = 1; step <= 20; ++step)
    {
        Infuse(player, ring.GetGUID());
        Require(ring.GetItemLevel() == 735 + LevelStep * step && player.GetItemCount(Crystal) == 1,
            "One native item use did not apply exactly one upgrade and consume one crystal");
        VerifyBonuses(ring, BaseBonus + step);
        auto const& bonuses = ring.GetDynamicValues(ITEM_DYNAMIC_FIELD_BONUS_LIST_IDS);
        Require(ring.GetBonus()->SocketColor[0] != 0 && std::find(bonuses.begin(), bonuses.end(), SocketBonus) != bonuses.end(),
            "The infusion lost an unrelated socket bonus");
        Require(player.AddItem(Crystal, 1) && player.GetItemCount(Crystal) == 2, "Could not add the next real crystal");
    }
    Require(player.GetModifierValue(UNIT_MOD_STAT_STAMINA, BASE_VALUE) > originalStamina,
        "The equipped ring's changed item level did not refresh its stats");
    Infuse(player, ring.GetGUID());
    Require(ring.GetItemLevel() == 795 && player.GetItemCount(Crystal) == 2, "A ring at the original cap still consumed a crystal");

    for (uint32 entry = FirstRing; entry <= LastRing; ++entry)
    {
        if (entry == EquippedRing)
            continue;
        Item& other = CarryBoundRing(player, entry);
        Infuse(player, other.GetGUID());
        Require(other.GetItemLevel() == 738 && !other.IsEquipped() && ring.GetItemLevel() == 795 && player.GetItemCount(Crystal) == 1,
            "The cast did not upgrade only the selected ring in carried inventory");
        VerifyBonuses(other, BaseBonus + 1);
        Require(player.AddItem(Crystal, 1) && player.GetItemCount(Crystal) == 2, "Could not add the next real crystal");
    }

    CharacterDatabaseTransaction transaction = CharacterDatabase.BeginTransaction();
    player.SaveInventoryAndGoldToDB(transaction);
    CharacterDatabase.CommitTransaction(transaction);
    std::cout << "PASS native crystal use on all five rings, 20 stages, equipped stats, socket bonus, rejected targets and interrupted cast\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckInfusion, false); }

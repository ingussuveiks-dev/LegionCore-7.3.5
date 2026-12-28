#define HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
#include "NativeHighmaulRingLoot.cpp"
#undef HIGHMAUL_RING_NATIVE_SUPPORT_ONLY
#include "DraenorLegendaryRings.h"
#include "DraenorRingInfusion.h"
#include "SpellPackets.h"

void AddSC_draenor_damage_ring_spells();

namespace
{
constexpr uint32 FirstCharacter = 402600;
constexpr auto Thorasus = DraenorLegendaryRings::DamageRings[0];
constexpr auto Nithramus = DraenorLegendaryRings::DamageRings[1];
constexpr auto Maalus = DraenorLegendaryRings::DamageRings[2];

void DumpSpell(SpellInfo const& spell)
{
    std::cout << "CATALOG spell " << spell.Id << " time " << spell.GetDuration() << " recovery " << spell.GetRecoveryTime()
              << " school " << spell.GetSchoolMask() << " at most level " << uint32(spell.MaxUsableLevel)
              << " from item " << spell.Scaling.ScalesFromItemLevel << '\n';
    for (uint8 index = 0; index < MAX_SPELL_EFFECTS; ++index)
        if (auto const* effect = spell.GetEffect(index); effect && effect->IsEffect())
            std::cout << "CATALOG    effect " << uint32(index) << ' ' << effect->Effect << " aura " << effect->ApplyAuraName
                      << " points " << effect->BasePoints << " misc " << effect->MiscValue << ' ' << effect->MiscValueB
                      << " targets " << effect->TargetA.GetTarget() << ' ' << effect->TargetB.GetTarget()
                      << " trigger " << effect->TriggerSpell << " radius " << effect->CalcRadius()
                      << " scaling " << effect->Scaling.Coefficient << '\n';
}

Item& EquipRing(LootPlayer& player, uint32 itemId)
{
    Require(player.AddItem(itemId, 1), "Could not add the original ring to inventory");
    auto* ring = player.GetItemByEntry(itemId);
    Require(ring, "Could not find the original ring in inventory");
    player.SwapItem(ring->GetPos(), uint16(INVENTORY_SLOT_BAG_0 << 8 | EQUIPMENT_SLOT_FINGER1));
    Require(ring->IsEquipped(), "Could not equip the ring through its native inventory slot");
    return *ring;
}

void UseRing(LootPlayer& player, Item const& ring, uint32 spell)
{
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = ring.GetGUID();
    use.bagIndex = ring.GetBagSlot();
    use.slot = ring.GetSlot();
    use.Cast.SpellID = spell;
    player.SetMovedUnit(&player);
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1000);
}

void LoadRingScripts(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names (PRIMARY KEY(spell_id,ScriptName)) "
        "SELECT * FROM legion_world.spell_script_names WHERE 1=0");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Ring scripts require an isolated temporary table");
    ApplyHighmaulMigration(update);
    ApplyHighmaulMigration(update);
    auto count = WorldDatabase.Query("SELECT COUNT(*) FROM spell_script_names");
    Require(count && count->Fetch()[0].GetUInt32() == 9, "The migration must bind the nine original spells exactly once");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_draenor_damage_ring_spells();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

struct RingRaid
{
    RingRaid(std::array<LootPlayer*, 4> members) : Members(members)
    {
        Party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(FirstCharacter, 0);
        sGroupMgr->AddGroup(&Party);
        Party.ConvertToRaid(false);
        for (auto* player : Members)
        {
            player->SetGroup(&Party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
        }
    }

    ~RingRaid()
    {
        for (auto* player : Members)
            player->SetGroup(nullptr, 0);
        sGroupMgr->RemoveGroup(&Party);
    }

    Group Party;
    std::array<LootPlayer*, 4> Members;
};

void ReloadRingCooldowns(LootPlayer& player)
{
    auto transaction = CharacterDatabase.BeginTransaction();
    player._SaveSpellCooldowns(transaction);
    CharacterDatabase.CommitTransaction(transaction);
    player.RemoveAllSpellCooldown();

    auto* statement = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_SPELLCOOLDOWNS);
    statement->setUInt64(0, player.GetGUIDLow());
    auto query = CharacterDatabase.AsyncQuery(statement).WithPreparedCallback([&player](PreparedQueryResult rows) {
        player._LoadSpellCooldowns(std::move(rows));
    });
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!query.InvokeIfReady())
    {
        Require(std::chrono::steady_clock::now() < deadline, "The native spell cooldown query did not finish");
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void CheckEmpowerment(Map& map, Position const& position, LootPlayer& player, Item& ring)
{
    LootPlayer member(KeepSession(map, "Draenor ring ally"), map, FirstCharacter + 1, position);
    LootPlayer carrier(KeepSession(map, "Draenor ring inventory only"), map, FirstCharacter + 2, position);
    LootPlayer stranger(KeepSession(map, "Draenor ring bystander"), map, FirstCharacter + 3, position);
    Position distant = position;
    distant.m_positionX += 115.f;
    LootPlayer farMember(KeepSession(map, "Draenor ring distant ally"), map, FirstCharacter + 4, distant);
    for (auto* visitor : {&member, &carrier, &stranger, &farMember})
        PrepareHighmaul(*visitor, RACE_HUMAN);

    Item& second = EquipRing(member, Nithramus.Item);
    second.AddBonuses(DraenorRingInfusion::FinalBonus);
    EquipRing(stranger, Maalus.Item);
    EquipRing(farMember, Maalus.Item);
    Require(carrier.AddItem(Maalus.Item, 1), "Could not set up a carried, unequipped ring");
    for (auto const& entry : DraenorLegendaryRings::DamageRings)
        for (auto* visitor : {&player, &member, &carrier, &stranger, &farMember})
            visitor->RemoveSpellCooldown(entry.Activate, false);

    RingRaid party({&player, &member, &carrier, &farMember});
    UseRing(carrier, *carrier.GetItemByEntry(Maalus.Item), Maalus.Activate);
    Require(!carrier.HasAura(Maalus.Empower) && !carrier.HasSpellCooldown(Maalus.Activate), "A carried ring activated from the backpack");
    player.CastSpell(&player, Thorasus.Activate, true);
    Require(!player.HasAura(Thorasus.Empower) && !player.HasSpellCooldown(Thorasus.Activate), "A cast without the actual ring activated the effect");

    UseRing(player, ring, Thorasus.Activate);
    auto const* aura = player.GetAura(Thorasus.Empower, player.GetGUID());
    auto const* paired = member.GetAura(Nithramus.Empower, player.GetGUID());
    Require(aura && paired && aura->GetMaxDuration() == 15000 && paired->GetMaxDuration() == 15000,
        "The native raid cast did not empower the user and the other equipped DPS ring");
    Require(!aura->CanBeSaved() && !paired->CanBeSaved(), "The temporary equipped-item combat window would survive logout");
    Require(std::abs(aura->GetEffect(EFFECT_0)->GetAmount() - 25.0f) < 0.02f &&
        std::abs(paired->GetEffect(EFFECT_0)->GetAmount() - 43.6982f) < 0.02f &&
        std::abs(paired->GetEffect(EFFECT_1)->GetAmount() - 43.6982f) < 0.02f,
        "An aura did not use the individual equipped ring's native effect scale");
    Require(!carrier.HasAura(Maalus.Empower) && !stranger.HasAura(Maalus.Empower) && !farMember.HasAura(Maalus.Empower) &&
        !carrier.HasSpellCooldown(Maalus.Activate) && !stranger.HasSpellCooldown(Maalus.Activate) && !farMember.HasSpellCooldown(Maalus.Activate),
        "The activation affected an unequipped, unrelated or distant player");
    for (auto const& entry : DraenorLegendaryRings::DamageRings)
        Require(player.GetSpellCooldownDelay(entry.Activate) > 118 && member.GetSpellCooldownDelay(entry.Activate) > 118,
            "The two-minute DPS cooldown did not reach both wearers and all three spell aliases");

    ReloadRingCooldowns(player);
    ReloadRingCooldowns(member);
    if (std::getenv("LEGION_DRAENOR_RING_COOLDOWN_BASELINE"))
    {
        Require(!player.HasSpellCooldown(Thorasus.Activate) && !member.HasSpellCooldown(Nithramus.Activate),
            "The old wall-clock save did not reproduce losing the steady-clock ring cooldown");
        std::cout << "EXPECTED COUNTERFACTUAL the native save and load discarded both active DPS ring cooldowns\n";
        return;
    }
    for (auto const& entry : DraenorLegendaryRings::DamageRings)
        Require(player.GetSpellCooldownDelay(entry.Activate) > 115 && player.GetSpellCooldownDelay(entry.Activate) <= 120 &&
            member.GetSpellCooldownDelay(entry.Activate) > 115 && member.GetSpellCooldownDelay(entry.Activate) <= 120,
            "The native save and login load did not preserve the remaining DPS ring cooldown");

    auto const remaining = paired->GetDuration();
    UseRing(member, second, Nithramus.Activate);
    Require(member.GetAura(Nithramus.Empower, player.GetGUID()) == paired && paired->GetDuration() < remaining,
        "A second DPS ring use during shared cooldown replaced the first activation");

    Position firstTarget = position;
    firstTarget.m_positionX += 5.f;
    Position nearby = position;
    nearby.m_positionY += 8.f;
    Position beyond = position;
    beyond.m_positionX += 28.f;
    Actor one(&map, 299, 45601, firstTarget);
    Actor two(&map, 299, 45602, nearby);
    Actor outside(&map, 299, 45603, beyond);
    Actor corpse(&map, 299, 45604, nearby);
    Actor crystal(&map, DraenorLegendaryRings::PrismaticCrystal, 45605, firstTarget);
    for (auto* target : {&one, &two, &outside, &corpse, &crystal})
    {
        target->SetLevel(100);
        target->setFaction(14);
        target->SetMaxHealth(1000000);
        target->SetHealth(1000000);
        Require(map.AddToMap(static_cast<Creature*>(target)), "Could not publish the burst targets");
    }
    Require(player.IsValidAttackTarget(&one) && player.IsValidAttackTarget(&two), "Missing the valid hostile burst targets");
    corpse.setDeathState(CORPSE);

    LootPet pet(player, map);
    pet.*Access(CoinPetOwner{}) = true;
    Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &player, "Missing native pet ownership");
    // DealDamage receives the already calculated damage. The pet and player hit the same outside target.
    Require(player.DealDamage(&outside, 8000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 8000 &&
        pet.DealDamage(&outside, 16000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 16000,
        "The native player and pet hits did not land");
    Require(member.DealDamage(&outside, 12000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 12000,
        "The native ally hit did not land");
    Require(player.DealDamage(&crystal, 8000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 8000,
        "The Prismatic Crystal did not receive the deliberately excluded hit");
    auto const outsideHealth = outside.GetHealth();
    auto const crystalHealth = crystal.GetHealth();
    Require(one.GetHealth() == 1000000 && two.GetHealth() == 1000000, "The burst fired before the 15-second empowerment ended");
    member.RemoveAura(Nithramus.Empower, player.GetGUID(), 0, AURA_REMOVE_BY_CANCEL);
    Tick(member, 16000);
    Require(one.GetHealth() == 1000000 && two.GetHealth() == 1000000, "Canceling an ally aura released a burst");
    Tick(player, 16000);
    std::cout << "POINT burst health " << one.GetHealth() << ' ' << two.GetHealth() << " outside " << outside.GetHealth() << '\n';
    Require(!player.HasAura(Thorasus.Empower) && one.GetHealth() == 997000 && two.GetHealth() == 997000 &&
        outside.GetHealth() == outsideHealth && crystal.GetHealth() == crystalHealth && !corpse.IsAlive(),
        "The remaining player and pet contribution did not split into one 3,000-damage hit per nearby enemy");

    for (auto const& entry : DraenorLegendaryRings::DamageRings)
    {
        player.RemoveSpellCooldown(entry.Activate, false);
        member.RemoveSpellCooldown(entry.Activate, false);
        stranger.RemoveSpellCooldown(entry.Activate, false);
    }
    UseRing(member, second, Nithramus.Activate);
    Require(player.GetAura(Thorasus.Empower, member.GetGUID()) && member.GetAura(Nithramus.Empower, member.GetGUID()),
        "Nithramus did not activate its own raid window after the fixture reset the cooldowns");
    Move(player, beyond);
    Require(player.GetDistance(&member) > 20.f, "The wearer must be outside their own burst radius from the initiator");
    player.DealDamage(&outside, 4000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    auto const separatedOutside = outside.GetHealth();
    Tick(player, 21000);
    Tick(member, 21000);
    std::cout << "POINT separated burst health " << one.GetHealth() << ' ' << two.GetHealth() << " outside " << outside.GetHealth() << '\n';
    Require(one.GetHealth() == 996500 && two.GetHealth() == 996500 && outside.GetHealth() == separatedOutside,
        "The separated wearer's burst did not follow the original initiator");
    Move(player, position);

    stranger.SetLevel(110);
    UseRing(stranger, *stranger.GetItemByEntry(Maalus.Item), Maalus.Activate);
    auto const* capped = stranger.GetAuraEffect(Maalus.Empower, EFFECT_0);
    Require(capped && capped->GetAmount() == 0.f && stranger.HasSpellCooldown(Maalus.Activate), "The level-110 ring incorrectly grants a combat bonus");
    stranger.DealDamage(&outside, 12000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Tick(stranger, 16000);
    Require(one.GetHealth() == 996500 && two.GetHealth() == 996500, "The level-110 wearer incorrectly released a burst");
    std::cout << "PASS equipped raid activation, native item scaling, persisted shared cooldown, canceled expiry, anchored split damage, pet ownership, corpse and crystal exclusion and level cap\n";
}

void CheckRingCombat()
{
    auto const* update = std::getenv("LEGION_DRAENOR_RING_DAMAGE_UPDATE");
    if (update)
        LoadRingScripts(update);
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original item interaction strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Player, FirstCharacter + 8);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402600000);

    Map map(1, 324, 0, DIFFICULTY_NONE);
    Position const position{1147.14f, -4418.26f, 19.09f};
    LootPlayer player(KeepSession(map, "Draenor ring fighter"), map, FirstCharacter, position);
    PrepareHighmaul(player, RACE_HUMAN);
    Item& ring = EquipRing(player, Thorasus.Item);
    if (update)
    {
        CheckEmpowerment(map, position, player, ring);
        return;
    }
    std::array<uint32, 3> const spells{Thorasus.Activate, Thorasus.Empower, Thorasus.Burst};
    for (uint32 id : spells)
    {
        auto const* spell = sSpellMgr->GetSpellInfo(id);
        Require(spell, "Missing a 7.3.5 ring spell");
        DumpSpell(*spell);
        auto const* effect = spell->GetEffect(EFFECT_0);
        std::cout << "CATALOG base value " << effect->CalcValue(&player, nullptr, &player, &ring) << '\n';
    }
    ring.AddBonuses(DraenorRingInfusion::FinalBonus);
    for (uint32 id : spells)
        std::cout << "CATALOG top value " << id << ' ' << sSpellMgr->GetSpellInfo(id)->GetEffect(EFFECT_0)->CalcValue(&player, nullptr, &player, &ring) << '\n';
    player.RemoveSpellCooldown(Thorasus.Activate, false); // The equip delay precedes the measured item use.
    UseRing(player, ring, Thorasus.Activate);
    Require(!player.HasAura(Thorasus.Empower) && !player.HasSpellCooldown(Thorasus.Activate),
        "The earlier server did not reproduce the ring use without aura or cooldown");
    std::cout << "EXPECTED COUNTERFACTUAL the equipped Thorasus produced no buff or shared cooldown\n";
}
}

#ifndef DRAENOR_RING_COMBAT_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRingCombat, false); }
#endif

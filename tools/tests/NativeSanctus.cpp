#define ETHERALUS_NATIVE_SUPPORT_ONLY
#include "NativeEtheralus.cpp"
#undef ETHERALUS_NATIVE_SUPPORT_ONLY

void AddSC_sanctus_spells();

namespace
{
constexpr uint32 FirstTank = 402620;
constexpr uint32 Sanctus = 124637;
constexpr uint32 ActivateSanctus = 187613;
constexpr uint32 EmpowerSanctus = 187617;
constexpr uint32 TransferSanctus = 187720;

void LoadSanctusScripts(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names (PRIMARY KEY(spell_id,ScriptName)) "
        "SELECT * FROM legion_world.spell_script_names WHERE 1=0");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Sanctus requires an isolated temporary script table");
    ApplyHighmaulMigration(update);
    ApplyHighmaulMigration(update);
    auto count = WorldDatabase.Query("SELECT COUNT(*) FROM spell_script_names");
    Require(count && count->Fetch()[0].GetUInt32() == 1, "The migration did not bind the original Sanctus activation exactly once");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_sanctus_spells();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void Hit(Unit& attacker, Player& target, uint32 damage, DamageEffectType type = DIRECT_DAMAGE, SpellInfo const* spell = nullptr)
{
    uint32 absorb = 0;
    uint32 resist = 0;
    attacker.CalcAbsorbResist(&target, SPELL_SCHOOL_MASK_NORMAL, type, damage, &absorb, &resist, spell);
    Require(absorb + resist <= damage, "The original attack lost more than its actual damage");
    attacker.DealDamage(&target, damage - absorb - resist, nullptr, type, SPELL_SCHOOL_MASK_NORMAL, spell, false);
}

void CheckSanctusRaid(Map& map, Position const& position, LootPlayer& tank, Item& ring)
{
    LootPlayer second(KeepSession(map, "Second equipped Sanctus"), map, FirstTank + 1, position);
    LootPlayer third(KeepSession(map, "Third equipped Sanctus"), map, FirstTank + 2, position);
    LootPlayer damageRole(KeepSession(map, "Nearby DPS ring"), map, FirstTank + 3, position);
    LootPlayer outsider(KeepSession(map, "Independent Sanctus and healer"), map, FirstTank + 4, position);
    for (auto* player : {&second, &third, &damageRole, &outsider})
        PrepareHighmaul(*player, RACE_HUMAN);
    for (auto* player : {&tank, &second, &third, &damageRole, &outsider})
    {
        player->SetMaxHealth(100000);
        player->SetHealth(100000);
    }

    Item& secondRing = EquipRing(second, Sanctus);
    secondRing.AddBonuses(DraenorRingInfusion::FinalBonus);
    EquipRing(third, Sanctus);
    EquipRing(damageRole, Thorasus.Item);
    Require(outsider.AddItem(Sanctus, 1), "Could not set up a carried, unequipped Sanctus");
    Item& separateRing = *outsider.GetItemByEntry(Sanctus);
    RingRaid party({&tank, &second, &third, &damageRole});

    for (auto* player : {&tank, &second, &third, &damageRole, &outsider})
    {
        player->RemoveSpellCooldown(ActivateSanctus);
        player->RemoveSpellCooldown(Thorasus.Activate);
    }
    UseRing(outsider, separateRing, ActivateSanctus);
    Require(!outsider.HasAura(EmpowerSanctus) && !outsider.HasSpellCooldown(ActivateSanctus), "A carried Sanctus activated from the backpack");
    tank.CastSpell(&tank, ActivateSanctus, true);
    Require(!tank.HasAura(EmpowerSanctus) && !tank.HasSpellCooldown(ActivateSanctus), "A cast without the actual Sanctus activated the tank ring");

    outsider.SwapItem(separateRing.GetPos(), uint16(INVENTORY_SLOT_BAG_0 << 8 | EQUIPMENT_SLOT_FINGER1));
    Require(separateRing.IsEquipped(), "The outsider could not equip their own Sanctus");
    outsider.RemoveSpellCooldown(ActivateSanctus);
    UseRing(outsider, separateRing, ActivateSanctus);
    Require(outsider.HasAura(EmpowerSanctus, outsider.GetGUID()), "The independent activation did not empower its wearer");

    UseRing(tank, ring, ActivateSanctus);
    auto const* aura = tank.GetAura(EmpowerSanctus, tank.GetGUID());
    auto const* upgraded = second.GetAura(EmpowerSanctus, tank.GetGUID());
    Require(aura && upgraded && third.HasAura(EmpowerSanctus, tank.GetGUID()) && aura->GetMaxDuration() == 15000 &&
        aura->IsDeathPersistent() && !aura->CanBeSaved(), "The original empowerment did not reach all equipped tanks in the raid");
    Require(std::abs(aura->GetEffect(EFFECT_0)->GetAmount() - 50.0f) < .02f &&
        std::abs(upgraded->GetEffect(EFFECT_0)->GetAmount() - 87.40f) < .02f &&
        std::abs(tank.GetFloatValue(PLAYER_FIELD_VERSATILITY_BONUS) - 50.f) < .02f &&
        std::abs(second.GetFloatValue(PLAYER_FIELD_VERSATILITY_BONUS) - 87.40f) < .02f,
        "The tank ring did not apply its own item's versatility through the native stat handler");
    Require(aura->GetEffect(EFFECT_1)->GetAuraType() == SPELL_AURA_DUMMY && aura->GetEffect(EFFECT_2)->GetAuraType() == SPELL_AURA_DUMMY,
        "The redistribution markers must not be consumed as ordinary absorbs");
    Require(!damageRole.HasAura(EmpowerSanctus) && !damageRole.HasSpellCooldown(ActivateSanctus) &&
        !tank.HasSpellCooldown(Thorasus.Activate) && !tank.HasSpellCooldown(ActivateEtheralus) &&
        !outsider.HasAura(EmpowerSanctus, tank.GetGUID()), "Sanctus affected the wrong role or activation group");

    ReloadRingCooldowns(tank);
    ReloadRingCooldowns(second);
    Require(tank.GetSpellCooldownDelay(ActivateSanctus) > 115 && tank.GetSpellCooldownDelay(ActivateSanctus) <= 120 &&
        second.GetSpellCooldownDelay(ActivateSanctus) > 115 && second.GetSpellCooldownDelay(ActivateSanctus) <= 120,
        "The native save and login load did not preserve the separate Sanctus cooldown");
    auto const duration = upgraded->GetDuration();
    UseRing(second, secondRing, ActivateSanctus);
    Require(second.GetAura(EmpowerSanctus, tank.GetGUID()) == upgraded && upgraded->GetDuration() < duration,
        "A second Sanctus use refreshed the active window during the shared cooldown");

    Actor enemy(&map, 299, 45631, position);
    enemy.setFaction(14);
    Require(map.AddToMap(static_cast<Creature*>(&enemy)), "Missing the native hostile source of the test hits");
    float const primaryShieldSize = 1000.f;
    float const otherShieldSize = 10000.f;
    outsider.CastCustomSpell(&tank, PowerWordShield, &primaryShieldSize, nullptr, nullptr, true);
    outsider.CastCustomSpell(&second, PowerWordShield, &otherShieldSize, nullptr, nullptr, true);
    auto const primaryShield = uint64(GetShield(tank, PowerWordShield, outsider.GetGUID()));
    auto const otherShield = GetShield(second, PowerWordShield, outsider.GetGUID());
    Require(primaryShield && primaryShield < 3001 && otherShield >= 10000.f,
        "The test did not apply ordinary shields on both the original and a redirected target");
    Hit(enemy, tank, 9001);
    Require(tank.GetHealth() == 100000 - (3001 - primaryShield) && second.GetHealth() == 97000 && third.GetHealth() == 97000 &&
        !tank.HasAura(PowerWordShield) && GetShield(second, PowerWordShield, outsider.GetGUID()) == otherShield &&
        outsider.GetHealth() == 100000 && damageRole.GetHealth() == 100000,
        "The native hit was not divided before the original absorb, or it used another tank's shield");

    second.RemoveAura(PowerWordShield, outsider.GetGUID());
    second.SetHealth(501);
    Hit(enemy, tank, 6000, DOT);
    Require(second.GetHealth() == 1 && second.IsAlive() && third.GetHealth() == 95000,
        "A transferred periodic hit killed another tank or lost the equal third share");

    auto const* ignoresAbsorbs = sSpellMgr->GetSpellInfo(41352);
    Require(ignoresAbsorbs && !ignoresAbsorbs->CanTriggerAbsorb(), "Missing the original absorb-bypassing spell");
    tank.SetHealth(100000);
    second.SetHealth(100000);
    third.SetHealth(100000);
    outsider.CastCustomSpell(&tank, PowerWordShield, &otherShieldSize, nullptr, nullptr, true);
    auto const preservedShield = GetShield(tank, PowerWordShield, outsider.GetGUID());
    Hit(enemy, tank, 9000, SPELL_DIRECT_DAMAGE, ignoresAbsorbs);
    Require(tank.GetHealth() == 97000 && second.GetHealth() == 97000 && third.GetHealth() == 97000 &&
        GetShield(tank, PowerWordShield, outsider.GetGUID()) == preservedShield,
        "A hit that bypasses absorbs must still split without consuming the original target's shield");
    tank.RemoveAura(PowerWordShield, outsider.GetGUID());

    auto const* directHeal = sSpellMgr->GetSpellInfo(2061);
    Require(directHeal, "The native direct heal is missing");
    tank.SetHealth(99900);
    second.SetHealth(80000);
    third.SetHealth(80000);
    Require(outsider.HealBySpell(&tank, directHeal, 9001, false) == 100 && tank.GetHealth() == 100000 &&
        second.GetHealth() == 83000 && third.GetHealth() == 83000 && tank.HasAura(EmpowerSanctus, tank.GetGUID()),
        "The direct heal did not split before overheal, or the healing marker consumed the empowerment");

    for (auto* player : {&tank, &second, &third})
        player->SetHealth(70000);
    float const renewAmount = 9000.f;
    outsider.CastCustomSpell(&tank, 139, &renewAmount, nullptr, nullptr, true);
    Require(tank.HasAura(139, outsider.GetGUID()), "The original periodic healing spell did not apply");
    Tick(tank, 4000);
    Require(second.GetHealth() > 70000 && third.GetHealth() == second.GetHealth() && tank.GetHealth() >= second.GetHealth() &&
        tank.GetHealth() <= second.GetHealth() + 2, "The real periodic tick did not share its healing equally");
    tank.RemoveAura(139, outsider.GetGUID());

    Position outsideActivation = position;
    outsideActivation.m_positionX += 155.f;
    Move(second, outsideActivation);
    third.setDeathState(JUST_DIED);
    Require(!third.IsAlive() && third.HasAura(EmpowerSanctus, tank.GetGUID()), "The death fixture must retain the native empowerment on the corpse");
    auto const secondBefore = second.GetHealth();
    Hit(enemy, tank, 6000);
    Require(second.GetHealth() == secondBefore - 3000 && third.GetHealth() == 0,
        "A dead wearer entered the split or a linked wearer inside the native transfer range lost their share");

    Position outsideTransfer = position;
    outsideTransfer.m_positionX += 320.f;
    Move(second, outsideTransfer);
    auto const farHealth = second.GetHealth();
    auto const tankHealth = tank.GetHealth();
    Hit(enemy, tank, 6000);
    Require(second.GetHealth() == farHealth && tank.GetHealth() == tankHealth - 6000,
        "A wearer outside Sanctus's native transfer range still changed the split");
    Move(second, position);
    second.RemoveAura(EmpowerSanctus, tank.GetGUID(), 0, AURA_REMOVE_BY_CANCEL);
    auto const canceledHealth = second.GetHealth();
    Hit(enemy, tank, 4000);
    Require(second.GetHealth() == canceledHealth, "A canceled empowerment still received redistributed damage");

    Tick(tank, 16000);
    Require(!tank.HasAura(EmpowerSanctus) && tank.GetFloatValue(PLAYER_FIELD_VERSATILITY_BONUS) == 0.f,
        "The native expiration did not remove the tank ring's versatility");

    outsider.RemoveAura(EmpowerSanctus);
    outsider.RemoveSpellCooldown(ActivateSanctus);
    outsider.SetLevel(105);
    UseRing(outsider, separateRing, ActivateSanctus);
    Require(std::abs(outsider.GetFloatValue(PLAYER_FIELD_VERSATILITY_BONUS) - 25.0f) < .02f,
        "Level 105 must use one half of the tank ring's original versatility");
    outsider.RemoveAura(EmpowerSanctus);
    outsider.RemoveSpellCooldown(ActivateSanctus);
    outsider.SetLevel(110);
    UseRing(outsider, separateRing, ActivateSanctus);
    Require(std::abs(outsider.GetFloatValue(PLAYER_FIELD_VERSATILITY_BONUS) - .50f) < .02f,
        "Level 110 must use one percent of the tank ring's original versatility");
    std::cout << "PASS Sanctus item use, separate persisted cooldown, versatility, equal damage and heal shares, absorbs, periodic effects, nonlethal transfer, range, death and expiry\n";
}

void CheckSanctus()
{
    SetUnhandledExceptionFilter(EtheralusCrashTrace);
    auto const* update = std::getenv("LEGION_SANCTUS_UPDATE");
    if (update)
        LoadSanctusScripts(update);
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original item interaction strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    ObjectAccessor::SetGuidSize(HighGuid::Player, FirstTank + 8);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402620000);

    Map map(1, 324, 0, DIFFICULTY_NONE);
    Position const position{1147.14f, -4418.26f, 19.09f};
    LootPlayer tank(KeepSession(map, "Sanctus tank"), map, FirstTank, position);
    PrepareHighmaul(tank, RACE_HUMAN);
    Item& ring = EquipRing(tank, Sanctus);
    if (update)
    {
        CheckSanctusRaid(map, position, tank, ring);
        return;
    }
    for (auto id : {ActivateSanctus, EmpowerSanctus, 187623u, TransferSanctus})
    {
        auto const* spell = sSpellMgr->GetSpellInfo(id);
        Require(spell, "An original Sanctus spell is missing from the 7.3.5 catalog");
        DumpSpell(*spell);
        std::cout << "CATALOG mask " << spell->GetExplicitTargetMask() << " positive and negative range " << spell->GetMaxRange(true)
                  << ' ' << spell->GetMaxRange(false) << " death persistent " << spell->IsDeathPersistent() << " base amount "
                  << spell->GetEffect(EFFECT_0)->CalcValue(&tank, nullptr, &tank, &ring) << " attributes";
        for (auto attr : spell->GetMisc()->MiscData.Attributes)
            std::cout << ' ' << std::hex << attr;
        std::cout << std::dec << '\n';
    }
    tank.RemoveSpellCooldown(ActivateSanctus);
    UseRing(tank, ring, ActivateSanctus);
    Require(!tank.HasAura(EmpowerSanctus) && !tank.HasSpellCooldown(ActivateSanctus),
        "The earlier server did not reproduce a missing Sanctus activation");
    std::cout << "EXPECTED COUNTERFACTUAL the equipped Sanctus produced no empowerment or cooldown\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckSanctus, false); }

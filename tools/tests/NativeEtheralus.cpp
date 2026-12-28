#define DRAENOR_RING_COMBAT_NATIVE_SUPPORT_ONLY
#include "NativeDraenorRingCombat.cpp"
#undef DRAENOR_RING_COMBAT_NATIVE_SUPPORT_ONLY
#include "Totem.h"

void AddSC_etheralus_spells();

namespace
{
constexpr uint32 FirstHealer = 402610;
constexpr uint32 Etheralus = 124638;
constexpr uint32 ActivateEtheralus = 187612;
constexpr uint32 EmpowerEtheralus = 187618;
constexpr uint32 EtheralusShield = 187805;
constexpr uint32 PowerWordShield = 17;

LONG WINAPI EtheralusCrashTrace(EXCEPTION_POINTERS* error)
{
    auto const imageBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto const address = reinterpret_cast<uintptr_t>(error->ExceptionRecord->ExceptionAddress);
    std::cerr << "Etheralus probe fault RVA " << std::hex << (address >= imageBase ? address - imageBase : address);
    if (error->ExceptionRecord->NumberParameters >= 2)
        std::cerr << " accessed address " << error->ExceptionRecord->ExceptionInformation[1];
    std::cerr << std::dec << std::endl;
    return CrashTrace(error);
}

void LoadEtheralusScripts(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names (PRIMARY KEY(spell_id,ScriptName)) "
        "SELECT * FROM legion_world.spell_script_names WHERE 1=0");
    auto table = WorldDatabase.Query("SHOW CREATE TABLE spell_script_names");
    Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Etheralus requires an isolated temporary script table");
    ApplyHighmaulMigration(update);
    ApplyHighmaulMigration(update);
    auto count = WorldDatabase.Query("SELECT COUNT(*) FROM spell_script_names");
    Require(count && count->Fetch()[0].GetUInt32() == 3, "The migration did not bind each Etheralus hook exactly once");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_etheralus_spells();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

float GetShield(Player& player, uint32 spell, ObjectGuid caster)
{
    auto const* aura = player.GetAuraEffect(spell, EFFECT_0, caster);
    return aura ? aura->GetAmount() : 0.f;
}

void TickHealers(LootPlayer& first, LootPlayer& second, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 10)
    {
        first.Unit::Update(10);
        second.Unit::Update(10);
    }
}

Totem& SummonHealingTotem(LootPlayer& healer, Map& map, uint32 spell)
{
    auto const* summon = sSpellMgr->GetSpellInfo(spell);
    Require(summon, "The original healing totem spell is missing");
    for (uint8 index = 0; index < MAX_SPELL_EFFECTS; ++index)
        if (auto const* effect = summon->GetEffect(index); effect && effect->Effect == SPELL_EFFECT_SUMMON)
        {
            auto const* properties = sSummonPropertiesStore.LookupEntry(effect->MiscValueB);
            Require(properties, "The original healing totem properties are missing");
            auto* totem = map.SummonCreature(effect->MiscValue, healer.GetPosition(), properties, 20000, &healer,
                healer.GetGUID(), spell);
            Require(totem && totem->isTotem() && totem->GetCharmerOrOwnerPlayerOrPlayerItself() == &healer,
                "The healing totem did not publish with its original owner");
            return *static_cast<Totem*>(totem);
        }
    throw std::runtime_error("The healing spell does not summon its native totem");
}

void CheckEtheralusRaid(Map& map, Position const& position, LootPlayer& healer, Item& ring)
{
    LootPlayer second(KeepSession(map, "Second equipped Etheralus"), map, FirstHealer + 1, position);
    LootPlayer ally(KeepSession(map, "Nearby DPS ring"), map, FirstHealer + 2, position);
    LootPlayer visitor(KeepSession(map, "Outside the healing raid"), map, FirstHealer + 3, position);
    Position distant = position;
    distant.m_positionX += 120.f;
    LootPlayer farMember(KeepSession(map, "Distant Etheralus"), map, FirstHealer + 4, distant);
    for (auto* player : {&second, &ally, &visitor, &farMember})
    {
        PrepareHighmaul(*player, RACE_HUMAN);
        player->SetMaxHealth(100000);
        player->SetHealth(100000);
    }
    healer.SetMaxHealth(100000);
    healer.SetHealth(100000);
    Item& secondRing = EquipRing(second, Etheralus);
    secondRing.AddBonuses(DraenorRingInfusion::FinalBonus);
    EquipRing(ally, Thorasus.Item);
    EquipRing(farMember, Etheralus);
    Require(visitor.AddItem(Etheralus, 1), "Could not set up a carried, unequipped Etheralus");
    RingRaid party({&healer, &second, &ally, &farMember});
    for (auto* player : {&healer, &second, &ally, &visitor, &farMember})
        player->RemoveSpellCooldown(ActivateEtheralus);
    ally.RemoveSpellCooldown(Thorasus.Activate);

    UseRing(visitor, *visitor.GetItemByEntry(Etheralus), ActivateEtheralus);
    Require(!visitor.HasAura(EmpowerEtheralus) && !visitor.HasSpellCooldown(ActivateEtheralus), "A carried Etheralus activated from a backpack");
    healer.CastSpell(&healer, ActivateEtheralus, true);
    Require(!healer.HasAura(EmpowerEtheralus) && !healer.HasSpellCooldown(ActivateEtheralus), "A cast without the actual Etheralus activated its effects");

    float const baseAbsorb = 4000.f;
    healer.CastCustomSpell(&ally, PowerWordShield, &baseAbsorb, nullptr, nullptr, true);
    float const normalAbsorb = GetShield(ally, PowerWordShield, healer.GetGUID());
    Require(normalAbsorb > 0.f, "The native spell did not create its ordinary absorb");
    ally.RemoveAura(PowerWordShield, healer.GetGUID());

    UseRing(healer, ring, ActivateEtheralus);
    auto const* aura = healer.GetAura(EmpowerEtheralus, healer.GetGUID());
    auto const* empowered = second.GetAura(EmpowerEtheralus, healer.GetGUID());
    Require(aura && empowered && aura->GetMaxDuration() == 15000 && empowered->GetMaxDuration() == 15000 &&
        aura->IsDeathPersistent() && !aura->CanBeSaved() && !empowered->CanBeSaved(), "The native equipped Etheralus auras did not reach both wearers");
    Require(std::abs(aura->GetEffect(EFFECT_0)->GetAmount() - 25.0f) < .02f &&
        std::abs(empowered->GetEffect(EFFECT_0)->GetAmount() - 43.70f) < .02f &&
        std::abs(empowered->GetEffect(EFFECT_1)->GetAmount() - 43.70f) < .02f,
        "Each healer must use the scaling of their own equipped ring");
    Require(!ally.HasAura(EmpowerEtheralus) && !visitor.HasAura(EmpowerEtheralus) && !farMember.HasAura(EmpowerEtheralus) &&
        !ally.HasSpellCooldown(ActivateEtheralus) && !ally.HasSpellCooldown(Thorasus.Activate) && !farMember.HasSpellCooldown(ActivateEtheralus),
        "The healer activation reached an ineligible wearer or charged a DPS cooldown");

    ReloadRingCooldowns(healer);
    ReloadRingCooldowns(second);
    for (auto* player : {&healer, &second})
        Require(player->GetSpellCooldownDelay(ActivateEtheralus) > 115 && player->GetSpellCooldownDelay(ActivateEtheralus) <= 120 &&
            !player->HasSpellCooldown(Thorasus.Activate), "The native save and login load did not preserve the separate healing cooldown");
    auto const duration = empowered->GetDuration();
    UseRing(second, secondRing, ActivateEtheralus);
    Require(second.GetAura(EmpowerEtheralus, healer.GetGUID()) == empowered && empowered->GetDuration() < duration,
        "A second Etheralus use refreshed an active window despite the shared cooldown");

    healer.CastCustomSpell(&ally, PowerWordShield, &baseAbsorb, nullptr, nullptr, true);
    Require(std::abs(GetShield(ally, PowerWordShield, healer.GetGUID()) - 1.25f * normalAbsorb) <= 1.f,
        "The native absorb spell did not receive the active Etheralus bonus");
    Actor enemy(&map, 299, 45621, position);
    enemy.setFaction(14);
    Require(map.AddToMap(static_cast<Creature*>(&enemy)), "Could not create the hostile source for the native absorb calculation");
    uint32 absorbed = 0;
    uint32 resisted = 0;
    enemy.CalcAbsorbResist(&ally, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, 2000, &absorbed, &resisted, nullptr);
    Require(absorbed == 2000, "The ordinary absorb did not intercept the expected damage");
    ally.RemoveAura(PowerWordShield, healer.GetGUID());

    auto const* heal = sSpellMgr->GetSpellInfo(2061);
    auto const* healingStream = sSpellMgr->GetSpellInfo(52042);
    auto const* healingTide = sSpellMgr->GetSpellInfo(114942);
    auto const* leech = sSpellMgr->GetSpellInfo(143924);
    Require(heal && healingStream && healingTide && leech, "The normal healing spell receipts are missing");
    ally.SetHealth(82000);
    Require(healer.HealBySpell(&ally, heal, 8000, false) == 8000 && healer.HealBySpell(&ally, leech, 2000, false) == 2000,
        "The native direct heal and deliberately excluded leech did not land");
    auto& stream = SummonHealingTotem(healer, map, 5394);
    Require(stream.HealBySpell(&ally, healingStream, 4000, false) == 4000, "The original Healing Stream Totem heal did not land");
    stream.UnSummon();
    map.RemoveAllObjectsInRemoveList();
    auto& tide = SummonHealingTotem(healer, map, 108280);
    Require(tide.HealBySpell(&ally, healingTide, 10000, false) == 4000, "The original Healing Tide Totem did not record only effective healing");
    tide.UnSummon();
    map.RemoveAllObjectsInRemoveList();
    Require(healer.HealBySpell(&ally, heal, 10000, false) == 0, "The overheal fixture did not produce zero effective healing");
    visitor.SetHealth(88000);
    Require(second.HealBySpell(&visitor, heal, 12000, false) == 12000, "The second wearer did not land the independent heal");

    healer.SetFloatValue(PLAYER_FIELD_VERSATILITY, 75.f);
    ally.SetFloatValue(PLAYER_FIELD_VERSATILITY, 50.f);
    TickHealers(healer, second, 16000);
    for (auto* player : {&healer, &second, &ally})
        Require(GetShield(*player, EtheralusShield, healer.GetGUID()) == 1333.f && GetShield(*player, EtheralusShield, second.GetGUID()) == 1748.f,
            "The two effective-healing pools did not produce independent and correctly split native shields");
    Require(!visitor.HasAura(EtheralusShield) && !farMember.HasAura(EtheralusShield), "The shield reached a stranger or a distant party member");
    absorbed = 0;
    resisted = 0;
    enemy.CalcAbsorbResist(&ally, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, 4000, &absorbed, &resisted, nullptr);
    Require(absorbed == 3081 && !ally.HasAura(EtheralusShield), "The independent Etheralus shields did not both absorb damage and expire on consumption");
    for (auto* player : {&healer, &second, &ally})
        player->RemoveAura(EtheralusShield);

    healer.RemoveSpellCooldown(ActivateEtheralus);
    second.RemoveSpellCooldown(ActivateEtheralus);
    UseRing(healer, ring, ActivateEtheralus);
    ally.SetHealth(94000);
    Require(second.HealBySpell(&ally, heal, 6000, false) == 6000, "The cancellation fixture did not record actual healing");
    second.RemoveAura(EmpowerEtheralus, healer.GetGUID(), 0, AURA_REMOVE_BY_CANCEL);
    TickHealers(healer, second, 16000);
    Require(!ally.HasAura(EtheralusShield), "Canceling a window or expiring an empty one produced a shield");

    healer.RemoveSpellCooldown(ActivateEtheralus);
    second.RemoveSpellCooldown(ActivateEtheralus);
    UseRing(healer, ring, ActivateEtheralus);
    ally.SetHealth(94000);
    Require(healer.HealBySpell(&ally, heal, 6000, false) == 6000, "The death-persistence fixture did not record actual healing");
    healer.setDeathState(JUST_DIED);
    Require(!healer.IsAlive() && healer.HasAura(EmpowerEtheralus), "The native Etheralus window did not persist on the dead activator");
    TickHealers(healer, second, 16000);
    Require(!healer.HasAura(EtheralusShield) && GetShield(ally, EtheralusShield, healer.GetGUID()) == 750.f &&
        GetShield(second, EtheralusShield, healer.GetGUID()) == 750.f, "The dead activator's shield was lost or included dead recipients");

    auto& soloRing = *visitor.GetItemByEntry(Etheralus);
    visitor.SwapItem(soloRing.GetPos(), uint16(INVENTORY_SLOT_BAG_0 << 8 | EQUIPMENT_SLOT_FINGER1));
    Require(soloRing.IsEquipped(), "The solo wearer did not equip the carried Etheralus");
    visitor.SetLevel(105);
    visitor.RemoveSpellCooldown(ActivateEtheralus);
    UseRing(visitor, soloRing, ActivateEtheralus);
    auto const* solo = visitor.GetAuraEffect(EmpowerEtheralus, EFFECT_0);
    Require(solo && std::abs(solo->GetAmount() - 12.5f) < .02f, "Level 105 must use the matching client tooltip's one-half healing factor");
    visitor.SetHealth(92000);
    Require(visitor.HealBySpell(&visitor, heal, 8000, false) == 8000, "Solo Etheralus did not record the self-heal");
    Tick(visitor, 16000);
    Require(GetShield(visitor, EtheralusShield, visitor.GetGUID()) == 2000.f, "Solo Etheralus did not shield its only eligible target");
    visitor.SetLevel(110);
    visitor.RemoveSpellCooldown(ActivateEtheralus);
    UseRing(visitor, soloRing, ActivateEtheralus);
    auto const* capped = visitor.GetAuraEffect(EmpowerEtheralus, EFFECT_0);
    Require(capped && std::abs(capped->GetAmount() - .25f) < .02f, "Level 110 must use the matching client tooltip's one-percent healing factor");
    std::cout << "PASS Etheralus party and solo use, persisted separate cooldown, scaling, ordinary absorbs, effective and totem heals, split shields, cancellation and death\n";
}

void CheckEtheralus()
{
    SetUnhandledExceptionFilter(EtheralusCrashTrace);
    auto const* update = std::getenv("LEGION_ETHERALUS_UPDATE");
    if (update)
        LoadEtheralusScripts(update);
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original item interaction strings");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    ObjectAccessor::SetGuidSize(HighGuid::Player, FirstHealer + 8);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(402610000);

    Map map(1, 324, 0, DIFFICULTY_NONE);
    Position const position{1147.14f, -4418.26f, 19.09f};
    LootPlayer healer(KeepSession(map, "Etheralus healer"), map, FirstHealer, position);
    PrepareHighmaul(healer, RACE_HUMAN);
    Item& ring = EquipRing(healer, Etheralus);
    if (update)
    {
        CheckEtheralusRaid(map, position, healer, ring);
        return;
    }
    for (auto id : {ActivateEtheralus, EmpowerEtheralus, EtheralusShield})
    {
        auto const* spell = sSpellMgr->GetSpellInfo(id);
        Require(spell, "An original Etheralus spell is missing from the 7.3.5 catalog");
        DumpSpell(*spell);
        std::cout << "CATALOG mask " << spell->GetExplicitTargetMask() << " death persistent " << spell->IsDeathPersistent()
                  << " no percent mods " << spell->HasAttribute(SPELL_ATTR6_NO_DONE_PCT_DAMAGE_MODS) << '\n';
    }
    healer.RemoveSpellCooldown(ActivateEtheralus);
    UseRing(healer, ring, ActivateEtheralus);
    Require(!healer.HasAura(EmpowerEtheralus) && !healer.HasSpellCooldown(ActivateEtheralus),
        "The earlier server did not reproduce a missing Etheralus activation");
    std::cout << "EXPECTED COUNTERFACTUAL the equipped Etheralus produced no empowerment or cooldown\n";
}
}

#ifndef ETHERALUS_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEtheralus, false); }
#endif

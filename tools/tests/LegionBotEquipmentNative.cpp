#include <unordered_map>
#include <unordered_set>
#include <boost/container/static_vector.hpp>
#include "DB2LoadInfo.h"
#include "DB2Store.h"
#include "LegionBotEquipment.h"
#include "LegionBotRotation.h"
#include "LegionBotTalents.h"
#include "LFGMgr.h"
#include "BattlegroundQueue.h"
#include <cassert>
#include <iostream>

int main(int argc, char** argv)
{
    using namespace LegionBotEquipment;
    assert(argc == 2);

    DB2Storage<ItemEntry> items("Item.db2", ItemLoadInfo::Instance());
    DB2Storage<ItemSparseEntry> sparse("ItemSparse.db2", ItemSparseLoadInfo::Instance());
    DB2Storage<ItemEffectEntry> itemEffects("ItemEffect.db2", ItemEffectLoadInfo::Instance());
    DB2Storage<ArtifactEntry> artifacts("Artifact.db2", ArtifactLoadInfo::Instance());
    DB2Storage<ItemChildEquipmentEntry> pairs("ItemChildEquipment.db2", ItemChildEquipmentLoadInfo::Instance());
    DB2Storage<SpellEntry> spells("Spell.db2", SpellLoadInfo::Instance());
    DB2Storage<SpellEffectEntry> spellEffects("SpellEffect.db2", SpellEffectLoadInfo::Instance());
    DB2Storage<ChrSpecializationEntry> specs("ChrSpecialization.db2", ChrSpecializationLoadInfo::Instance());
    DB2Storage<SpecializationSpellsEntry> specSpells("SpecializationSpells.db2", SpecializationSpellsLoadInfo::Instance());
    DB2Storage<TalentEntry> talentRows("Talent.db2", TalentLoadInfo::Instance());
    DB2Storage<PvpTalentEntry> pvpRows("PvpTalent.db2", PvpTalentLoadInfo::Instance());
    DB2Storage<PvpTalentUnlockEntry> pvpUnlocks("PvpTalentUnlock.db2", PvpTalentUnlockLoadInfo::Instance());
    assert(items.Load(argv[1], 0));
    assert(sparse.Load(argv[1], 0));
    assert(itemEffects.Load(argv[1], 0));
    assert(artifacts.Load(argv[1], 0));
    assert(pairs.Load(argv[1], 0));
    assert(spells.Load(argv[1], 0));
    assert(spellEffects.Load(argv[1], 0));
    assert(specs.Load(argv[1], 0));
    assert(specSpells.Load(argv[1], 0));
    assert(talentRows.Load(argv[1], 0));
    assert(pvpRows.Load(argv[1], 0));
    assert(pvpUnlocks.Load(argv[1], 0));

    std::set<uint32> children;
    for (auto const* pair : pairs)
        children.insert(pair->ChildItemID);
    std::set<uint32> specifications;

    std::unordered_map<uint32, std::vector<ItemEffectEntry const*>> effectsByItem;
    for (ItemEffectEntry const* effect : itemEffects)
        effectsByItem[effect->ItemID].push_back(effect);

    ItemTemplate prydaz = {};
    prydaz.BasicData = items.LookupEntry(PrydazItemId);
    prydaz.ExtendedData = sparse.LookupEntry(PrydazItemId);
    assert(prydaz.BasicData && prydaz.ExtendedData && prydaz.GetInventoryType() == INVTYPE_NECK);
    assert(prydaz.IsLegionLegendary() && prydaz.GetExpansion() == EXPANSION_LEGION);
    auto const& prydazEffects = effectsByItem.at(PrydazItemId);
    assert(std::any_of(prydazEffects.begin(), prydazEffects.end(), [](ItemEffectEntry const* effect)
    {
        return effect->TriggerType == ITEM_SPELLTRIGGER_ON_EQUIP && effect->SpellID == PrydazEquipSpellId && !effect->ChrSpecializationID;
    }));

    constexpr uint32 prydazAbsorbSpellId = 207472;
    bool periodicShield = false;
    bool absorbsDamage = false;
    std::set<uint32> nativeAuras;
    for (SpellEffectEntry const* effect : spellEffects)
    {
        if (effect->EffectAura)
            nativeAuras.insert(effect->SpellID);
        if (effect->DifficultyID || effect->EffectIndex || effect->Effect != SPELL_EFFECT_APPLY_AURA)
            continue;
        if (effect->SpellID == PrydazEquipSpellId)
            periodicShield = effect->EffectAura == SPELL_AURA_PERIODIC_TRIGGER_SPELL &&
                effect->EffectAuraPeriod == 30000 && effect->EffectTriggerSpell == prydazAbsorbSpellId;
        if (effect->SpellID == prydazAbsorbSpellId)
            absorbsDamage = effect->EffectAura == SPELL_AURA_SCHOOL_ABSORB && effect->EffectMiscValue[0] == 127;
    }
    assert(periodicShield && absorbsDamage);
    std::cout << "PASS Legion Prydaz neck, automatic equip aura, and periodic all-school absorb\n";

    constexpr std::array<Activity, 5> activities = {
        Activity::OpenWorld, Activity::Dungeon, Activity::Instance, Activity::Keystone, Activity::PvP
    };
    std::array<unsigned, activities.size()> eligibleTrinkets = {};
    unsigned statTrinkets = 0;
    unsigned automaticTrinkets = 0;
    unsigned useTrinkets = 0;
    unsigned mixedTrinkets = 0;
    std::array<unsigned, 7> weaponCounts = {};
    for (ItemSparseEntry const* row : sparse)
    {
        ItemEntry const* basic = items.LookupEntry(row->ID);
        if (basic && row->OverallQualityID == ITEM_QUALITY_ARTIFACT &&
            row->ArtifactID && !children.count(row->ID))
            if (auto const* artifact = artifacts.LookupEntry(row->ArtifactID))
                if (artifact->ChrSpecializationID)
                    specifications.insert(artifact->ChrSpecializationID);
        if (!basic || row->ExpansionID != EXPANSION_LEGION || row->ArtifactID || row->RequiredLevel > 110 ||
            row->ItemLevel > ItemLevelCap(110, Activity::Keystone) || row->OverallQualityID > ITEM_QUALITY_EPIC)
            continue;

        ItemTemplate candidate = {};
        candidate.BasicData = basic;
        candidate.ExtendedData = row;
        if (candidate.GetInventoryType() == INVTYPE_TRINKET)
        {
            if (auto const effects = effectsByItem.find(row->ID); effects != effectsByItem.end())
                candidate.Effects = effects->second;

            bool onUse = false;
            bool automatic = false;
            bool hasSpell = false;
            for (ItemEffectEntry const* effect : candidate.Effects)
                if (effect->SpellID)
                {
                    hasSpell = true;
                    onUse |= effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE;
                    automatic |= effect->TriggerType == ITEM_SPELLTRIGGER_ON_EQUIP ||
                        effect->TriggerType == ITEM_SPELLTRIGGER_CHANCE_ON_HIT;
                }

            bool const eligible = HasOnlyAutomaticTrinketEffects(candidate);
            if (onUse)
                assert(!eligible);
            if (!hasSpell)
                assert(eligible);
            statTrinkets += !hasSpell;
            automaticTrinkets += eligible && automatic;
            useTrinkets += onUse;
            mixedTrinkets += onUse && automatic;

            if (eligible && !row->MaxCount && !row->ScalingStatDistributionID && !candidate.GetDurationInInventory() &&
                !(candidate.GetFlags2() & (ITEM_FLAG2_INTERNAL_ITEM | ITEM_FLAG2_DELETE_ON_LOGIN)) &&
                !(candidate.GetFlags3() & ITEM_FLAG3_PVP_TOURNAMENT_GEAR))
                for (size_t profile = 0; profile < activities.size(); ++profile)
                    eligibleTrinkets[profile] += row->ItemLevel <= ItemLevelCap(110, activities[profile]);
        }
        weaponCounts[0] += WeaponFits(candidate, Style(SPEC_HUNTER_MARKSMAN), false);
        weaponCounts[1] += WeaponFits(candidate, Style(SPEC_HUNTER_SURVIVAL), false);
        weaponCounts[2] += WeaponFits(candidate, Style(SPEC_ROGUE_SUBTLETY), true);
        weaponCounts[3] += WeaponFits(candidate, Style(SPEC_WARRIOR_FURY), true);
        weaponCounts[4] += WeaponFits(candidate, Style(SPEC_WARRIOR_PROTECTION), true);
        weaponCounts[5] += WeaponFits(candidate, Style(SPEC_DEMON_HUNER_HAVOC), true);
        weaponCounts[6] += WeaponFits(candidate, Style(SPEC_PRIEST_HOLY), false);
    }
    for (unsigned count : weaponCounts)
        assert(count > 5);
    for (unsigned count : eligibleTrinkets)
        assert(count >= 2);
    assert(statTrinkets > 0 && automaticTrinkets > 0 && useTrinkets > 0 && mixedTrinkets > 0);
    std::cout << "Legion DB2 trinkets: stats=" << statTrinkets << " automatic=" << automaticTrinkets
        << " on-use=" << useTrinkets << " mixed=" << mixedTrinkets << " eligible by activity=";
    for (unsigned count : eligibleTrinkets)
        std::cout << ' ' << count;
    std::cout << '\n';

    ItemTemplate trinket = {};
    ItemEffectEntry equipEffect = {};
    equipEffect.SpellID = 1;
    equipEffect.TriggerType = ITEM_SPELLTRIGGER_ON_EQUIP;
    ItemEffectEntry hitEffect = equipEffect;
    hitEffect.TriggerType = ITEM_SPELLTRIGGER_CHANCE_ON_HIT;
    ItemEffectEntry useEffect = equipEffect;
    useEffect.TriggerType = ITEM_SPELLTRIGGER_ON_USE;
    trinket.Effects = { &equipEffect, &hitEffect, &useEffect };
    assert(!HasOnlyAutomaticTrinketEffects(trinket));
    useEffect.TriggerType = ITEM_SPELLTRIGGER_ON_NO_DELAY_USE;
    assert(!HasOnlyAutomaticTrinketEffects(trinket));
    useEffect.SpellID = 0;
    assert(HasOnlyAutomaticTrinketEffects(trinket));

    for (auto const* artifact : artifacts)
        if (artifact->ChrSpecializationID && !specifications.count(artifact->ChrSpecializationID))
            std::cerr << "Artifact " << unsigned(artifact->ID) << " missing for spec " << artifact->ChrSpecializationID << '\n';
    assert(specifications.size() == 36);
    for (auto const* pair : pairs)
    {
        ItemSparseEntry const* parent = sparse.LookupEntry(pair->ItemID);
        if (!parent || !parent->ArtifactID)
            continue;
        assert(sparse.LookupEntry(pair->ChildItemID));
        ItemEntry const* parentItem = items.LookupEntry(pair->ItemID);
        assert(parentItem);
        uint8 const parentSlot = ArtifactParentSlot(InventoryType(parentItem->InventoryType));
        assert(pair->ChildItemEquipSlot == (parentSlot == EQUIPMENT_SLOT_MAINHAND ? EQUIPMENT_SLOT_OFFHAND : EQUIPMENT_SLOT_MAINHAND));
    }

    assert(ArmorType(CLASS_HUNTER) == ITEM_SUBCLASS_ARMOR_MAIL);
    assert(ArmorType(CLASS_DEMON_HUNTER) == ITEM_SUBCLASS_ARMOR_LEATHER);
    assert(ArmorType(CLASS_PALADIN) == ITEM_SUBCLASS_ARMOR_PLATE);
    assert(ArmorType(CLASS_MAGE) == ITEM_SUBCLASS_ARMOR_CLOTH);
    assert(ItemLevelCap(1) < ItemLevelCap(100) && ItemLevelCap(100) < ItemLevelCap(110));
    assert(ForDifficulty(DIFFICULTY_NORMAL) == Activity::Dungeon);
    assert(ForDifficulty(DIFFICULTY_HEROIC) == Activity::Instance);
    assert(ForDifficulty(DIFFICULTY_LFR_RAID) == Activity::Instance);
    assert(ForDifficulty(DIFFICULTY_MYTHIC_KEYSTONE) == Activity::Keystone);
    assert(ItemLevelCap(110, Activity::Dungeon) < ItemLevelCap(110, Activity::Instance));
    assert(ItemLevelCap(110, Activity::Instance) < ItemLevelCap(110, Activity::Keystone));

    Item permanent;
    Item temporary;
    assert(!permanent.IsTemporaryBotEquipment());
    temporary.MarkTemporaryBotEquipment();
    assert(temporary.IsTemporaryBotEquipment());
    assert(!temporary.CanBeTraded());
    assert(!temporary.CanBeTraded(true, false));
    CharacterDatabaseTransaction trans;
    temporary.SaveToDB(trans);
    assert(!trans);
    assert(!temporary.IsInUpdateQueue());

    // Native role assignment must retain the requester's chosen role options.
    LFGDungeonsEntry dungeonRow = {};
    dungeonRow.CountTank = 1;
    dungeonRow.CountHealer = 1;
    dungeonRow.CountDamage = 3;
    lfg::LFGDungeonData dungeon;
    dungeon.dbc = &dungeonRow;
    lfg::LfgRoleData const roleData(&dungeon);
    lfg::LfgRolesMap roster = {
        { ObjectGuid::Create<HighGuid::Player>(1), lfg::PLAYER_ROLE_TANK | lfg::PLAYER_ROLE_DAMAGE },
        { ObjectGuid::Create<HighGuid::Player>(2), lfg::PLAYER_ROLE_HEALER },
        { ObjectGuid::Create<HighGuid::Player>(3), lfg::PLAYER_ROLE_DAMAGE },
        { ObjectGuid::Create<HighGuid::Player>(4), lfg::PLAYER_ROLE_DAMAGE },
        { ObjectGuid::Create<HighGuid::Player>(5), lfg::PLAYER_ROLE_DAMAGE }
    };
    uint32 attempts = 0;
    assert(lfg::LFGMgr::CheckGroupRoles(roster, roleData, attempts));
    assert(roster.begin()->second == lfg::PLAYER_ROLE_TANK);
    roster.at(ObjectGuid::Create<HighGuid::Player>(5)) = lfg::PLAYER_ROLE_HEALER;
    attempts = 0;
    assert(!lfg::LFGMgr::CheckGroupRoles(roster, roleData, attempts));

    ObjectGuid const requester = ObjectGuid::Create<HighGuid::Player>(1);
    ObjectGuid const bot = ObjectGuid::Create<HighGuid::Player>(2);
    PlayerQueueInfo playerEntry = {};
    GroupQueueInfo managed = {};
    managed.Players.emplace(bot, &playerEntry);
    managed.FillerRequester = requester;
    BattlegroundQueue::SelectionPool replacement;
    assert(replacement.AddGroup(&managed, 2, false));
    assert(replacement.GetPlayerCount() == 0);
    assert(replacement.AddGroup(&managed, 2));
    assert(replacement.GetPlayerCount() == 1);
    BattlegroundQueue empty;
    assert(!empty.AttachFillerRequester(bot, requester));

    assert(LegionBotRotation::Attacks().size() == 36);
    assert(LegionBotRotation::PvpProfiles().size() == 36);
    assert(LegionBotTalents::Profiles().size() == 36);
    assert(spells.LookupEntry(LegionBotRotation::FlametongueAura));
    assert(nativeAuras.count(LegionBotRotation::FlametongueAura));
    std::map<uint32, std::set<uint32>> nativeOwners;
    for (auto const* spell : specSpells)
        if (spell->SpellID > 0 && spell->SpecID)
            nativeOwners[spell->SpellID].insert(spell->SpecID);
    std::map<std::pair<uint32, uint32>, uint32> honorUnlocks;
    for (auto const* unlock : pvpUnlocks)
        honorUnlocks[{ unlock->TierID, unlock->ColumnIndex }] = unlock->HonorLevel;
    assert(honorUnlocks.size() == MAX_PVP_TALENT_TIERS * MAX_TALENT_COLUMNS);

    unsigned healers = 0;
    for (auto const& [spec, actions] : LegionBotRotation::Attacks())
    {
        assert(specifications.count(spec));
        auto const* record = specs.LookupEntry(spec);
        assert(record);
        assert(actions.size() >= 2);
        auto const& profile = LegionBotTalents::Profiles().at(spec);
        auto const& pvpRotation = LegionBotRotation::PvpProfiles().at(spec);
        for (uint32 spell : { pvpRotation.defensive, pvpRotation.control.spell, pvpRotation.pressure.spell })
        {
            if (!spells.LookupEntry(spell))
                std::cerr << "Missing PvP spell " << spell << " for specialization " << spec << '\n';
            assert(spells.LookupEntry(spell));
        }
        assert(bool(pvpRotation.rescue) == (record->Role == ROLES_HEALER));
        if (pvpRotation.rescue)
            assert(spells.LookupEntry(pvpRotation.rescue));
        assert(profile.pve != profile.pvp);
        for (auto const* build : { &profile.pve, &profile.pvp })
            for (size_t tier = 0; tier < build->size(); ++tier)
            {
                auto const* choice = talentRows.LookupEntry((*build)[tier]);
                assert(choice && choice->TierID == tier && choice->ClassID == record->ClassID &&
                    (!choice->SpecID || choice->SpecID == spec) && spells.LookupEntry(choice->SpellID));
            }
        for (size_t tier = 0; tier < profile.honor.size(); ++tier)
        {
            auto const* choice = pvpRows.LookupEntry(profile.honor[tier]);
            assert(choice && choice->TierID == tier && (!choice->ClassID || choice->ClassID == record->ClassID) &&
                (!choice->SpecID || choice->SpecID == spec) && spells.LookupEntry(choice->SpellID));
            assert(honorUnlocks.at({ choice->TierID, choice->ColumnIndex }) <= 50);
            if (!tier)
                assert(choice->SpellID == LegionBotRotation::GladiatorsMedallion);
        }
        for (auto const& action : actions)
        {
            if (!spells.LookupEntry(action.spell))
                std::cerr << "Missing spell " << action.spell << " for spec " << spec << '\n';
            assert(spells.LookupEntry(action.spell));
            auto const proc = LegionBotRotation::RequiredProc(action.condition);
            for (uint32 aura : { proc.caster, proc.target })
                if (aura)
                {
                    if (!spells.LookupEntry(aura) || !nativeAuras.count(aura))
                        std::cerr << "Invalid proc aura " << aura << " for spell " << action.spell << '\n';
                    assert(spells.LookupEntry(aura) && nativeAuras.count(aura));
                }
            auto const owners = nativeOwners.find(action.spell);
            if (owners != nativeOwners.end() && !owners->second.count(spec))
            {
                std::cerr << "Wrong native specialization for spell " << action.spell << " in spec " << spec << '\n';
                return 1;
            }
            if (action.talent)
            {
                bool matchingTalent = false;
                for (auto const* row : talentRows)
                    if (uint32(row->SpellID) == action.spell && row->ClassID == record->ClassID &&
                        (!row->SpecID || row->SpecID == spec))
                        matchingTalent = true;
                assert(matchingTalent);
            }
        }
        if (uint32 spell = LegionBotRotation::Interrupt(record->ClassID, spec))
            assert(spells.LookupEntry(spell));
        if (record->Role == ROLES_HEALER)
        {
            ++healers;
            assert(spells.LookupEntry(LegionBotRotation::RemoveHarmfulAura(spec)));
        }

        std::set<uint32> talentTiers;
        for (auto const* row : talentRows)
            if (row->ClassID == record->ClassID && (!row->SpecID || row->SpecID == spec) &&
                row->TierID < MAX_TALENT_TIERS && spells.LookupEntry(row->SpellID))
                talentTiers.insert(row->TierID);
        assert(talentTiers.size() == MAX_TALENT_TIERS);

        std::set<uint32> eligibleAt50;
        for (auto const* row : pvpRows)
        {
            if ((row->ClassID && row->ClassID != record->ClassID) || (row->SpecID && row->SpecID != spec) ||
                row->TierID >= MAX_PVP_TALENT_TIERS || row->ColumnIndex >= MAX_TALENT_COLUMNS || !spells.LookupEntry(row->SpellID))
                continue;
            uint32 const honor = honorUnlocks.at({ row->TierID, row->ColumnIndex });
            assert(honor > 0);
            if (honor <= 50)
                eligibleAt50.insert(row->TierID);
        }
        assert(eligibleAt50.size() == MAX_PVP_TALENT_TIERS);
    }
    assert(healers == 6);
    using LegionBotRotation::PvpTargetScore;
    assert(PvpTargetScore(35, 100, true, false) < PvpTargetScore(10, 100, false, false));
    assert(PvpTargetScore(25, 25, false, false) < PvpTargetScore(10, 100, false, false));
    assert(PvpTargetScore(20, 100, false, true) < PvpTargetScore(10, 100, false, false));
    std::cout << "PASS native Legion item data and temporary item save/trade guards\n";
    std::cout << "PASS native Dungeon Finder role assignment for a partial/fill roster\n";
    std::cout << "PASS all 36 Legion artifact specializations and native paired-item slots\n";
    std::cout << "PASS native PvP initial selection, backfill exclusion and missing requester guard\n";
    std::cout << "PASS all 36 spell priorities, proc auras and six healing dispels against Legion DB2\n";
    std::cout << "PASS all 36 classes/specs have seven ordinary and six honor-gated PvP talent rows\n";
    std::cout << "PASS distinct PvE and PvP talent builds and six preferred honor talents for all 36 specializations\n";
    std::cout << "PASS all 36 PvP pressure, defense and control profiles in Legion DB2 and tactical targeting order\n";
}

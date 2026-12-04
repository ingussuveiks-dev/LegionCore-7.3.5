#ifndef LEGION_BOT_EQUIPMENT_H
#define LEGION_BOT_EQUIPMENT_H

#include "DB2Stores.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Random.h"

#include <algorithm>
#include <array>
#include <memory>
#include <vector>

namespace LegionBotEquipment
{
    enum class Activity { OpenWorld, Dungeon, Instance, Keystone, PvP };
    constexpr uint32 PrydazItemId = 132444;
    constexpr uint32 PrydazEquipSpellId = 207428;

    inline Activity ForDifficulty(Difficulty difficulty)
    {
        switch (difficulty)
        {
            case DIFFICULTY_NORMAL: return Activity::Dungeon;
            case DIFFICULTY_HEROIC:
            case DIFFICULTY_MYTHIC_DUNGEON:
            case DIFFICULTY_NORMAL_RAID:
            case DIFFICULTY_HEROIC_RAID:
            case DIFFICULTY_MYTHIC_RAID:
            case DIFFICULTY_LFR:
            case DIFFICULTY_LFR_RAID:
                return Activity::Instance;
            case DIFFICULTY_MYTHIC_KEYSTONE: return Activity::Keystone;
            default: return Activity::OpenWorld;
        }
    }

    inline void Clear(Player& bot)
    {
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item* item = bot.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                if (item->IsTemporaryBotEquipment())
                    bot.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
    }

    inline uint32 ItemLevelCap(uint8 level, Activity activity = Activity::OpenWorld)
    {
        if (level >= 110)
        {
            switch (activity)
            {
                case Activity::Dungeon: return 850;
                case Activity::Instance: return 925;
                case Activity::Keystone: return 955;
                case Activity::PvP: return 900;
                default: return 835;
            }
        }
        if (level <= 60)
            return level * 2 + 6;
        if (level <= 80)
            return level * 3;
        if (level <= 90)
            return level * 5;
        if (level <= 100)
            return 450 + (level - 90) * 23;
        return 680 + (level - 100) * 13;
    }

    inline uint8 ArmorType(uint8 playerClass)
    {
        switch (playerClass)
        {
            case CLASS_WARRIOR:
            case CLASS_PALADIN:
            case CLASS_DEATH_KNIGHT:
                return ITEM_SUBCLASS_ARMOR_PLATE;
            case CLASS_HUNTER:
            case CLASS_SHAMAN:
                return ITEM_SUBCLASS_ARMOR_MAIL;
            case CLASS_ROGUE:
            case CLASS_MONK:
            case CLASS_DRUID:
            case CLASS_DEMON_HUNTER:
                return ITEM_SUBCLASS_ARMOR_LEATHER;
            default:
                return ITEM_SUBCLASS_ARMOR_CLOTH;
        }
    }

    enum class WeaponStyle { Caster, Shield, TwoHand, DualWield, Daggers, Ranged, Fury };

    inline WeaponStyle Style(uint32 spec)
    {
        switch (spec)
        {
            case SPEC_WARRIOR_ARMS:
            case SPEC_PALADIN_RETRIBUTION:
            case SPEC_DK_BLOOD:
            case SPEC_DK_UNHOLY:
            case SPEC_HUNTER_SURVIVAL:
                return WeaponStyle::TwoHand;
            case SPEC_WARRIOR_FURY:
                return WeaponStyle::Fury;
            case SPEC_WARRIOR_PROTECTION:
            case SPEC_PALADIN_PROTECTION:
            case SPEC_PALADIN_HOLY:
                return WeaponStyle::Shield;
            case SPEC_HUNTER_BEASTMASTER:
            case SPEC_HUNTER_MARKSMAN:
                return WeaponStyle::Ranged;
            case SPEC_ROGUE_ASSASSINATION:
            case SPEC_ROGUE_SUBTLETY:
                return WeaponStyle::Daggers;
            case SPEC_ROGUE_COMBAT:
            case SPEC_DK_FROST:
            case SPEC_SHAMAN_ENHANCEMENT:
            case SPEC_MONK_WINDWALKER:
            case SPEC_DEMON_HUNER_HAVOC:
            case SPEC_DEMON_HUNER_VENGEANCE:
                return WeaponStyle::DualWield;
            case SPEC_DRUID_CAT:
            case SPEC_DRUID_BEAR:
            case SPEC_MONK_BREWMASTER:
                return WeaponStyle::TwoHand;
            default:
                return WeaponStyle::Caster;
        }
    }

    inline bool WeaponFits(ItemTemplate const& item, WeaponStyle style, bool offhand)
    {
        InventoryType const type = item.GetInventoryType();
        if (type == INVTYPE_SHIELD || type == INVTYPE_HOLDABLE)
            return offhand && (style == WeaponStyle::Caster || (style == WeaponStyle::Shield && type == INVTYPE_SHIELD));
        if (item.GetClass() != ITEM_CLASS_WEAPON)
            return false;

        uint32 const subclass = item.GetSubClass();
        bool const oneHand = type == INVTYPE_WEAPON || type == (offhand ? INVTYPE_WEAPONOFFHAND : INVTYPE_WEAPONMAINHAND);
        switch (style)
        {
            case WeaponStyle::TwoHand: return !offhand && type == INVTYPE_2HWEAPON;
            case WeaponStyle::Fury: return type == INVTYPE_2HWEAPON && subclass != ITEM_SUBCLASS_WEAPON_POLEARM &&
                subclass != ITEM_SUBCLASS_WEAPON_STAFF;
            case WeaponStyle::Daggers: return oneHand && subclass == ITEM_SUBCLASS_WEAPON_DAGGER;
            case WeaponStyle::Ranged: return !offhand && (type == INVTYPE_RANGED || type == INVTYPE_RANGEDRIGHT) &&
                subclass != ITEM_SUBCLASS_WEAPON_WAND;
            case WeaponStyle::DualWield: return oneHand;
            case WeaponStyle::Shield: return !offhand && oneHand;
            case WeaponStyle::Caster: return !offhand && (oneHand || type == INVTYPE_2HWEAPON || subclass == ITEM_SUBCLASS_WEAPON_WAND);
            default: return false;
        }
    }

    inline uint8 ArtifactParentSlot(InventoryType type)
    {
        return type == INVTYPE_SHIELD || type == INVTYPE_HOLDABLE || type == INVTYPE_WEAPONOFFHAND
            ? EQUIPMENT_SLOT_OFFHAND : EQUIPMENT_SLOT_MAINHAND;
    }

    inline bool HasOnlyAutomaticTrinketEffects(ItemTemplate const& item)
    {
        return std::all_of(item.Effects.begin(), item.Effects.end(), [](ItemEffectEntry const* effect)
        {
            return !effect->SpellID || effect->TriggerType == ITEM_SPELLTRIGGER_ON_EQUIP ||
                effect->TriggerType == ITEM_SPELLTRIGGER_CHANCE_ON_HIT;
        });
    }

    inline bool EquipArtifact(Player& bot, uint32 spec)
    {
        if (bot.GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND) ||
            bot.GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
            return false;

        for (ItemSparseEntry const* row : sItemSparseStore)
        {
            if (!row->ArtifactID || row->OverallQualityID != ITEM_QUALITY_ARTIFACT || sDB2Manager.IsChildItem(row->ID))
                continue;

            auto const* artifact = sArtifactStore.LookupEntry(row->ArtifactID);
            auto const* proto = sObjectMgr->GetItemTemplate(row->ID);
            if (!artifact || artifact->ChrSpecializationID != spec || !proto)
                continue;

            std::unique_ptr<Item> parent(Item::CreateItem(row->ID, 1, &bot));
            uint8 const parentSlot = ArtifactParentSlot(proto->GetInventoryType());
            uint16 parentDest = 0;
            if (!parent || bot.CanEquipItem(parentSlot, parentDest, parent.get(), false) != EQUIP_ERR_OK)
                continue;

            auto const* pair = sDB2Manager.GetItemChildEquipment(row->ID);
            std::unique_ptr<Item> child;
            if (pair)
            {
                uint8 const otherSlot = parentSlot == EQUIPMENT_SLOT_OFFHAND ? EQUIPMENT_SLOT_MAINHAND : EQUIPMENT_SLOT_OFFHAND;
                if (pair->ChildItemEquipSlot != otherSlot || !sObjectMgr->GetItemTemplate(pair->ChildItemID))
                    continue;
                child.reset(Item::CreateItem(pair->ChildItemID, 1, &bot));
                if (!child)
                    continue;

                child->MarkTemporaryBotEquipment();
                child->SetGuidValue(ITEM_FIELD_CREATOR, parent->GetGUID());
                child->SetFlag(ITEM_FIELD_DYNAMIC_FLAGS, ITEM_FLAG_CHILD);
                parent->SetChildItem(child->GetGUID());
                child->CopyArtifactDataFromParent(parent.get());
            }

            parent->MarkTemporaryBotEquipment();
            bot.EquipItem(parentDest, parent.release(), true);
            if (child)
                bot.EquipItem((INVENTORY_SLOT_BAG_0 << 8) | pair->ChildItemEquipSlot, child.release(), true);
            return true;
        }
        return false;
    }

    inline bool Equip(Player& bot, Activity activity = Activity::OpenWorld, bool prioritizeItemLevel = false)
    {
        if (!bot.IsAlive() || bot.isInCombat() || bot.IsNonMeleeSpellCast(false))
            return false;

        Clear(bot);

        uint32 const spec = bot.GetSpecializationId() ? bot.GetSpecializationId() : bot.GetDefaultSpecId();
        uint8 const level = bot.getLevel();
        uint32 const cap = ItemLevelCap(level, activity);
        WeaponStyle const style = Style(spec);
        static std::array<std::vector<ItemTemplate const*>, MAX_INVTYPE> const catalog = []
        {
            std::array<std::vector<ItemTemplate const*>, MAX_INVTYPE> entries;
            for (ItemSparseEntry const* sparse : sItemSparseStore)
                if (ItemTemplate const* item = sObjectMgr->GetItemTemplate(sparse->ID))
                    if (item->GetInventoryType() > INVTYPE_NON_EQUIP && item->GetInventoryType() < MAX_INVTYPE &&
                        (item->GetClass() == ITEM_CLASS_ARMOR || item->GetClass() == ITEM_CLASS_WEAPON) &&
                        !item->GetArtifactID() && !item->GetDurationInInventory() &&
                        ((!sparse->MaxCount && item->GetQuality() <= ITEM_QUALITY_EPIC) || item->IsLegionLegendary()) &&
                        !sparse->ScalingStatDistributionID &&
                        !(item->GetFlags2() & (ITEM_FLAG2_INTERNAL_ITEM | ITEM_FLAG2_DELETE_ON_LOGIN)) &&
                        !(item->GetFlags3() & ITEM_FLAG3_PVP_TOURNAMENT_GEAR) &&
                        (item->GetInventoryType() != INVTYPE_TRINKET || HasOnlyAutomaticTrinketEffects(*item)))
                        entries[item->GetInventoryType()].push_back(item);

            for (auto& items : entries)
                std::sort(items.begin(), items.end(), [](ItemTemplate const* left, ItemTemplate const* right)
                {
                    return left->GetBaseItemLevel() > right->GetBaseItemLevel();
                });
            return entries;
        }();

        auto equipSlot = [&](uint8 slot, std::initializer_list<InventoryType> types, bool matchingArmor,
            bool legendary = false, uint32 requiredItem = 0)
        {
            if (bot.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                return false;

            bool const weaponSlot = slot == EQUIPMENT_SLOT_MAINHAND || slot == EQUIPMENT_SLOT_OFFHAND;
            std::vector<ItemTemplate const*> choices;
            for (InventoryType type : types)
            {
                size_t const typeStart = choices.size();
                for (ItemTemplate const* item : catalog[type])
                {
                    if ((requiredItem && item->GetId() != requiredItem) || item->IsLegionLegendary() != legendary ||
                        (matchingArmor && item->GetSubClass() != ArmorType(bot.getClass())) ||
                        (weaponSlot && !WeaponFits(*item, style, slot == EQUIPMENT_SLOT_OFFHAND)) ||
                        (!legendary && item->GetBaseItemLevel() > cap) || item->GetBaseRequiredLevel() > level ||
                        (level > 100 && item->GetExpansion() != EXPANSION_LEGION) ||
                        !item->IsUsableBySpecialization(spec, level, false) ||
                        bot.CanUseItem(item) != EQUIP_ERR_OK)
                        continue;

                    choices.push_back(item);
                    if (choices.size() == typeStart + 6)
                        break;
                }
            }

            // Keep Raid Finder loadouts near the equipment cap for native queue admission.
            bool const preferHighestLevel = weaponSlot || prioritizeItemLevel;
            if (preferHighestLevel)
                std::sort(choices.begin(), choices.end(), [](ItemTemplate const* left, ItemTemplate const* right)
                {
                    return left->GetBaseItemLevel() > right->GetBaseItemLevel();
                });

            while (!choices.empty())
            {
                auto end = choices.end();
                if (preferHighestLevel)
                {
                    uint32 const bestLevel = choices.front()->GetBaseItemLevel();
                    end = std::partition_point(choices.begin(), end, [bestLevel](ItemTemplate const* item)
                    {
                        return item->GetBaseItemLevel() == bestLevel;
                    });
                }
                auto const choice = choices.begin() + urand(0, uint32(end - choices.begin() - 1));
                std::unique_ptr<Item> item(Item::CreateItem((*choice)->GetId(), 1, &bot));
                choices.erase(choice);
                uint16 dest = 0;
                if (item && bot.CanEquipItem(slot, dest, item.get(), false, true) == EQUIP_ERR_OK)
                {
                    item->MarkTemporaryBotEquipment();
                    bot.EquipItem(dest, item.release(), true);
                    return true;
                }
            }
            return false;
        };

        if (level >= 110 && activity == Activity::Keystone)
        {
            unsigned legendaryCount = 0;
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
                if (Item* item = bot.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    legendaryCount += item->GetTemplate()->IsLegionLegendary();

            // The native unique-equipped checks still apply on realms with stricter limits.
            if (legendaryCount < 2 && bot.isInTankSpec() &&
                equipSlot(EQUIPMENT_SLOT_NECK, { INVTYPE_NECK }, false, true, PrydazItemId))
                ++legendaryCount;
            if (legendaryCount < 2 && equipSlot(EQUIPMENT_SLOT_FINGER1, { INVTYPE_FINGER }, false, true))
                ++legendaryCount;
            if (legendaryCount < 2 && equipSlot(EQUIPMENT_SLOT_NECK, { INVTYPE_NECK }, false, true))
                ++legendaryCount;
            if (legendaryCount < 2 && equipSlot(EQUIPMENT_SLOT_WAIST, { INVTYPE_WAIST }, true, true))
                ++legendaryCount;
            if (legendaryCount < 2)
                equipSlot(EQUIPMENT_SLOT_BACK, { INVTYPE_CLOAK }, false, true);

            EquipArtifact(bot, spec);
        }

        equipSlot(EQUIPMENT_SLOT_HEAD, { INVTYPE_HEAD }, true);
        equipSlot(EQUIPMENT_SLOT_NECK, { INVTYPE_NECK }, false);
        equipSlot(EQUIPMENT_SLOT_SHOULDERS, { INVTYPE_SHOULDERS }, true);
        equipSlot(EQUIPMENT_SLOT_CHEST, { INVTYPE_CHEST, INVTYPE_ROBE }, true);
        equipSlot(EQUIPMENT_SLOT_WAIST, { INVTYPE_WAIST }, true);
        equipSlot(EQUIPMENT_SLOT_LEGS, { INVTYPE_LEGS }, true);
        equipSlot(EQUIPMENT_SLOT_FEET, { INVTYPE_FEET }, true);
        equipSlot(EQUIPMENT_SLOT_WRISTS, { INVTYPE_WRISTS }, true);
        equipSlot(EQUIPMENT_SLOT_HANDS, { INVTYPE_HANDS }, true);
        equipSlot(EQUIPMENT_SLOT_FINGER1, { INVTYPE_FINGER }, false);
        equipSlot(EQUIPMENT_SLOT_FINGER2, { INVTYPE_FINGER }, false);
        equipSlot(EQUIPMENT_SLOT_TRINKET1, { INVTYPE_TRINKET }, false);
        equipSlot(EQUIPMENT_SLOT_TRINKET2, { INVTYPE_TRINKET }, false);
        equipSlot(EQUIPMENT_SLOT_BACK, { INVTYPE_CLOAK }, false);
        equipSlot(EQUIPMENT_SLOT_MAINHAND, { INVTYPE_WEAPON, INVTYPE_WEAPONMAINHAND, INVTYPE_2HWEAPON,
            INVTYPE_RANGED, INVTYPE_RANGEDRIGHT }, false);
        equipSlot(EQUIPMENT_SLOT_OFFHAND, { INVTYPE_WEAPON, INVTYPE_WEAPONOFFHAND, INVTYPE_2HWEAPON,
            INVTYPE_SHIELD, INVTYPE_HOLDABLE }, false);
        bot.UpdateItemLevels();
        return true;
    }
}

#endif

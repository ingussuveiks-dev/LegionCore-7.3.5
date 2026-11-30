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
    inline void Clear(Player& bot)
    {
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item* item = bot.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                if (item->IsTemporaryBotEquipment())
                    bot.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
    }

    inline uint32 ItemLevelCap(uint8 level)
    {
        if (level <= 60)
            return level * 2 + 6;
        if (level <= 80)
            return level * 3;
        if (level <= 90)
            return level * 5;
        if (level <= 100)
            return 450 + (level - 90) * 23;
        return 680 + (level - 100) * 23;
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

    inline void Equip(Player& bot)
    {
        Clear(bot);

        uint32 const spec = bot.GetSpecializationId() ? bot.GetSpecializationId() : bot.GetDefaultSpecId();
        uint8 const level = bot.getLevel();
        WeaponStyle const style = Style(spec);
        static std::array<std::vector<ItemTemplate const*>, MAX_INVTYPE> const catalog = []
        {
            std::array<std::vector<ItemTemplate const*>, MAX_INVTYPE> entries;
            for (ItemSparseEntry const* sparse : sItemSparseStore)
                if (ItemTemplate const* item = sObjectMgr->GetItemTemplate(sparse->ID))
                    if (item->GetInventoryType() > INVTYPE_NON_EQUIP && item->GetInventoryType() < MAX_INVTYPE &&
                        (item->GetClass() == ITEM_CLASS_ARMOR || item->GetClass() == ITEM_CLASS_WEAPON) &&
                        !item->GetArtifactID() && !item->GetDurationInInventory() && !sparse->MaxCount &&
                        !sparse->ScalingStatDistributionID && item->GetQuality() <= ITEM_QUALITY_EPIC &&
                        !(item->GetFlags2() & (ITEM_FLAG2_INTERNAL_ITEM | ITEM_FLAG2_DELETE_ON_LOGIN)) &&
                        !(item->GetFlags3() & ITEM_FLAG3_PVP_TOURNAMENT_GEAR))
                        entries[item->GetInventoryType()].push_back(item);

            for (auto& items : entries)
                std::sort(items.begin(), items.end(), [](ItemTemplate const* left, ItemTemplate const* right)
                {
                    return left->GetBaseItemLevel() > right->GetBaseItemLevel();
                });
            return entries;
        }();

        auto equipSlot = [&](uint8 slot, std::initializer_list<InventoryType> types, bool matchingArmor)
        {
            if (bot.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                return;

            std::vector<ItemTemplate const*> choices;
            for (InventoryType type : types)
            {
                size_t const typeStart = choices.size();
                for (ItemTemplate const* item : catalog[type])
                {
                    if ((matchingArmor && item->GetSubClass() != ArmorType(bot.getClass())) ||
                        (slot >= EQUIPMENT_SLOT_MAINHAND && !WeaponFits(*item, style, slot == EQUIPMENT_SLOT_OFFHAND)) ||
                        item->GetBaseItemLevel() > ItemLevelCap(level) || item->GetBaseRequiredLevel() > level ||
                        (level > 100 && item->GetExpansion() != EXPANSION_LEGION) ||
                        !item->IsUsableBySpecialization(spec, level, false) ||
                        bot.CanUseItem(item) != EQUIP_ERR_OK)
                        continue;

                    choices.push_back(item);
                    if (choices.size() == typeStart + 6)
                        break;
                }
            }

            while (!choices.empty())
            {
                size_t const index = urand(0, uint32(choices.size() - 1));
                std::unique_ptr<Item> item(Item::CreateItem(choices[index]->GetId(), 1, &bot));
                choices[index] = choices.back();
                choices.pop_back();
                uint16 dest = 0;
                if (item && bot.CanEquipItem(slot, dest, item.get(), false, true) == EQUIP_ERR_OK)
                {
                    item->MarkTemporaryBotEquipment();
                    bot.EquipItem(dest, item.release(), true);
                    return;
                }
            }
        };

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
    }
}

#endif

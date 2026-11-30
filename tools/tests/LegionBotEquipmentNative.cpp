#include <unordered_set>
#include "DB2LoadInfo.h"
#include "DB2Store.h"
#include "LegionBotEquipment.h"
#include "LFGMgr.h"
#include <cassert>
#include <iostream>

int main(int argc, char** argv)
{
    using namespace LegionBotEquipment;
    assert(argc == 2);

    DB2Storage<ItemEntry> items("Item.db2", ItemLoadInfo::Instance());
    DB2Storage<ItemSparseEntry> sparse("ItemSparse.db2", ItemSparseLoadInfo::Instance());
    assert(items.Load(argv[1], 0));
    assert(sparse.Load(argv[1], 0));

    std::array<unsigned, 7> weaponCounts = {};
    for (ItemSparseEntry const* row : sparse)
    {
        ItemEntry const* basic = items.LookupEntry(row->ID);
        if (!basic || row->ExpansionID != EXPANSION_LEGION || row->ArtifactID || row->RequiredLevel > 110 ||
            row->ItemLevel > ItemLevelCap(110) || row->OverallQualityID > ITEM_QUALITY_EPIC)
            continue;

        ItemTemplate candidate = {};
        candidate.BasicData = basic;
        candidate.ExtendedData = row;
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

    assert(ArmorType(CLASS_HUNTER) == ITEM_SUBCLASS_ARMOR_MAIL);
    assert(ArmorType(CLASS_DEMON_HUNTER) == ITEM_SUBCLASS_ARMOR_LEATHER);
    assert(ArmorType(CLASS_PALADIN) == ITEM_SUBCLASS_ARMOR_PLATE);
    assert(ArmorType(CLASS_MAGE) == ITEM_SUBCLASS_ARMOR_CLOTH);
    assert(ItemLevelCap(1) < ItemLevelCap(100) && ItemLevelCap(100) < ItemLevelCap(110));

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
    std::cout << "PASS native Legion item data and temporary item save/trade guards\n";
    std::cout << "PASS native Dungeon Finder role assignment for a partial/fill roster\n";
}

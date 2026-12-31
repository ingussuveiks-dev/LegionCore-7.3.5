/*
 * Copyright (C) 2008-2012 TrinityCore <http://www.trinitycore.org/>
 * Copyright (C) 2005-2009 MaNGOS <http://getmangos.com/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AnowynCrystal.h"
#include "ArtifactPackets.h"
#include "BaeldunRescue.h"
#include "WardensWatching.h"
#include "BattlegroundAlteracValley.h"
#include "BarrierToEntry.h"
#include "CellImpl.h"
#include "ChallengeMgr.h"
#include "CharmingDeception.h"
#include "BrokenPrecipice.h"
#include "CreatureAI.h"
#include "CreatureAISelector.h"
#include "DatabaseEnv.h"
#include "DreadscarRitualLoot.h"
#include "DreadmaulPots.h"
#include "DustwallowEggs.h"
#include "ElementalPowerExtraction.h"
#include "FollowingTheYoungHome.h"
#include "GameEventMgr.h"
#include "GameObjectAI.h"
#include <typeinfo>
#include "GameObjectModel.h"
#include "GameObjectPackets.h"
#include "GameTime.h"
#include "Garrison.h"
#include "GoblinEscapePods.h"
#include "GorenTunnels.h"
#include "QuestLootChest.h"
#include "InvisibleRamparts.h"
#include "TanaanEyeOfKilrogg.h"
#include "WorldbreakerTurret.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "GroupMgr.h"
#include "MMapFactory.h"
#include "MMapManager.h"
#include "MapManager.h"
#include "MardumInvasionBanner.h"
#include "TruthguardSaga.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "NazgrimFirstborn.h"
#include "ObjectMgr.h"
#include "ObjectVisitors.hpp"
#include "OutdoorPvPMgr.h"
#include "PlayerDefines.h"
#include "PirateAccuracy.h"
#include "PoolMgr.h"
#include "QuestData.h"
#include "Random.h"
#include "ScenarioMgr.h"
#include "SharasdalLoot.h"
#include "ScriptMgr.h"
#include "ScriptsData.h"
#include "SmartAI.h"
#include "SpellMgr.h"
#include "QuestItemObjectUse.h"
#include "StratholmeWeaponPlans.h"
#include "TotalWar.h"
#include "Unit.h"
#include "UpdateFieldFlags.h"
#include "World.h"

uint32 TotalWar::ActiveQuest(Player const* player)
{
    if (!player || !player->IsAlive() || player->GetTeam() != HORDE)
        return 0;

    for (uint32 quest : {27747u, 28872u})
        if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            return quest;
    return 0;
}

bool TotalWar::CanSmash(GameObject const* keg, Player const* player)
{
    return ActiveQuest(player) && keg && keg->GetEntry() == Keg && keg->GetMapId() == 0 && keg->GetZoneId() == 4922 &&
        keg->GetDBTableGUIDLow() && keg->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER && keg->GetGOInfo()->spellCaster.spell == Smash &&
        keg->isSpawned() && keg->getLootState() == GO_READY &&
        !keg->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
        player->canSeeOrDetect(keg) && keg->IsWithinDistInMap(player, keg->GetInteractionDistance()) && player->IsWithinLOSInMap(keg);
}

namespace
{
uint32 GetGooberQuestForPlayer(GameObject const& object, Player const& player)
{
    uint32 const quest = object.GetGOInfo()->goober.questID;
    if (quest == GoblinEscapePods::MaleQuest && player.getGender() == GENDER_FEMALE &&
        GoblinEscapePods::IsShorePod(object.GetMapId(), object.GetEntry(), object.GetDBTableGUIDLow()))
        return GoblinEscapePods::FemaleQuest;

    // The four shared Gorgrond tunnels list only the Alliance quest in their templates.
    if (quest == GorenTunnels::AllianceQuest && object.GetMapId() == GorenTunnels::MapId && object.GetZoneId() == GorenTunnels::ZoneId &&
        object.GetEntry() >= 231880 && object.GetEntry() <= 231883 && player.GetTeam() == HORDE)
        return GorenTunnels::HordeQuest;

    return quest;
}

bool IsQuestGrainSack(GameObject const& object)
{
    // Pandaria's Stolen Malt Sack and the two quest-only roasted grain chests.
    return object.GetMapId() == 870 &&
        (object.GetEntry() == 210001 || object.GetEntry() == 251422 || object.GetEntry() == 251424);
}

bool IsImperialLotus(GameObject const& object)
{
    // Both Herbal Remedies and Lotus Tea gather the same leaf from this node.
    return object.GetEntry() == 210209 && object.GetGoType() == GAMEOBJECT_TYPE_GATHERING_NODE &&
        object.GetMapId() == 870 && object.GetZoneId() == 6134 && object.GetDBTableGUIDLow();
}

bool IsTwilightSharedLootChest(GameObject const& object)
{
    uint32 const entry = object.GetEntry();
    uint32 lootId;
    switch (entry)
    {
        case 204880:
            lootId = 31293; // Verrall River Muck.
            break;
        case 206289:
        case 206290:
        case 206291:
            lootId = 35330; // Wildhammer Food Stores.
            break;
        case 206674:
        case 206675:
            lootId = 35565; // Twilight Caravan Gatestone.
            break;
        default:
            return false;
    }

    return object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetDBTableGUIDLow() &&
        object.GetMapId() == 0 && object.GetGOInfo()->GetLootId() == lootId && object.GetZoneId() == 4922;
}

bool IsHeartOfTheMagnaron(GameObject const& object)
{
    return object.GetEntry() == 231775 && object.GetGoType() == GAMEOBJECT_TYPE_CHEST &&
        object.GetMapId() == 1116 && object.GetDBTableGUIDLow() == 141123;
}

uint32 GetRequiredLootQuest(GameObject const& object)
{
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetDBTableGUIDLow() && object.GetGOInfo()->GetLootId() == 53300)
    {
        uint32 const quest = object.GetGOInfo()->chest.questID;
        if (object.GetEntry() == 231012 && quest == 34461 && (object.GetMapId() == 1152 || object.GetMapId() == 1153 || object.GetMapId() == 1330))
            return quest;
        if (object.GetEntry() == 231855 && quest == 34587 && object.GetMapId() == 1158)
            return quest;
    }
    if (QuestLootChest::IsEyeHolder(object))
        return 38274;
    if (QuestLootChest::IsBlackMarketShipment(object))
        return 39278;
    if (uint32 const entry = object.GetEntry(); ((entry >= 205250 && entry <= 207259) || entry == 2404120) &&
        object.GetMapId() == 0 && object.GetDBTableGUIDLow() && object.GetZoneId() == 4922)
    {
        uint32 const loot = object.GetGOInfo()->GetLootId();
        if (object.GetGoType() == GAMEOBJECT_TYPE_GATHERING_NODE && entry == 205538 && loot == 205538)
            return 27515; // Thorny Stankroot.
        if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST)
        {
            if (entry == 205250 && loot == 205250)
                return 27177; // Water-Logged Crate.
            if (entry == 205422 && loot == 205422)
                return 27302; // Barrel of Pyreburn Oil.
            if (entry == 205823 && loot == 205823)
                return 27586; // Unexploded Mortar Shell.
            if (entry == 206203 && loot == 35326)
                return 27647; // Sacred Ale Tap.
            if ((entry == 206199 || entry == 206292) && loot == 35331)
                return 27649; // Wildhammer Ale Casks.
            if ((entry == 206295 || entry == 206297 || entry == 206298 || entry == 206299) && loot == 35335)
                return 27742; // Wildhammer kegs.
            if ((entry == 206389 || entry == 206672 || entry == 206673) && loot == 35358)
                return 27814; // Scavenged Dragonmaw gear.
            if ((entry == 206408 && loot == 35469) || (entry == 206410 && loot == 35468) || (entry == 206411 && loot == 35467))
                return 27805; // Small Comforts keepsakes.
            if (entry == 206786 && loot == 206786)
                return 28149; // Windspeaker Pylon.
            if (entry == 206839 && loot == 206839)
                return 28166; // The Light of Souls.
            if (entry == 207259 && loot == 36086)
                return 28593; // Induction Samophlange.
            if (entry == 2404120 && loot == 2404120)
                return 28597; // Cannon Powder.
        }
    }
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetMapId() == 530 && object.GetZoneId() == 3523 &&
        object.GetDBTableGUIDLow() && object.GetGOInfo()->GetLockId() == 1690)
    {
        uint32 const loot = object.GetGOInfo()->GetLootId();
        if ((object.GetEntry() == 183813 || object.GetEntry() == 183814) && loot == 20035)
            return 10206; // Ethereal Technology in the Heap.
        if (object.GetEntry() == 183935 && loot == 20050)
            return 10234; // Fel Reaver Parts in the Scrap Field.
        if (object.GetEntry() == 184031 && loot == 20076)
            return 10267; // Surveying Equipment at Manaforge Duro.
    }
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetEntry() == 183945 && object.GetMapId() == 530 &&
        object.GetZoneId() == 3523 && object.GetAreaId() == 3730 && object.GetDBTableGUIDLow() &&
        object.GetGOInfo()->GetLootId() == 20053)
        return 10239; // Energy Isolation Cubes at Manaforge Coruu.
    if (object.GetEntry() == 195455 && object.GetMapId() == 1 && object.GetZoneId() == 16 &&
        object.GetAreaId() == 1234 && object.GetDBTableGUIDLow())
        return 14201; // Ancient Debris Piles around Lake Mennar.
    if (object.GetEntry() == 195513 && object.GetMapId() == 1 && object.GetDBTableGUIDLow() == 34758)
        return 14216; // Ancient Stone Cask at the bottom of Lake Mennar.
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetEntry() == 195584 && object.GetMapId() == 1 &&
        object.GetDBTableGUIDLow() == 35138 && object.GetGOInfo()->GetLootId() == 195584 &&
        object.GetGOInfo()->chest.questID == 14230)
        return 14230; // Stolen Manual in the Lagash Encampment.
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetEntry() == LivingIreThyme::Plant &&
        object.GetMapId() == 1 && object.GetZoneId() == 16 && object.GetDBTableGUIDLow() &&
        object.GetGOInfo()->GetLootId() == LivingIreThyme::Plant)
        return LivingIreThyme::Quest;
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetEntry() == 195623 && object.GetMapId() == 1 &&
        object.GetZoneId() == 16 && object.GetAreaId() == 4829 && object.GetDBTableGUIDLow() &&
        object.GetGOInfo()->GetLootId() == 195623)
        return 14258; // Goblin Mortar Shells in the Secret Lab.
    if (object.GetEntry() == 201579 && object.GetMapId() == 1 && object.GetDBTableGUIDLow() == 34909)
        return 14270; // Keystone Shard near the Naga Power Stone.
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetMapId() == 1 && object.GetZoneId() == 16 &&
        object.GetAreaId() == 4744 && object.GetDBTableGUIDLow())
    {
        uint32 const loot = object.GetGOInfo()->GetLootId();
        if ((object.GetEntry() == 195447 && loot == 27445) || (object.GetEntry() == 195448 && loot == 27446))
            return 14197; // Iron Stockpiles and Iron Ingots in Mountainfoot Strip Mine.
    }
    if (object.GetEntry() == 209058 && object.GetMapId() == 1 && object.GetZoneId() == 1637)
        return 29401;
    if (object.GetEntry() == 209242 && object.GetMapId() == 0 && object.GetZoneId() == 1519)
        return 29412;
    if (object.GetEntry() == 201871 && object.GetMapId() == 654)
        return 24602; // Disturbed Soil in Gilneas.
    if (object.GetEntry() == QuestionTheSlaves::Coffer && object.GetMapId() == QuestionTheSlaves::MapId &&
        object.GetDBTableGUIDLow() == QuestionTheSlaves::CofferSpawn)
        return QuestionTheSlaves::Quest;
    if (object.GetEntry() == 20691 && object.GetMapId() == 0 && object.GetZoneId() == 33 && object.GetDBTableGUIDLow() == 19430)
        return 26352; // Cozzle's Footlocker in Northern Stranglethorn.
    if (object.GetEntry() == 19022 && object.GetMapId() == 1 && object.GetZoneId() == 331 && object.GetDBTableGUIDLow() == 36093)
        return 26477; // Worn Chest in Ashenvale.
    if (object.GetEntry() == 195111 && object.GetMapId() == 1 && object.GetZoneId() == 331 && object.GetDBTableGUIDLow() == 36593)
        return 26478; // Oso's Chest in Ashenvale.
    if (object.GetEntry() == 196395 && object.GetMapId() == 1 && object.GetZoneId() == 405 &&
        object.GetAreaId() == 607 && object.GetDBTableGUIDLow())
        return 14333; // Defiled Relics in the Valley of Spears.
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetMapId() == 1 && object.GetZoneId() == 490 &&
        object.GetDBTableGUIDLow() && object.GetGOInfo()->chest.questID == 24701 &&
        (object.GetEntry() == 202158 || object.GetEntry() == 202159 || object.GetEntry() == 202160))
        return 24701; // Marshal's Refuse shares one loot table across the three chest models.
    if (object.GetEntry() == 235888 && object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetMapId() == 1116 &&
        object.GetAreaId() == 6850 && object.GetDBTableGUIDLow() && object.GetGOInfo()->chest.questID == 36516)
        return 36516; // Sootweed at Sootstained Mining Camp.
    if (object.GetEntry() == 234235 && object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetMapId() == 1116 &&
        object.GetAreaId() == 7215 && object.GetDBTableGUIDLow() && object.GetGOInfo()->chest.questID == 36287)
        return 36287; // Pilfered Parts at Moonlit Shore.
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetMapId() == 1116 &&
        object.GetAreaId() == 7385 && object.GetDBTableGUIDLow())
    {
        uint32 const quest = object.GetGOInfo()->chest.questID;
        uint32 const entry = object.GetEntry();
        if (quest == 36284 && entry == 234101)
            return quest; // Spore Sacs at Zangar Shore.
        if (quest == 36275 && (entry == 234169 || entry == 234176 || entry == 234178))
            return quest; // Boots, supplies and research journal.
    }
    if (object.GetGoType() == GAMEOBJECT_TYPE_CHEST && object.GetMapId() == 1116 &&
        object.GetAreaId() == 6968 && object.GetDBTableGUIDLow() &&
        (object.GetEntry() == 228577 || object.GetEntry() == 228990 || object.GetEntry() == 229019))
        return 34285; // Owynn's equipment in Bloodmaul Stronghold.
    if (object.GetGoType() == GAMEOBJECT_TYPE_GATHERING_NODE && object.GetDBTableGUIDLow())
    {
        if (object.GetEntry() == 186423 && object.GetMapId() == 1 && object.GetZoneId() == 15)
            return 27189; // Witchbane in Dustwallow Marsh.
        if (object.GetEntry() == 186463 && object.GetMapId() == 1 && object.GetZoneId() == 15)
            return 27413; // Wyrmtail in Dustwallow Marsh.
        if (object.GetEntry() == 181680 && object.GetMapId() == 530 && object.GetZoneId() == 3483)
            return 9442; // Drycap Mushroom in Hellfire Peninsula.
        if (object.GetEntry() == 187902 && object.GetMapId() == 571 && object.GetZoneId() == 3537)
            return 11716; // Bloodspore Carpel in Borean Tundra.
        if (object.GetEntry() == 190399 && object.GetMapId() == 571 && object.GetZoneId() == 66)
            return 12514; // Muddlecap Fungus in Zul'Drak.
        if (object.GetEntry() == 209825 && object.GetMapId() == 870 && object.GetZoneId() == 5785)
            return 29756; // Tidemist Cap in the Jade Forest.
        if (object.GetMapId() == 870)
        {
            uint32 const entry = object.GetEntry();
            uint32 const zone = object.GetZoneId();
            if (zone == 5805 && entry == 209987)
                return 29581; // Dreamleaf Bush in the Valley of the Four Winds.
            if (zone == 5805 && entry == 211025)
                return 30479; // Goldenfire Orchid in the Valley of the Four Winds.
            if (zone == 5842 && (entry == 211517 || entry == 211518))
                return 30790; // Both Snarlvine models.
            if (zone == 5841 && entry == 211684)
                return 30943; // Volatile Blooms in Kun-Lai Summit.
            if (zone == 6138 && entry == 212902)
                return 31086; // Solidified Amber in the Dread Wastes.
        }
    }
    if (object.GetEntry() == 205060 && object.GetGoType() == GAMEOBJECT_TYPE_GATHERING_NODE && object.GetMapId() == 0 &&
        object.GetZoneId() == 28 && object.GetSpellId() == 83105)
        return 26934; // Plague Tangle summoned by a Diseased Black Bear.
    return 0;
}

bool IsQuestLootChest(GameObject const& object)
{
    return IsQuestGrainSack(object) || IsImperialLotus(object) || IsTwilightSharedLootChest(object) || IsHeartOfTheMagnaron(object) ||
        ElementalPowerExtraction::IsChest(object) || GetRequiredLootQuest(object) != 0;
}

bool IsSharasdalPickup(GameObject const& object)
{
    return object.GetMapId() == SharasdalLoot::Map && object.GetEntry() == SharasdalLoot::Chest &&
        object.GetDBTableGUIDLow() == SharasdalLoot::Spawn;
}

bool IsAridenCampObject(GameObject const* object)
{
    if (object->GetMapId() != 0)
        return false;
    switch (object->GetEntry())
    {
        case 245785: case 245786: case 245787: case 245788:
        case 245789: case 245793: case 245794:
            return true;
        default:
            return false;
    }
}

bool CanUseAridenCampObject(GameObject const* object, Player* player)
{
    if (!IsAridenCampObject(object))
        return true;

    if (object->GetEntry() == 245794)
        return player->GetQuestStatus(40606) == QUEST_STATUS_INCOMPLETE;

    if (object->GetEntry() == 245793)
    {
        // This is the separate turn-in/quest-giving journal. Keep it usable
        // through the real handoff and while its next quest is in the log.
        auto involved = sQuestDataStore->GetGOQuestInvolvedRelationBounds(object->GetEntry());
        for (auto itr = involved.first; itr != involved.second; ++itr)
            if (player->GetQuestStatus(itr->second) == QUEST_STATUS_COMPLETE)
                return true;

        auto starts = sQuestDataStore->GetGOQuestRelationBounds(object->GetEntry());
        for (auto itr = starts.first; itr != starts.second; ++itr)
            if (Quest const* quest = sQuestDataStore->GetQuestTemplate(itr->second))
                if (player->GetQuestStatus(itr->second) == QUEST_STATUS_INCOMPLETE ||
                    player->GetQuestStatus(itr->second) == QUEST_STATUS_COMPLETE || player->CanTakeQuest(quest, false))
                    return true;
        return false;
    }

    // Optional clue pages and the combat-triggering journal belong to the
    // investigation stage, shared by the three Dark Rider artifact routes.
    for (uint32 quest : {40604u, 40835u, 40932u})
        if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
            return true;
    return false;
}
}

GameObject::GameObject() : WorldObject(false), m_groupLootTimer(0), m_model(nullptr), m_goValue(), m_spellId(0), m_respawnTime(0), m_respawnDelayTime(300),
m_lootState(GO_NOT_READY), m_spawnedByDefault(true), m_cooldownTime(0), m_prevGoState(GO_STATE_ACTIVE), m_ritualOwner(nullptr), m_usetimes(0), m_DBTableGuid(0), m_goInfo(nullptr),
m_goData(nullptr), m_manual_anim(false), m_isDynActive(false), m_onUse(false), m_actionVector(nullptr), m_AI(nullptr)
{
    m_valuesCount = GAMEOBJECT_END;
    _dynamicValuesCount = GAMEOBJECT_DYNAMIC_END;
    m_objectType |= TYPEMASK_GAMEOBJECT;
    m_objectTypeId = TYPEID_GAMEOBJECT;

    m_updateFlag = UPDATEFLAG_STATIONARY_POSITION | UPDATEFLAG_ROTATION;

    m_IfUpdateTimer = 0;
    m_RateUpdateTimer = MAX_VISIBILITY_DISTANCE;
    m_RateUpdateWait = 0;
    m_packedRotation = 0;

    _animKitId = 0;
    m_stationaryPosition.Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    objectCountInWorld[uint8(HighGuid::GameObject)]++;
}

GameObject::~GameObject()
{
    if (m_goInfo && m_goInfo->type == GAMEOBJECT_TYPE_TRANSPORT)
        delete m_goValue.Transport.StopFrames;

    delete m_AI;
    delete m_model;

    //if (m_uint32Values)                                      // field array can be not exist if GameOBject not loaded
    //    CleanupsBeforeDelete();
    objectCountInWorld[uint8(HighGuid::GameObject)]--;
}

bool GameObject::EnableQuestScopedCollision()
{
    auto scope = GetQuestObjectScope().lock();
    if (IsInWorld() || !HasQuestObjectScope() || !scope || scope->Cancelled || !scope->Owner.IsPlayer())
        return false;
    m_questScopedCollision = true;
    return true;
}

bool GameObject::CanCollideWith(WorldObject const* requester) const
{
    if (!m_questScopedCollision)
        return true;
    auto scope = GetQuestObjectScope().lock();
    if (!requester || !scope || scope->Cancelled)
        return false;
    if (requester->GetGUID() == scope->Owner || requester->GetQuestObjectScope().lock() == scope)
        return true;
    // Ordinary TempSummons need their actual summoner, not only UNIT_FIELD
    // ownership. A bounded native owner walk also accepts nested guardians.
    Unit const* unit = requester->ToUnit();
    for (uint8 depth = 0; unit && depth != 16; ++depth)
    {
        if (unit->GetGUID() == scope->Owner)
            return true;
        unit = unit->GetAnyOwner();
    }
    return false;
}

void GameObject::AIM_Destroy()
{
    delete m_AI;
    m_AI = nullptr;
}

bool GameObject::AIM_Initialize()
{
    AIM_Destroy();

    m_AI = FactorySelector::SelectGameObjectAI(this);
    if (!m_AI)
        return false;

    m_AI->InitializeAI();
    return true;
}

std::string GameObject::GetAIName() const
{
    return sObjectMgr->GetGameObjectTemplate(GetEntry())->AIName;
}

void GameObject::CleanupsBeforeDelete(bool finalCleanup)
{
    WorldObject::CleanupsBeforeDelete(finalCleanup);

    if (IsInWorld())
        RemoveFromWorld();

    if (m_uint32Values)                                      // field array can be not exist if GameOBject not loaded
        RemoveFromOwner();
}

void GameObject::RemoveFromOwner()
{
    ObjectGuid ownerGUID = GetOwnerGUID();
    if (ownerGUID.IsEmpty())
        return;

    if (Unit* owner = ObjectAccessor::GetUnit(*this, ownerGUID))
    {
        owner->RemoveGameObject(this, false);
        ASSERT(!GetOwnerGUID());
        return;
    }

    const char * ownerType = "creature";
    if (ownerGUID.IsPlayer())
        ownerType = "player";
    else if (ownerGUID.IsPet())
        ownerType = "pet";

    TC_LOG_FATAL("misc", "Delete GameObject (GUID: %u Entry: %u SpellId %u LinkedGO %u) that lost references to owner (GUID %lu Type '%s') GO list. Crash possible later.",
        GetGUIDLow(), GetGOInfo()->entry, m_spellId, GetGOInfo()->GetLinkedGameObjectEntry(), ownerGUID.GetCounter(), ownerType);
    SetOwnerGUID(ObjectGuid::Empty);
}

void GameObject::AddToWorld()
{
    ///- Register the gameobject for guid lookup
    if (!IsInWorld())
    {
        if (m_zoneScript)
        {
            m_zoneScript->OnGameObjectCreate(this);
            m_zoneScript->OnGameObjectCreateForScript(this);
        }

        if (auto bg = GetBattleground())
            bg->OnGameObjectCreate(this);

        // Crashed in OpenPVP update, need rework
        // if (auto pvp = sOutdoorPvPMgr->GetOutdoorPvPToZoneId(GetZoneId()))
            // pvp->OnGameObjectCreate(this);

        sObjectAccessor->AddObject(this);
        // The state can be changed after GameObject::Create but before GameObject::AddToWorld
        bool toggledState = GetGoType() == GAMEOBJECT_TYPE_CHEST ? getLootState() == GO_READY : (GetGoState() == GO_STATE_READY || IsTransport());
        if (m_model)
        {
            if (Transport* trans = ToTransport())
                trans->SetDelayedAddModelToMap();
            else
                GetMap()->InsertGameObjectModel(*m_model);
        }

        if (MaxVisible && !GetOwnerGUID())
            if (Map* mapInfo = GetMap())
                mapInfo->AddMaxVisible(this);

        EnableCollision(toggledState);
        WorldObject::AddToWorld();
    }
}

Battleground* GameObject::GetBattleground()
{
    auto map = GetMap();
    if (!map)
        return nullptr;

    auto bgMap = map->ToBgMap();
    if (!bgMap)
        return nullptr;

    return bgMap->GetBG();
}

void GameObject::RemoveFromWorld()
{
    ///- Remove the gameobject from the accessor
    if (IsInWorld())
    {
        auto map = GetMap();
        if (map && !map->IsMapUnload()) // Don`t delete if map unload, this is autoclear when delete map
        {
            if (m_zoneScript)
            {
                m_zoneScript->OnGameObjectRemove(this);
                m_zoneScript->OnGameObjectRemoveForScript(this);
            }

            if (auto bg = GetBattleground())
                bg->OnGameObjectRemove(this);

            if (MaxVisible && !GetOwnerGUID())
                map->RemoveMaxVisible(this);

            RemoveFromOwner();
            if (m_model)
                if (map->ContainsGameObjectModel(*m_model))
                    map->RemoveGameObjectModel(*m_model);
        }

        WorldObject::RemoveFromWorld();
        sObjectAccessor->RemoveObject(this);
    }
}

bool GameObject::Create(ObjectGuid::LowType guidlow, uint32 name_id, Map* map, uint32 phaseMask, Position const& pos, G3D::Quat const& rotation, uint32 animprogress, GOState go_state, uint32 artKit, uint32 aid, GameObjectData const* data)
{
    ASSERT(map);
    SetMap(map);

    Relocate(pos);
    m_stationaryPosition.Relocate(pos);
    if (!IsPositionValid())
    {
        TC_LOG_ERROR("misc", "Gameobject (GUID: %lu Entry: %u) not created. Suggested coordinates isn't valid (X: %f Y: %f)", guidlow, name_id, pos.GetPositionX(), pos.GetPositionY());
        return false;
    }

    SetPhaseMask(phaseMask, false);
    if (data)
        SetPhaseId(data->PhaseID, false);

    SetZoneScript();
    if (m_zoneScript)
    {
        name_id = m_zoneScript->GetGameObjectEntry(guidlow, name_id);
        if (!name_id)
            return false;
    }

    GameObjectTemplate const* goinfo = sObjectMgr->GetGameObjectTemplate(name_id);
    if (!goinfo)
    {
        TC_LOG_ERROR("sql.sql", "Gameobject (GUID: %lu Entry: %u) not created: non-existing entry in `gameobject_template`. Map: %u (X: %f Y: %f Z: %f)", guidlow, name_id, map->GetId(), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ());
        return false;
    }

    m_goInfo = goinfo;

    if (IsTransport()) // Can`t create here
        return false;

    _Create(ObjectGuid::Create<HighGuid::GameObject>(map->GetId(), goinfo->entry, guidlow));

    if (goinfo->type >= MAX_GAMEOBJECT_TYPE)
    {
        TC_LOG_ERROR("sql.sql", "Gameobject (GUID: %lu Entry: %u) not created: non-existing GO type '%u' in `gameobject_template`. It will crash client if created.", guidlow, name_id, goinfo->type);
        return false;
    }

    if (data && map->GetId() == SharasdalLoot::Map && goinfo->entry == SharasdalLoot::Chest &&
        m_DBTableGuid == SharasdalLoot::Spawn)
        SetWorldRotation(rotation.x, rotation.y, rotation.z, rotation.w);
    else
        SetWorldRotationAngles(NormalizeOrientation(GetOrientation()), 0.0f, 0.0f);

    // For most of gameobjects is (0, 0, 0, 1) quaternion, there are only some transports with not standard rotation
    G3D::Quat parentRotation(0.0f, 0.0f, 0.0f, 1.0f);
    SetParentRotation(parentRotation);

    if (data && data->personalSize > 0.0f)   
        SetObjectScale(data->personalSize);
    else
        SetObjectScale(goinfo->size);

    SetUInt32Value(GAMEOBJECT_FIELD_FACTION_TEMPLATE, goinfo->faction);
    SetUInt32Value(GAMEOBJECT_FIELD_FLAGS, goinfo->flags);

    SetEntry(goinfo->entry);

    // set name for logs usage, doesn't affect anything ingame
    SetName(goinfo->name);

    SetDisplayId(goinfo->displayId);

    m_model = CreateModel();
    MMAP::MMapFactory::createOrGetMMapManager()->loadGameObject(goinfo->displayId, sWorld->GetDataPath());

    // GAMEOBJECT_FIELD_BYTES_1, index at 0, 1, 2 and 3
    SetGoType(GameobjectTypes(goinfo->type));
    m_prevGoState = go_state;
    SetGoState(go_state);
    SetGoArtKit(artKit);
    SetGoAnimProgress(animprogress);

    SetAnimKitId(aid);
   
    loot.SetSource(GetGUID());

    if (m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].WorldEffectID)
        m_updateFlag |= UPDATEFLAG_HAS_WORLDEFFECTID;

    if (!m_goInfo->visualQuestID)
    {
        if (m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].StateWorldEffectID)
            SetUInt32Value(GAMEOBJECT_FIELD_STATE_WORLD_EFFECT_ID, m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].StateWorldEffectID);

        if (m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellStateVisualID)
            SetUInt32Value(GAMEOBJECT_FIELD_STATE_SPELL_VISUAL_ID, m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellStateVisualID);
    }

    if (m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellVisualID)
        SetUInt32Value(GAMEOBJECT_FIELD_SPELL_VISUAL_ID, m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellVisualID);

    if (m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellStateAnimID)
        SetUInt32Value(GAMEOBJECT_FIELD_SPAWN_TRACKING_STATE_ANIM_ID, m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellStateAnimID);

    if (m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellStateAnimKitID)
        SetUInt32Value(GAMEOBJECT_FIELD_SPAWN_TRACKING_STATE_ANIM_KIT_ID, m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellStateAnimKitID);

    MaxVisible = m_goInfo->MaxVisible;

    switch (goinfo->type)
    {
        case GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING:
            // TODO: Get the values somehow, no longer in gameobject_template
            m_goValue.Building.Health = goinfo->destructibleBuilding.InteriorVisible ? goinfo->destructibleBuilding.InteriorVisible : 20000;
            m_goValue.Building.MaxHealth = m_goValue.Building.Health;
            SetGoAnimProgress(255);
            SetUInt32Value(GAMEOBJECT_FIELD_PARENT_ROTATION, m_goInfo->destructibleBuilding.DestructibleModelRec);
            break;
        case GAMEOBJECT_TYPE_FISHINGNODE:
            SetGoAnimProgress(255);
            break;
        case GAMEOBJECT_TYPE_TRAP:
            if (GetGOInfo()->trap.stealthed)
            {
                m_stealth.AddFlag(STEALTH_TRAP);
                m_stealth.AddValue(STEALTH_TRAP, 70);
            }

            if (GetGOInfo()->trap.stealthAffected)
            {
                m_invisibility.AddFlag(INVISIBILITY_TRAP);
                m_invisibility.AddValue(INVISIBILITY_TRAP, 300);
            }
            break;
        case GAMEOBJECT_TYPE_PHASEABLE_MO:
            // The Orgrimmar funeral pyre is a static, local-visibility model.
            // Updating its cell without a nearby player keeps the staged battle running.
            if (MaxVisible || name_id != 258064 || m_DBTableGuid != 131298 || map->GetId() != 1)
                setActive(true);
            SetWorldObject(true);
            break;
        case GAMEOBJECT_TYPE_CAPTURE_POINT:
            SetUInt32Value(GAMEOBJECT_FIELD_SPELL_VISUAL_ID, m_goInfo->capturePoint.SpellVisual1);
            break;
        default:
            SetGoAnimProgress(animprogress);
            break;
    }

    LastUsedScriptID = GetGOInfo()->ScriptId;
    AIM_Initialize();

    m_actionVector = sObjectMgr->GetGameObjectActionData(name_id);
    if (m_actionVector && !m_actionVector->empty())
    {
        m_actionActive = true;
        for (auto const& itr : *m_actionVector)
            if (m_maxActionDistance < itr.Distance)
                m_maxActionDistance = itr.Distance;
    }

    return true;
}

GameObject* GameObject::CreateGameObject(uint32 entry, Map* map, Position const& pos, G3D::Quat const& rotation, uint32 animProgress, GOState goState, uint32 artKit)
{
    if (!sObjectMgr->GetGameObjectTemplate(entry))
        return nullptr;

    auto lowGuid = sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate();
    auto go = sObjectMgr->IsStaticTransport(entry) ? new StaticTransport : new GameObject;
    if (!go->Create(lowGuid, entry, map, PHASEMASK_NORMAL, pos, rotation, animProgress, goState, artKit))
    {
        delete go;
        return nullptr;
    }

    return go;
}

Player* WardensWatching::GetOwner(Unit const* warden)
{
    auto const* summon = warden ? warden->ToTempSummon() : nullptr;
    if (!summon || summon->GetEntry() != WardenEntry || summon->GetMapId() != MapId ||
        summon->GetUInt32Value(UNIT_FIELD_CREATED_BY_SPELL) != SummonWarden || !summon->IsAlive() ||
        !summon->HasQuestObjectScope() || summon->IsQuestObjectExpired() || summon->IsDespawn())
        return nullptr;

    Unit* summoner = summon->GetSummoner();
    Player* owner = summoner ? summoner->ToPlayer() : nullptr;
    return owner && owner->IsAlive() && owner->IsInMap(summon) && owner->InSamePhase(summon) &&
        owner->GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE ? owner : nullptr;
}

Creature* WardensWatching::GetTrapVictim(GameObject const& trap)
{
    Unit* warden = trap.GetOwner();
    Player* owner = GetOwner(warden);
    if (!owner || trap.GetEntry() != Trap || trap.GetSpellId() != SetTrap || trap.IsQuestObjectExpired() ||
        trap.GetQuestObjectScope().lock() != warden->GetQuestObjectScope().lock())
        return nullptr;

    auto* victim = trap.GetMap()->GetCreature(trap.AI()->GetGUID(0));
    if (!victim || !IsDruid(victim->GetEntry()) || !victim->IsAlive() || !victim->isInCombat() ||
        victim->HealthAbovePct(CaptureHealth) || victim->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE) ||
        !trap.InSamePhase(victim) || trap.GetExactDist(victim) > TrapRadius || !trap.IsWithinLOSInMap(victim))
        return nullptr;

    if (victim->hasLootRecipient() ? !victim->isTappedBy(owner) :
        (victim->getVictim() != owner && victim->getVictim() != warden))
        return nullptr;
    return victim;
}

void GameObject::Update(uint32 diff)
{
    if (IsQuestObjectExpired())
    {
        Delete();
        return;
    }
    if (m_isUpdate)
        return;

    m_isUpdate = true;

    if (!AI())
    {
        if (!AIM_Initialize())
            TC_LOG_ERROR("misc", "Could not initialize GameObjectAI");
    } else
        AI()->UpdateAI(diff);

    // if (!isInCombat()) // Update creature if need
    {
        // if (m_RateUpdateWait <= diff)
        // {
            // m_RateUpdateTimer = MAX_VISIBILITY_DISTANCE;
            // m_RateUpdateWait = 15 * IN_MILLISECONDS;
        // }
        // else
            // m_RateUpdateWait -= diff;

        m_Functions.Update(diff);
        
        uint32 updateDiff = m_RateUpdateTimer * 5;
        if (updateDiff < sWorld->getIntConfig(CONFIG_INTERVAL_OBJECT_UPDATE))
            updateDiff = sWorld->getIntConfig(CONFIG_INTERVAL_OBJECT_UPDATE);

        m_IfUpdateTimer += diff;
        if (m_IfUpdateTimer > updateDiff)
        {
            diff = m_IfUpdateTimer;
            m_IfUpdateTimer = 0;
        }
        else
        {
            m_isUpdate = false;
            return;
        }
    }

    if (m_actionTimeCheck <= diff)
    {
        m_actionTimeCheck = 2500;
        GameObjectAction();
    }
    else
        m_actionTimeCheck -= diff;


    switch (m_lootState)
    {
        case GO_NOT_READY:
        {
            switch (GetGoType())
            {
                case GAMEOBJECT_TYPE_TRAP:
                {
                    // Arming Time for GAMEOBJECT_TYPE_TRAP (6)
                    GameObjectTemplate const* goInfo = GetGOInfo();
                    if (goInfo->trap.charges == 2)
                        m_cooldownTime = GameTime::GetGameTime() + 10;   // Hardcoded tooltip value
                    else if (Unit* owner = GetOwner())
                    {
                        if (owner->isInCombat())
                            m_cooldownTime = GameTime::GetGameTime() + 1;
                    }
                    m_lootState = GO_READY;
                    break;
                }
                case GAMEOBJECT_TYPE_FISHINGNODE:
                {
                    // fishing code (bobber ready)
                    if (GameTime::GetGameTime() > m_respawnTime - FISHING_BOBBER_READY_TIME)
                    {
                        // splash bobber (bobber ready now)
                        Unit* caster = GetOwner();
                        if (caster && caster->IsPlayer())
                        {
                            SetGoState(GO_STATE_ACTIVE);
                            SetUInt32Value(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NODESPAWN);

                            UpdateData udata(caster->GetMapId());
                            WorldPacket packet;
                            BuildValuesUpdateBlockForPlayer(&udata, caster->ToPlayer());
                            if (udata.BuildPacket(&packet))
                                caster->ToPlayer()->GetSession()->SendPacket(&packet);

                            SendCustomAnim(0);
                        }

                        m_lootState = GO_READY;                 // can be successfully open with some chance
                    }
                    m_isUpdate = false;
                    return;
                }
                default:
                    m_lootState = GO_READY;                         // for other GOis same switched without delay to GO_READY
                    break;
            }
            // NO BREAK for switch (m_lootState)
        }
        case GO_READY:
        {
            if (m_respawnTime > 0)                          // timer on
            {
                time_t now = GameTime::GetGameTime();
                if (m_respawnTime <= now)            // timer expired
                {
                    ObjectGuid dbtableHighGuid = ObjectGuid::Create<HighGuid::GameObject>(GetMapId(), GetEntry(), m_DBTableGuid);
                    time_t linkedRespawntime = GetMap()->GetLinkedRespawnTime(dbtableHighGuid);
                    if (linkedRespawntime)             // Can't respawn, the master is dead
                    {
                        ObjectGuid targetGuid = sObjectMgr->GetLinkedRespawnGuid(dbtableHighGuid);
                        if (targetGuid == dbtableHighGuid) // if linking self, never respawn (check delayed to next day)
                            SetRespawnTime(DAY);
                        else
                            m_respawnTime = (now > linkedRespawntime ? now : linkedRespawntime)+urand(5, MINUTE); // else copy time from master and add a little
                        SaveRespawnTime(); // also save to DB immediately
                        m_isUpdate = false;
                        return;
                    }

                    m_respawnTime = 0;
                    m_SkillupList.clear();
                    m_usetimes = 0;

                    switch (GetGoType())
                    {
                        case GAMEOBJECT_TYPE_FISHINGNODE:   //  can't fish now
                        {
                            Unit* caster = GetOwner();
                            if (caster && caster->IsPlayer())
                            {
                                caster->ToPlayer()->RemoveGameObject(this, false);
                                caster->ToPlayer()->SendDirectMessage(WorldPackets::GameObject::FishNotHooked().Write());
                            }
                            // can be delete
                            m_lootState = GO_JUST_DEACTIVATED;
                            m_isUpdate = false;
                            return;
                        }
                        case GAMEOBJECT_TYPE_DOOR:
                        case GAMEOBJECT_TYPE_BUTTON:
                            //we need to open doors if they are closed (add there another condition if this code breaks some usage, but it need to be here for battlegrounds)
                            if (GetGoState() != GO_STATE_READY)
                                ResetDoorOrButton();
                            //flags in AB are type_button and we need to add them here so no break!
                        default:
                            if (!m_spawnedByDefault)        // despawn timer
                            {
                                                            // can be despawned or destroyed
                                SetLootState(GO_JUST_DEACTIVATED);
                                m_isUpdate = false;
                                return;
                            }
                                                            // respawn timer
                            uint32 poolid = GetDBTableGUIDLow() ? sPoolMgr->IsPartOfAPool<GameObject>(GetDBTableGUIDLow()) : 0;
                            if (poolid)
                                sPoolMgr->UpdatePool<GameObject>(poolid, GetDBTableGUIDLow());
                            else
                                GetMap()->AddToMap(this);
                            break;
                    }
                }
            }

            if (isSpawned())
            {
                // traps can have time and can not have
                GameObjectTemplate const* goInfo = GetGOInfo();
                if (goInfo->type == GAMEOBJECT_TYPE_TRAP)
                {
                    if (m_cooldownTime >= GameTime::GetGameTime())
                    {
                        m_isUpdate = false;
                        return;
                    }

                    if (GetEntry() == WardensWatching::Trap && GetSpellId() == WardensWatching::SetTrap)
                    {
                        if (auto* victim = WardensWatching::GetTrapVictim(*this);
                            victim && CastSpell(victim, goInfo->trap.spell) == SPELL_CAST_OK && victim->HasAura(WardensWatching::TrapRoot))
                            SetLootState(GO_JUST_DEACTIVATED);
                        break;
                    }

                    // Type 2 - Bomb (will go away after casting it's spell)
                    if (goInfo->trap.charges == 2)
                    {
                        if (goInfo->trap.spell)
                            CastSpell(nullptr, goInfo->trap.spell);  // FIXME: null target won't work for target type 1
                        SetLootState(GO_JUST_DEACTIVATED);
                        break;
                    }
                    // Type 0 and 1 - trap (type 0 will not get removed after casting a spell)
                    Unit* owner = GetOwner();
                    Unit* ok = nullptr;                            // pointer to appropriate target if found any

                    bool IsBattlegroundTrap = false;
                    //FIXME: this is activation radius (in different casting radius that must be selected from spell data)
                    //TODO: move activated state code (cast itself) to GO_ACTIVATED, in this place only check activating and set state
                    float radius = static_cast<float>(goInfo->trap.radius) / 3 * 2;
                    if (!radius)
                    {
                        if (goInfo->trap.cooldown != 3)            // cast in other case (at some triggering/linked go/etc explicit call)
                        {
                            m_isUpdate = false;
                            return;
                        }
                        if (m_respawnTime > 0)
                            break;

                        radius = static_cast<float>(goInfo->trap.cooldown);       // battlegrounds gameobjects has data2 == 0 && data5 == 3
                        IsBattlegroundTrap = true;

                        if (!radius)
                        {
                            m_isUpdate = false;
                            return;
                        }
                    }

                    // Note: this hack with search required until GO casting not implemented
                    // search unfriendly creature
                    if (owner)                    // hunter trap
                    {
                        Trinity::AnyUnfriendlyNoTotemUnitInObjectRangeCheck checker(this, owner, radius);
                        Trinity::UnitSearcher<Trinity::AnyUnfriendlyNoTotemUnitInObjectRangeCheck> searcher(this, ok, checker);
                        Trinity::VisitNearbyGridObject(this, radius, searcher);
                        if (!ok) 
                            Trinity::VisitNearbyWorldObject(this, radius, searcher);
                    }
                    else                                        // environmental trap
                    {
                        // environmental damage spells already have around enemies targeting but this not help in case not existed GO casting support
                        // affect only players
                        Player* player = nullptr;
                        Trinity::AnyPlayerInObjectRangeCheck checker(this, radius);
                        Trinity::PlayerSearcher<Trinity::AnyPlayerInObjectRangeCheck> searcher(this, player, checker);
                        Trinity::VisitNearbyWorldObject(this, radius, searcher);
                        ok = player;
                    }

                    if (ok)
                    {
                        if (Player* tmpPlayer = ok->ToPlayer())
                            if (tmpPlayer->IsSpectator())
                            {
                                m_isUpdate = false;
                                return;
                            }

                        Unit* caster = owner ? owner : ok;

                        int32 targetVis = ok->m_serverSideVisibility.GetValue(SERVERSIDE_VISIBILITY_DUEL);
                        int32 casterVis = caster->m_serverSideVisibility.GetValue(SERVERSIDE_VISIBILITY_DUEL);

                        if (targetVis == 1 || casterVis == 1 || targetVis > 1 && casterVis > 1 && targetVis != casterVis)
                        {
                            m_isUpdate = false;
                            return;
                        }

                        // some traps do not have spell but should be triggered
                        if (goInfo->trap.spell)
                            CastSpell(ok, goInfo->trap.spell);

                        m_cooldownTime = GameTime::GetGameTime() + (goInfo->trap.cooldown ? goInfo->trap.cooldown :  uint32(4));   // template or 4 seconds

                        if (goInfo->trap.charges == 1)
                            SetLootState(GO_JUST_DEACTIVATED);

                        if (IsBattlegroundTrap && ok->IsPlayer())
                        {
                            //Battleground gameobjects case
                            if (ok->ToPlayer()->InBattleground())
                                if (Battleground* bg = ok->ToPlayer()->GetBattleground())
                                    bg->HandleTriggerBuff(GetGUID());
                        }
                    }
                }
                else if (uint32 max_charges = goInfo->GetCharges())
                {
                    if (m_usetimes >= max_charges)
                    {
                        m_usetimes = 0;
                        SetLootState(GO_JUST_DEACTIVATED);      // can be despawned or destroyed
                    }
                }
            }

            break;
        }
        case GO_ACTIVATED:
        {
            switch (GetGoType())
            {
                case GAMEOBJECT_TYPE_DOOR:
                case GAMEOBJECT_TYPE_BUTTON:
                    if (GetGOInfo()->GetAutoCloseTime() && m_cooldownTime < GameTime::GetGameTime())
                        ResetDoorOrButton();
                    break;
                case GAMEOBJECT_TYPE_GOOBER:
                    if (m_cooldownTime < GameTime::GetGameTime())
                    {
                        RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);

                        SetLootState(GO_JUST_DEACTIVATED);
                        m_cooldownTime = 0;
                    }
                    break;
                case GAMEOBJECT_TYPE_CHEST:
                    if (m_groupLootTimer)
                    {
                        if (m_groupLootTimer <= diff)
                        {
                            if (Group* group = sGroupMgr->GetGroupByGUID(lootingGroupLowGUID))
                                group->EndRoll(&loot);
                            m_groupLootTimer = 0;
                            lootingGroupLowGUID.Clear();
                        }
                        else 
                            m_groupLootTimer -= diff;
                    }
                default:
                    break;
            }
            break;
        }
        case GO_JUST_DEACTIVATED:
        {
            //if Gameobject should cast spell, then this, but some GOs (type = 10) should be destroyed
            if (GetGoType() == GAMEOBJECT_TYPE_GOOBER)
            {
                if (uint32 spellId = GetGOInfo()->goober.spell)
                {
                    for (auto m_unique_user : m_unique_users)
                        if (Player* owner = ObjectAccessor::GetPlayer(*this, m_unique_user))
                            owner->CastSpell(owner, spellId, false);

                    m_unique_users.clear();
                    m_usetimes = 0;
                }

                //any return here in case battleground traps
                if (GetGOInfo()->flags & GO_FLAG_NODESPAWN)
                {
                    // Test: This falg on Mop perfome despoan go with some animation
                    // Should despawn some go with animations.
                    if (GetGOInfo()->IsDespawnAtAction() && m_respawnDelayTime > 0)
                    {
                        SendObjectDeSpawnAnim(GetGUID());
                        m_respawnTime = GameTime::GetGameTime() + m_respawnDelayTime;
                        UpdateObjectVisibility();
                        loot.clear();
                    }
                    //CD for using. not need as we set this state after CD launched. So just set ready state.
                    SetGoState(GO_STATE_READY);
                    SetLootState(GO_READY);
                    m_isUpdate = false;
                    return;
                }

                SetGoState(GO_STATE_READY);
            }

            loot.clear();

            //! If this is summoned by a spell with ie. SPELL_EFFECT_SUMMON_OBJECT_WILD, with or without owner, we check respawn criteria based on spell
            //! The GetOwnerGUID() check is mostly for compatibility with hacky scripts - 99% of the time summoning should be done trough spells.
            //! If object is tmp spawn no need collect him all time in depawn mode.
            if (GetSpellId() || GetOwnerGUID() || !m_spawnedByDefault)
            {
                SetRespawnTime(0);
                Delete();
                m_isUpdate = false;
                return;
            }

            SetLootState(GO_READY);

            //burning flags in some battlegrounds, if you find better condition, just add it
            if (GetGOInfo()->IsDespawnAtAction() || GetGoAnimProgress() > 0)
            {
                SendObjectDeSpawnAnim(GetGUID());
                //reset flags
                SetUInt32Value(GAMEOBJECT_FIELD_FLAGS, GetGOInfo()->flags);
            }

            //! depr. see above
            if (!m_spawnedByDefault)
            {
                m_respawnTime = 0;
                UpdateObjectVisibility();
                m_isUpdate = false;
                return;
            }

            int32 _respawnDelay = m_respawnDelayTime;
            if (sWorld->getBoolConfig(CONFIG_RESPAWN_FROM_PLAYER_ENABLED))
            {
                if (_respawnDelay <= 600 && GetGOData() && !GetGOInfo()->GetXpLevel() && !GetMap()->Instanceable()) // квестовые ГО и прочий шлак
                {
                    uint32 targetCount = GetPlayerFromArea(GetGOData()->areaId);
                    if (targetCount)
                    {
                        if (targetCount >= sWorld->getIntConfig(CONFIG_RESPAWN_FROM_PLAYER_COUNT))
                            _respawnDelay /= targetCount; // грубый рассчет, конечно, но лучше уж..

                        if (_respawnDelay < 10)
                            _respawnDelay = urand(10, 15);
                    }
                }
            }
            m_respawnTime = GameTime::GetGameTime() + _respawnDelay;

            // if option not set then object will be saved at grid unload
            if (sWorld->getBoolConfig(CONFIG_SAVE_RESPAWN_TIME_IMMEDIATELY))
                SaveRespawnTime();

            UpdateObjectVisibility();
            break;
        }
    }
    m_isUpdate = false;
}

void GameObject::Refresh()
{
    // not refresh despawned not casted GO (despawned casted GO destroyed in all cases anyway)
    if (m_respawnTime > 0 && m_spawnedByDefault)
        return;

    if (isSpawned())
        GetMap()->AddToMap(this);
}

void GameObject::AddUniqueUse(Player* player)
{
    AddUse();
    m_unique_users.insert(player->GetGUID());
}

void GameObject::AddUse()
{
    ++m_usetimes;
}

uint32 GameObject::GetUseCount() const
{
    return m_usetimes;
}

uint32 GameObject::GetUniqueUseCount() const
{
    return m_unique_users.size();
}

void GameObject::JoinDreadscarRitual(Player& participant)
{
    constexpr uint32 DreadscarRift = 1107, RitualChannel = 223922, RitualCompleted = 224235, Sacrifice = 224677;
    constexpr std::array<uint32, 8> RitualDemons{112374,112376,112377,112378,112380,112385,112397,112399};
    auto* owner = GetOwner();
    auto* caster = owner ? owner->ToPlayer() : nullptr;
    auto const* channel = caster ? caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL) : nullptr;
    if (GetMapId() != DreadscarRift || !IsInDist(3472.19f, 1484.69f, 434.726f, 50.0f) ||
        getLootState() == GO_JUST_DEACTIVATED || !channel || channel->GetSpellInfo()->Id != RitualChannel)
        return;

    auto canJoin = [this, caster](Player const* member)
    {
        return member && member->IsAlive() && member->getClass() == CLASS_WARLOCK &&
            member->IsWithinDistInMap(this, INTERACTION_DISTANCE) && member->IsInSameRaidWith(caster);
    };
    if (&participant == caster || !canJoin(caster) || !canJoin(&participant))
        return;

    for (auto itr = m_unique_users.begin(); itr != m_unique_users.end();)
        if (canJoin(ObjectAccessor::GetPlayer(*this, *itr)))
            ++itr;
        else
            itr = m_unique_users.erase(itr);

    AddUniqueUse(&participant);
    if (GetUniqueUseCount() != 3 || !m_unique_users.count(caster->GetGUID()))
        return;

    auto const demonEntry = Trinity::Containers::SelectRandomContainerElement(RitualDemons);
    auto* demon = SummonCreature(demonEntry, GetPosition(), TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 5 * MINUTE * IN_MILLISECONDS);
    if (!demon)
    {
        m_unique_users.erase(participant.GetGUID());
        return;
    }

    SetLootState(GO_JUST_DEACTIVATED);
    caster->FinishSpell(CURRENT_CHANNELED_SPELL);
    demon->SetCustomData(DreadscarRitualLoot::DailyQuest);
    // The summon is the ritual's cast criterion for the channeler and the two assistants.
    for (auto const& guid : m_unique_users)
    {
        demon->AddToLootList(guid);
        if (auto* member = ObjectAccessor::GetPlayer(*this, guid))
            member->UpdateAchievementCriteria(CRITERIA_TYPE_CAST_SPELL, RitualCompleted);
    }

    if (auto* victim = ObjectAccessor::GetPlayer(*this, Trinity::Containers::SelectRandomContainerElement(m_unique_users)))
        caster->CastSpell(victim, Sacrifice, true);
}

void GameObject::Delete()
{
    if (auto mapInfo = GetMap())
        if (mapInfo->IsMapUnload())
            return;

    SetLootState(GO_NOT_READY);
    RemoveFromOwner();

    SendObjectDeSpawnAnim(GetGUID());

    SetGoState(GO_STATE_READY);
    SetUInt32Value(GAMEOBJECT_FIELD_FLAGS, GetGOInfo()->flags);

    if (auto poolid = GetDBTableGUIDLow() ? sPoolMgr->IsPartOfAPool<GameObject>(GetDBTableGUIDLow()) : 0)
        sPoolMgr->UpdatePool<GameObject>(poolid, GetDBTableGUIDLow());
    else
        AddObjectToRemoveList();
}

void GameObject::getFishLoot(Loot* fishloot, Player* loot_owner)
{
    fishloot->clear();

    uint32 zone, subzone;
    GetZoneAndAreaId(zone, subzone);
    fishloot->objGuid = GetGUID();

    // if subzone loot exist use it
    if (!fishloot->FillLoot(subzone, LootTemplates_Fishing, loot_owner, true, true, this))
        // else use zone loot (must exist in like case)
        fishloot->FillLoot(zone, LootTemplates_Fishing, loot_owner, true, false, this);
}

void GameObject::SaveToDB()
{
    // this should only be used when the gameobject has already been loaded
    // preferably after adding to map, because mapid may not be valid otherwise
    GameObjectData const* data = sObjectMgr->GetGOData(m_DBTableGuid);
    if (!data)
    {
        TC_LOG_ERROR("misc", "GameObject::SaveToDB failed, cannot get gameobject data!");
        return;
    }

    SaveToDB(GetMapId(), data->spawnMask, data->phaseMask);
}

void GameObject::SaveToDB(uint32 mapid, uint64 spawnMask, uint32 phaseMask)
{
    auto goI = GetGOInfo();
    if (!goI)
        return;

    if (!m_DBTableGuid)
        m_DBTableGuid = GetGUID().GetGUIDLow();
    // update in loaded data (changing data only in this place)
    GameObjectData& data = sObjectMgr->NewGOData(m_DBTableGuid);

    uint32 zoneId = 0;
    uint32 areaId = 0;
    sMapMgr->GetZoneAndAreaId(zoneId, areaId, mapid, GetPositionX(), GetPositionY(), GetPositionZ());

    // data->guid = guid must not be updated at save
    data.id = GetEntry();
    data.mapid = mapid;
    data.zoneId = zoneId;
    data.areaId = areaId;
    data.phaseMask = phaseMask;
    data.posX = GetPositionX();
    data.posY = GetPositionY();
    data.posZ = GetPositionZ();
    data.orientation = GetOrientation();
    data.rotation = m_worldRotation;
    data.spawntimesecs = m_spawnedByDefault ? m_respawnDelayTime : -static_cast<int32>(m_respawnDelayTime);
    data.animprogress = GetGoAnimProgress();
    data.go_state = GetGoState();
    data.spawnMask = spawnMask;
    data.artKit = GetGoArtKit();
    data.MaxVisible = m_goInfo ? m_goInfo->MaxVisible : false;

    // Update in DB
    WorldDatabaseTransaction trans = WorldDatabase.BeginTransaction();

    uint8 index = 0;

    WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_DEL_GAMEOBJECT);
    stmt->setUInt64(0, m_DBTableGuid);
    trans->Append(stmt);

    stmt = WorldDatabase.GetPreparedStatement(WORLD_INS_GAMEOBJECT);
    stmt->setUInt64(index++, m_DBTableGuid);
    stmt->setUInt32(index++, GetEntry());
    stmt->setUInt16(index++, uint16(mapid));
    stmt->setUInt16(index++, zoneId);
    stmt->setUInt16(index++, areaId);
    stmt->setUInt64(index++, spawnMask);
    stmt->setUInt16(index++, uint16(GetPhaseMask()));
    stmt->setFloat(index++, GetPositionX());
    stmt->setFloat(index++, GetPositionY());
    stmt->setFloat(index++, GetPositionZ());
    stmt->setFloat(index++, GetOrientation());
    stmt->setFloat(index++, m_worldRotation.x);
    stmt->setFloat(index++, m_worldRotation.y);
    stmt->setFloat(index++, m_worldRotation.z);
    stmt->setFloat(index++, m_worldRotation.w);
    stmt->setInt32(index++, int32(m_respawnDelayTime));
    stmt->setUInt8(index++, GetGoAnimProgress());
    stmt->setUInt8(index++, uint8(GetGoState()));
    stmt->setUInt8(index++, uint8(isActiveObject()));
    stmt->setFloat(index++, data.personalSize);
    trans->Append(stmt);

    WorldDatabase.CommitTransaction(trans);
}

bool GameObject::LoadFromDB(ObjectGuid::LowType guid, Map* map)
{
    return LoadGameObjectFromDB(guid, map, false);
}

bool GameObject::LoadGameObjectFromDB(ObjectGuid::LowType guid, Map* map, bool addToMap)
{
    GameObjectData const* data = sObjectMgr->GetGOData(guid);
    if (!data)
    {
        TC_LOG_ERROR("sql.sql", "Gameobject (GUID: %lu) not found in table `gameobject`, can't load. ", guid);
        return false;
    }

    uint32 entry = data->id;

    m_DBTableGuid = guid;
    if (map->GetInstanceId() != 0)
        guid = sObjectMgr->GetGenerator<HighGuid::GameObject>()->Generate();

    if (!Create(guid, entry, map, data->phaseMask, Position(data->posX, data->posY, data->posZ, data->orientation), data->rotation, data->animprogress, static_cast<GOState>(data->go_state), data->artKit, data->AiID, data))
        return false;

    SetPhaseId(data->PhaseID, false);

    if (data->spawntimesecs >= 0)
    {
        m_spawnedByDefault = true;

        if (!GetGOInfo()->GetDespawnPossibility() && !GetGOInfo()->IsDespawnAtAction())
        {
            SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NODESPAWN);
            m_respawnDelayTime = 0;
            m_respawnTime = 0;
        }
        else
        {
            m_respawnDelayTime = data->spawntimesecs;
            m_respawnTime = GetMap()->GetGORespawnTime(m_DBTableGuid);

            // ready to respawn
            if (m_respawnTime && m_respawnTime <= GameTime::GetGameTime())
            {
                m_respawnTime = 0;
                GetMap()->RemoveGORespawnTime(m_DBTableGuid);
            }
        }
    }
    else
    {
        m_spawnedByDefault = false;
        m_respawnDelayTime = -data->spawntimesecs;
        m_respawnTime = 0;
    }

    m_goData = data;

    setDynActive(data->isActive);

    loot.SetGUID(ObjectGuid::Create<HighGuid::LootObject>(data->mapid, data->id, sObjectMgr->GetGenerator<HighGuid::LootObject>()->Generate()));

    if (addToMap && !GetMap()->AddToMap(this))
        return false;

    if (data->gameEvent && m_DBTableGuid != guid)
        sGameEventMgr->mGameEventGameobjectSpawns[data->gameEvent].push_back(GetGUID());

    return true;
}

void GameObject::DeleteFromDB()
{
    GetMap()->RemoveGORespawnTime(m_DBTableGuid);
    sObjectMgr->DeleteGOData(m_DBTableGuid);

    auto stmt = WorldDatabase.GetPreparedStatement(WORLD_DEL_GAMEOBJECT);
    stmt->setUInt64(0, m_DBTableGuid);
    WorldDatabase.Execute(stmt);

    stmt = WorldDatabase.GetPreparedStatement(WORLD_DEL_EVENT_GAMEOBJECT);
    stmt->setUInt64(0, m_DBTableGuid);
    WorldDatabase.Execute(stmt);
}

void GameObject::SetOwnerGUID(ObjectGuid owner)
{
    // Owner already found and different than expected owner - remove object from old owner
    if (owner && GetOwnerGUID() && GetOwnerGUID() != owner)
    {
        ASSERT(false);
    }
    m_spawnedByDefault = false; // all object with owner is despawned after delay
    SetGuidValue(GAMEOBJECT_FIELD_CREATED_BY, owner);
}

ObjectGuid GameObject::GetOwnerGUID() const
{
    return GetGuidValue(GAMEOBJECT_FIELD_CREATED_BY);
}

GameObject* GameObject::GetGameObject(WorldObject& object, ObjectGuid guid)
{
    return object.GetMap()->GetGameObject(guid);
}

GameObjectTemplate const* GameObject::GetGOInfo() const
{
    return m_goInfo;
}

GameObjectData const* GameObject::GetGOData() const
{
    return m_goData;
}

GameObjectValue const* GameObject::GetGOValue() const
{
    return &m_goValue;
}

uint64 GameObject::GetDBTableGUIDLow() const
{
    return m_DBTableGuid;
}

void GameObject::Say(int32 textId, uint32 language, ObjectGuid TargetGuid)
{
    MonsterSay(textId, language, TargetGuid);
}

void GameObject::Yell(int32 textId, uint32 language, ObjectGuid TargetGuid)
{
    MonsterYell(textId, language, TargetGuid);
}

void GameObject::TextEmote(int32 textId, ObjectGuid TargetGuid)
{
    MonsterTextEmote(textId, TargetGuid);
}

void GameObject::Whisper(int32 textId, ObjectGuid receiver)
{
    MonsterWhisper(textId, receiver);
}

void GameObject::YellToZone(int32 textId, uint32 language, ObjectGuid TargetGuid)
{
    MonsterYellToZone(textId, language, TargetGuid);
}

GameobjectTypes GameObject::GetGoType() const
{
    return GameobjectTypes(GetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOBJECT_BYTES_1_TYPE));
}

void GameObject::SetGoType(GameobjectTypes type)
{
    SetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOBJECT_BYTES_1_TYPE, type);
}

GOState GameObject::GetGoState() const
{
    return GOState(GetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOJBECT_BYTES_0_STATE));
}

uint8 GameObject::GetGoArtKit() const
{
    return GetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOBJECT_BYTES_2_ART_KIT);
}

uint8 GameObject::GetGoAnimProgress() const
{
    return GetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOBJECT_BYTES_3_ANIM_PROGRESS);
}

void GameObject::SetGoAnimProgress(uint8 animprogress)
{
    SetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOBJECT_BYTES_3_ANIM_PROGRESS, animprogress);
}

LootState GameObject::getLootState() const
{
    return m_lootState;
}

uint16 GameObject::GetAIAnimKitId() const
{
    return _animKitId;
}

uint32 GameObject::GetScriptId() const
{
    return GetGOInfo()->ScriptId;
}

GameObjectAI* GameObject::AI() const
{
    return m_AI;
}

uint32 GameObject::GetDisplayId() const
{
    return GetUInt32Value(GAMEOBJECT_FIELD_DISPLAY_ID);
}

bool GameObject::isDynActive() const
{
    return m_isDynActive;
}

void GameObject::setDynActive(bool active)
{
    m_isDynActive = active;
}

/*********************************************************/
/***                    QUEST SYSTEM                   ***/
/*********************************************************/
bool GameObject::hasQuest(uint32 quest_id) const
{
    auto qr = sQuestDataStore->GetGOQuestRelationBounds(GetEntry());
    for (auto itr = qr.first; itr != qr.second; ++itr)
        if (itr->second == quest_id)
            return true;
    return false;
}

bool GameObject::hasInvolvedQuest(uint32 quest_id) const
{
    auto qir = sQuestDataStore->GetGOQuestInvolvedRelationBounds(GetEntry());
    for (auto itr = qir.first; itr != qir.second; ++itr)
        if (itr->second == quest_id)
            return true;
    return false;
}

bool GameObject::IsTransport() const
{
    // If something is marked as a transport, don't transmit an out of range packet for it.
    GameObjectTemplate const* gInfo = GetGOInfo();
    if (!gInfo)
        return false;

    return gInfo->type == GAMEOBJECT_TYPE_TRANSPORT || gInfo->type == GAMEOBJECT_TYPE_MAP_OBJ_TRANSPORT;
}

// is Dynamic transport = non-stop Transport
bool GameObject::IsDynTransport() const
{
    // If something is marked as a transport, don't transmit an out of range packet for it.
    GameObjectTemplate const* gInfo = GetGOInfo();
    if (!gInfo)
        return false;

    return gInfo->type == GAMEOBJECT_TYPE_MAP_OBJ_TRANSPORT || (gInfo->type == GAMEOBJECT_TYPE_TRANSPORT && m_goValue.Transport.StopFrames->empty());
}

bool GameObject::IsDestructibleBuilding() const
{
    GameObjectTemplate const* gInfo = GetGOInfo();
    if (!gInfo) 
        return false;
    return gInfo->type == GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING;
}

Unit* GameObject::GetOwner() const
{
    return ObjectAccessor::GetUnit(*this, GetOwnerGUID());
}

void GameObject::SetSpellId(uint32 id)
{
    m_spawnedByDefault = false; // all summoned object is despawned after delay
    m_spellId = id;
}

uint32 GameObject::GetSpellId() const
{
    return m_spellId;
}

time_t GameObject::GetRespawnTime() const
{
    return m_respawnTime;
}

time_t GameObject::GetRespawnTimeEx() const
{
    time_t now = GameTime::GetGameTime();
    if (m_respawnTime > now)
        return m_respawnTime;
    return now;
}

void GameObject::SetRespawnTime(int32 respawn)
{
    m_respawnTime = respawn > 0 ? GameTime::GetGameTime() + respawn : 0;
    m_respawnDelayTime = respawn > 0 ? respawn : 0;
    if (respawn)
        UpdateObjectVisibility();
}

void GameObject::SetRespawnDelayTime(int32 respawn)
{
    m_respawnDelayTime = respawn > 0 ? respawn : 0;
}

void GameObject::SaveRespawnTime()
{
    if (m_goData && m_goData->dbData && m_respawnTime > GameTime::GetGameTime() && m_spawnedByDefault)
        GetMap()->SaveGORespawnTime(m_DBTableGuid, m_respawnTime);
}

void GameObject::Respawn()
{
    if (m_spawnedByDefault && m_respawnTime > 0)
    {
        m_respawnTime = GameTime::GetGameTime();
        GetMap()->RemoveGORespawnTime(m_DBTableGuid);
    }
}

bool GameObject::isSpawned() const
{
    return m_respawnDelayTime == 0 || m_respawnTime > 0 && !m_spawnedByDefault || m_respawnTime == 0 && m_spawnedByDefault;
}

bool GameObject::isSpawnedByDefault() const
{
    return m_spawnedByDefault;
}

void GameObject::SetSpawnedByDefault(bool b)
{
    m_spawnedByDefault = b;
}

uint32 GameObject::GetRespawnDelay() const
{
    return m_respawnDelayTime;
}

bool GameObject::IsAlwaysVisibleFor(WorldObject const* seer) const
{
    if (WorldObject::IsAlwaysVisibleFor(seer))
        return true;

    if (IsDestructibleBuilding())
        return true;

    if (IsTransport())
        return true;

    if (!seer)
        return false;

    if (GetGoType() == GAMEOBJECT_TYPE_TRAP)
    {
        GameObjectTemplate const* goInfo = GetGOInfo();
        if (goInfo->trap.charges == 2)
            return true;
    }

    // Always seen by owner and friendly units
    ObjectGuid guid = GetOwnerGUID();
    if (!guid.IsEmpty())
    {
        if (seer->GetGUID() == guid)
            return true;

        Unit* owner = GetOwner();
        if (owner && seer->IsUnit() && owner->IsFriendlyTo(seer->ToUnit()))
            return true;
    }

    return false;
}

bool KorothBanner::IsBanner(GameObject const& object)
{
    return object.GetEntry() == 201594 && object.GetMapId() == 654 && object.GetDBTableGUIDLow() == 47029;
}

bool KorothBanner::CanLoot(GameObject const& object, Player const& player)
{
    return player.IsAlive() && object.isSpawned() && player.IsInMap(&object) && player.InSamePhase(&object) &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(Banner);
}

bool WoodsEndCoffer::IsCoffer(GameObject const& object)
{
    return object.GetEntry() == 201939 && object.GetMapId() == 654 && object.GetDBTableGUIDLow() == 47222;
}

bool WoodsEndCoffer::CanLoot(GameObject const& object, Player const& player)
{
    return player.IsAlive() && object.isSpawned() && player.IsInMap(&object) && player.InSamePhase(&object) &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(Artifact);
}

bool GameObject::IsNeverVisible(WorldObject const* obj) const
{
    if (GetEntry() == 209059)
        if (Player const* player = obj->ToPlayer())
            if (!sGameEventMgr->IsActiveEvent(12) || !player->HasQuestForItem(71035))
                return true;

    if (AI() && !AI()->CanBeVisibleFor(obj))
        return true;
    auto last = m_lastUser.find(obj->GetGUID());
    if (last != m_lastUser.end() && GameTime::GetGameTime() < last->second)
        return true;

    auto data = GetGOData();
    if (data && data->spawnMask == 256)  // only challenge go check. for hiding them after start.
        if (GetMap()->GetSpawnMode() == DIFFICULTY_HEROIC)
            return true;

    return WorldObject::IsNeverVisible();
}

uint8 GameObject::GetLevelForTarget(WorldObject const* target) const
{
    if (Unit* owner = GetOwner())
        return owner->GetLevelForTarget(target);

    return 1;
}

bool GameObject::IsInvisibleDueToDespawn() const
{
    if (WorldObject::IsInvisibleDueToDespawn())
        return true;

    // Despawned
    if (!isSpawned())
        return true;

    return false;
}

namespace
{
constexpr uint32 BlackrockPrisonersQuest = 26646;
constexpr uint32 BlackrockHoldingPen = 204441;
constexpr uint32 BlackrockHoldingPenSpawn = 1379;
constexpr uint32 GrandMagusDoaneQuest = 26694;
constexpr uint32 IlgalarWard = 204582;
constexpr uint32 IlgalarWardSpawn = 472;

struct ChallengerBrazier
{
    uint32 Entry;
    uint32 Spawn;
    uint32 Spell;
    uint32 Credit;
};

constexpr ChallengerBrazier ChallengerBraziers[] =
{
    {209369, 102395, ChallengerFires::LightTorch, ChallengerFires::TorchCredit},
    {209801, 102400, 105156, 56037},
    {209802, 102398, 105157, 56038},
    {209803, 102399, 105158, 56040}
};

bool CanUseChallengerBrazier(GameObject const& object, Player const* player, ChallengerBrazier const& brazier)
{
    if (!player || !player->IsAlive() || object.GetMapId() != 860 || object.GetAreaId() != 5849 ||
        object.GetDBTableGUIDLow() != brazier.Spawn || object.GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER ||
        object.GetGOInfo()->spellCaster.spell != brazier.Spell || !object.InSamePhase(player) ||
        !object.IsWithinDistInMap(player, object.GetInteractionDistance()) ||
        player->GetQuestStatus(ChallengerFires::Quest) != QUEST_STATUS_INCOMPLETE)
        return false;

    if (brazier.Spell == ChallengerFires::LightTorch)
        return player->HasItemCount(ChallengerFires::UnlitTorch, 1, false) && !player->HasItemCount(ChallengerFires::LitTorch, 1, false);

    return player->HasItemCount(ChallengerFires::LitTorch, 1, false) &&
        player->GetQuestObjectiveData(ChallengerFires::Quest, ChallengerFires::TorchCredit) == 1 &&
        !player->GetQuestObjectiveData(ChallengerFires::Quest, brazier.Credit);
}

constexpr uint32 ShadowHoldDousing = 28126;
constexpr uint32 PurifiedMoonwellWater = 12906;
constexpr uint32 SprinklePurifiedWater = 17155;
constexpr uint32 TwilightCreed = 207088;
constexpr uint32 TwilightScheming = 28328;
constexpr uint32 TwilightSchemingQuests[] = {TwilightScheming, 28474, 28475, 28476, 28477, 28478};
constexpr uint32 DarkIronRationSack = 207165;

constexpr QuestItemObjectUse::Binding QuestItemObjects[] =
{
    {StagnantOasis::Fissure, StagnantOasis::FissureSpawn, 1, 0, StagnantOasis::Quest, StagnantOasis::Seeds, StagnantOasis::PlantSeeds},
    {AmaniCatacombs::Remains, 0, 530, 3510, AmaniCatacombs::Quest, AmaniCatacombs::Torch, AmaniCatacombs::BurnRemains},
    {RavagerCage::Cage, RavagerCage::CageSpawn, 530, 0, RavagerCage::Quest, RavagerCage::Key, RavagerCage::OpenCage},
    {ProphecyOfAkida::Cage, 0, 530, 3571, ProphecyOfAkida::Quest, ProphecyOfAkida::Key, ProphecyOfAkida::OpenCage},
    {SavingPrincessStillpine::Cage, SavingPrincessStillpine::CageSpawn, 530, 3600, SavingPrincessStillpine::Quest,
        SavingPrincessStillpine::Key, SavingPrincessStillpine::OpenCage},
    {BlackrockHoldingPen, BlackrockHoldingPenSpawn, 0, 997, BlackrockPrisonersQuest, 59261, 81515},
    {IlgalarWard, IlgalarWardSpawn, 0, 96, GrandMagusDoaneQuest, 59522, 81776, false, true},
    {LiberationDay::Chain, 0, 654, 0, LiberationDay::Quest, LiberationDay::Key, LiberationDay::OpenChain, true},
    {QuestionTheSlaves::Chain, 0, QuestionTheSlaves::MapId, 0, QuestionTheSlaves::Quest, QuestionTheSlaves::Key,
        QuestionTheSlaves::OpenChain, false, false, 0, true},
    {HotLava::Fissure, 0, HotLava::MapId, HotLava::Area, HotLava::Quest, HotLava::Gift, HotLava::Fill},
    {231210, 0, 1116, 7072, 35022, 112396, 163349, false, false, 0, true},
    {BarrierToEntry::Mine, 0, 1, 4928, BarrierToEntry::Quest, BarrierToEntry::Kit, BarrierToEntry::Arm},
    {IncendiciteOre::Vein, 0, 0, 0, IncendiciteOre::Quest, IncendiciteOre::Pick, IncendiciteOre::Mine},
    {PricelessTreasures::Deposit, 0, 0, 134, PricelessTreasures::Quest, PricelessTreasures::Pick, PricelessTreasures::Dig, true},
    {177398, 54201, 1, 602, 5581, 14547, 18762, false, false, 14374},
    {177399, 54200, 1, 602, 5581, 14547, 18762, false, false, 14374},
    {177400, 54199, 1, 602, 5581, 14547, 18762, false, false, 14374},
    {149025, 56077, 0, 0, 28029, 10515, 12534, true},
    {149030, 56076, 0, 0, 28029, 10515, 12534, true},
    {149031, 56135, 0, 0, 28029, 10515, 12534, true},
    {149032, 56075, 0, 0, 28029, 10515, 12534, true},
    {176158, 52745, 1, 0, ShadowHoldDousing, PurifiedMoonwellWater, SprinklePurifiedWater, true},
    {176159, 52637, 1, 0, ShadowHoldDousing, PurifiedMoonwellWater, SprinklePurifiedWater, true},
    {176160, 52640, 1, 0, ShadowHoldDousing, PurifiedMoonwellWater, SprinklePurifiedWater, true},
    {176161, 52747, 1, 0, ShadowHoldDousing, PurifiedMoonwellWater, SprinklePurifiedWater, true},
    LegionObelisks::Sites[0], LegionObelisks::Sites[1], LegionObelisks::Sites[2], LegionObelisks::Sites[3], LegionObelisks::Sites[4],
    {TwilightCreed, 0, 230, 0, TwilightScheming, 63428, 89777, true},
    {DarkIronRationSack, 0, 230, 0, 28406, 64341, 90417, false, false, 28463, true}
};

struct HuntressCage
{
    QuestItemObjectUse::Binding Lock;
    uint32 CaptiveEntry;
    uint32 CaptiveSpawn;
};

constexpr HuntressCage HuntressCages[] =
{
    {{203148, 41257, 1, 0, 25662, 55200, 76734, true}, 41070, 142841},
    {{203154, 41262, 1, 0, 25662, 55200, 76734, true}, 41070, 142875},
    {{203155, 41316, 1, 0, 25662, 55200, 76734, true}, 41070, 143144},
    {{203156, 41287, 1, 0, 25662, 55200, 76734, true}, 41070, 142952},
    {{203157, 41265, 1, 0, 25662, 55200, 76734, true}, 41070, 142884},
    {{203158, 41261, 1, 0, 25662, 55200, 76734, true}, 41070, 142871},
    {{203159, 41313, 1, 0, 25662, 55200, 76734, true}, 41070, 143116},
    {{203160, 41259, 1, 0, 25662, 55200, 76734, true}, 41070, 142864},
    {{203161, 41280, 1, 0, 25662, 55200, 76734, true}, 41070, 142943},
    {{203162, 41260, 1, 0, 25662, 55200, 76734, true}, 41070, 142866},
    {{203163, 41281, 1, 0, 25662, 55200, 76734, true}, 41070, 142947},
    {{203164, 41312, 1, 0, 25662, 55200, 76734, true}, 41070, 143111},
    {{203165, 41285, 1, 0, 25662, 55200, 76734, true}, 41070, 142950},
    {{203166, 41314, 1, 0, 25662, 55200, 76734, true}, 41070, 143123},
    {{203167, 41264, 1, 0, 25662, 55200, 76734, true}, 41070, 142881},
    {{203171, 41283, 1, 0, 25669, 55213, 76762, true}, 41071, 142949}
};

HuntressCage const* FindHuntressCage(uint32 entry)
{
    for (HuntressCage const& cage : HuntressCages)
        if (cage.Lock.ObjectEntry == entry)
            return &cage;
    return nullptr;
}

SmartAI* FindHuntress(GameObject const& object, HuntressCage const& cage)
{
    auto captive = object.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, cage.CaptiveEntry, cage.CaptiveSpawn));
    if (!captive || !captive->IsAlive() || captive->IsDespawn() || !captive->InSamePhase(&object) || object.GetExactDist(captive) > 3.0f)
        return nullptr;
    return dynamic_cast<SmartAI*>(captive->AI());
}

bool UsesNativeRedridgeLock(QuestItemObjectUse::Binding const& binding)
{
    return binding.ObjectEntry == BlackrockHoldingPen || binding.ObjectEntry == IlgalarWard;
}

bool HasBlackrockPrisoners(GameObject const& pen)
{
    std::list<Creature*> captives;
    pen.GetCreatureListWithEntryInGrid(captives, 43572, 15.0f);
    return std::any_of(captives.begin(), captives.end(), [&pen](Creature const* captive)
    {
        uint64 spawn = captive->GetDBTableGUIDLow();
        return spawn >= 39156 && spawn <= 39162 && captive->IsAlive() && !captive->IsDespawn() && captive->InSamePhase(&pen);
    });
}

Creature* FindLiberationCaptive(GameObject const& chain)
{
    if (chain.GetZoneId() != 4714 || !chain.GetDBTableGUIDLow())
        return nullptr;

    // The matching prisoner is less than 1.15 yards from each linked chain.
    std::list<Creature*> captives;
    chain.GetCreatureListWithEntryInGrid(captives, LiberationDay::Captive, 1.5f);
    for (Creature* captive : captives)
        if (captive->GetDBTableGUIDLow() && captive->IsAlive() && !captive->IsDespawn() && chain.InSamePhase(captive) &&
            chain.GetExactDist(captive) < 1.5f)
            return captive;
    return nullptr;
}

void ReleaseLiberationCaptive(GameObject& chain, Player& player, Creature& captive)
{
    captive.MonsterSay(int32(urand(37238, 37239)), LANG_UNIVERSAL, player.GetGUID());
    captive.GetMotionMaster()->MoveFleeing(&player, 4000);
    captive.DespawnOrUnsummon(4000);

    if (Group* group = player.GetGroup())
        for (GroupReference* reference = group->GetFirstMember(); reference; reference = reference->next())
            if (Player* member = reference->getSource(); member && member != &player && member->IsInWorld() &&
                member->GetQuestStatus(LiberationDay::Quest) == QUEST_STATUS_INCOMPLETE && member->InSamePhase(&chain) &&
                member->IsAtGroupRewardDistance(&chain) && (member->IsAlive() || !member->GetCorpse()))
                member->KillCreditGO(chain.GetEntry(), chain.GetGUID());
}

namespace ShipwreckCove
{
constexpr uint32 Quest = 46262, Cage = 268380, Captive = 119630;
constexpr ObjectGuid::LowType FirstCage = 25300600, FirstCaptive = 25300616;
constexpr std::size_t CageCount = 3, CaptivesPerCage = 3;
using CaptiveGroup = std::array<Creature*, CaptivesPerCage>;

bool IsCage(GameObject const& object)
{
    auto const spawn = object.GetDBTableGUIDLow();
    return object.GetEntry() == Cage && object.GetMapId() == 1220 && object.GetAreaId() == 7883 &&
        spawn >= FirstCage && spawn < FirstCage + CageCount;
}

bool CanOpen(GameObject const& cage, Player const* player)
{
    return player && player->IsAlive() && !player->IsSpectator() && !player->HasPendingTeleport() &&
        cage.getLootState() == GO_READY && cage.IsWithinDistInMap(player, cage.GetInteractionDistance()) &&
        player->IsWithinLOSInMap(&cage) && player->GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE &&
        player->CanRewardWorldQuest(sQuestDataStore->GetQuestTemplate(Quest));
}

CaptiveGroup FindCaptives(GameObject const& cage)
{
    auto const first = FirstCaptive + (cage.GetDBTableGUIDLow() - FirstCage) * CaptivesPerCage;
    CaptiveGroup captives{};
    for (std::size_t i = 0; i < captives.size(); ++i)
    {
        captives[i] = cage.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(cage.GetMapId(), Captive, first + i));
        if (!captives[i] || !captives[i]->IsAlive() || captives[i]->IsDespawn() || captives[i]->HasUnitState(UNIT_STATE_FLEEING) ||
            !cage.IsWithinDistInMap(captives[i], 2.5f))
            return {};
    }
    return captives;
}

void ReleaseCaptives(CaptiveGroup const& captives, Player& player)
{
    for (Creature* captive : captives)
    {
        captive->GetMotionMaster()->MoveFleeing(&player, 4000);
        captive->DespawnOrUnsummon(4000);
    }
    if (player.GetQuestObjectiveData(Quest, Captive) < int32(CageCount * CaptivesPerCage))
        player.QuestObjectiveSatisfy(Captive, CaptivesPerCage);
}
}
}

bool ProphecyOfAkida::IsPlacedPair(GameObject const& cage, Creature const& captive)
{
    // Rows 18839–18853 are the original Bristlelimb Village cage placements.
    constexpr uint32 CaptiveSpawns[] =
    {
        39317, 39320, 39318, 39319, 39322, 39315, 39321, 39314,
        39316, 39328, 39327, 39326, 39325, 39324, 39323
    };
    uint64 cageSpawn = cage.GetDBTableGUIDLow();
    return cage.GetEntry() == Cage && cage.GetMapId() == 530 && captive.GetEntry() == Captive &&
        captive.GetMap() == cage.GetMap() && cageSpawn >= 18839 && cageSpawn <= 18853 &&
        captive.GetDBTableGUIDLow() == CaptiveSpawns[cageSpawn - 18839];
}

Creature* ProphecyOfAkida::FindCaptive(GameObject const& cage)
{
    Creature* captive = cage.FindNearestCreature(Captive, 5.0f);
    if (captive && IsPlacedPair(cage, *captive))
        return captive;
    return nullptr;
}

Creature* SavingPrincessStillpine::FindPrincess(GameObject const& cage)
{
    if (cage.GetEntry() != Cage || cage.GetDBTableGUIDLow() != CageSpawn || cage.GetMapId() != 530)
        return nullptr;
    Creature* princess = cage.FindNearestCreature(Princess, 5.0f);
    if (princess && princess->GetDBTableGUIDLow() == PrincessSpawn)
        return princess;
    return nullptr;
}

bool BloodcupBraid::CanGather(GameObject const& plant, Player const& player)
{
    return player.IsAlive() && plant.GetMapId() == 1 && plant.GetZoneId() == 331 && plant.GetDBTableGUIDLow() && player.HasQuestForItem(Flower);
}

bool ThelgenSeismograph::CanRead(GameObject const& seismograph, Player const& player)
{
    return player.IsAlive() && player.GetMap() == seismograph.GetMap() && seismograph.GetMapId() == 0 && seismograph.GetDBTableGUIDLow() == Spawn &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(Record);
}

DarkmoonCrafting::MaterialSource const* DarkmoonCrafting::FindMaterialSource(uint32 entry)
{
    static constexpr MaterialSource sources[] =
    {
        {209283, 29510, 72018, 71979, 6}, // Discarded Weapons for Soothsayer's Dust
        {209287, 29516, 72052, 72050, 5}  // Bits of Glass for Sparkling 'Gemstones'
    };
    for (MaterialSource const& source : sources)
        if (source.Object == entry)
            return &source;
    return nullptr;
}

bool DarkmoonCrafting::CanGather(GameObject const& object, Player const& player, MaterialSource const& source)
{
    return player.IsAlive() && object.GetMap() == player.GetMap() && object.GetMapId() == Island && object.GetDBTableGUIDLow() &&
        IsEventActive(Faire) && player.GetQuestStatus(source.Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(source.Material) &&
        player.GetItemCount(source.Material, true) + player.GetItemCount(source.Result, true) < source.Quantity;
}

bool DarkmoonBanner::IsPlantingSpot(GameObject const& object)
{
    return object.GetEntry() == LooseStones && object.GetGoType() == GAMEOBJECT_TYPE_SPELL_FOCUS &&
        object.GetMapId() == DarkmoonCrafting::Island && object.GetDBTableGUIDLow() && object.isSpawned();
}

bool DarkmoonBanner::CanPlant(Player const& player)
{
    return player.IsAlive() && player.GetMapId() == DarkmoonCrafting::Island && IsEventActive(DarkmoonCrafting::Faire) &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE;
}

bool IronforgeBait::CanGather(GameObject const& trap, Player const& player)
{
    return player.IsAlive() && trap.GetMap() == player.GetMap() && trap.GetMapId() == 369 && trap.GetZoneId() == 2257 &&
        trap.GetDBTableGUIDLow() && player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForItem(TrapItem);
}

GameObject* HotLava::FindFissure(Player const& player, Position const& destination)
{
    if (player.GetMapId() != MapId || player.GetExactDist(&destination) > 20.0f)
        return nullptr;
    std::list<GameObject*> fissures;
    player.GetGameObjectListWithEntryInGrid(fissures, Fissure, 25.0f);
    GameObject* nearest = nullptr;
    float nearestDistance = 5.0f; // Native destination-area effect radius.
    for (auto fissure : fissures)
    {
        if (!fissure->GetDBTableGUIDLow() || fissure->GetAreaId() != Area || !fissure->InSamePhase(&player))
            continue;
        float distance = fissure->GetExactDist(&destination);
        if (distance <= nearestDistance &&
            (!nearest || distance < nearestDistance || fissure->GetGUID() < nearest->GetGUID()))
        {
            nearest = fissure;
            nearestDistance = distance;
        }
    }
    return nearest;
}

QuestItemObjectUse::Binding const* QuestItemObjectUse::ForObject(uint32 entry)
{
    for (Binding const& binding : QuestItemObjects)
        if (binding.ObjectEntry == entry)
            return &binding;
    if (auto cage = FindHuntressCage(entry))
        return &cage->Lock;
    return nullptr;
}

QuestItemObjectUse::Binding const* QuestItemObjectUse::ForSpell(uint32 spellId, uint32 itemEntry)
{
    for (Binding const& binding : QuestItemObjects)
        if (binding.Spell == spellId && (!binding.SharedSpell || binding.ItemEntry == itemEntry))
            return &binding;
    for (HuntressCage const& cage : HuntressCages)
        if (cage.Lock.Spell == spellId && cage.Lock.ItemEntry == itemEntry)
            return &cage.Lock;
    return nullptr;
}

Item* QuestItemObjectUse::FindUsableItem(Player const& player, Binding const& binding)
{
    for (Item* item : player.GetItemListByEntry(binding.ItemEntry))
    {
        if ((binding.SharedSpell || binding.RequiresCarriedItem) && !Player::IsInventoryPos(item->GetBagSlot(), item->GetSlot()))
            continue;
        for (ItemEffectEntry const* effect : item->GetTemplate()->Effects)
            if (effect && effect->SpellID == binding.Spell && (!effect->Charges || item->GetSpellCharges(effect->LegacySlotIndex) != 0))
                return item;
    }
    return nullptr;
}

uint32 QuestItemObjectUse::ActiveQuest(Player const* player, Binding const& binding)
{
    if (!player)
        return 0;
    if (binding.ObjectEntry == TwilightCreed)
    {
        for (auto quest : TwilightSchemingQuests)
            if (player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player->FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE)
                return quest;
        return 0;
    }
    QuestStatus const status = player->GetQuestStatus(binding.Quest);
    // Keep the Ward usable until turn-in so the player can leave after defeating Doane.
    if (status == QUEST_STATUS_INCOMPLETE || (binding.AllowsCompletedQuest && status == QUEST_STATUS_COMPLETE))
        return binding.Quest;
    if (binding.AlternateQuest && player->GetQuestStatus(binding.AlternateQuest) == QUEST_STATUS_INCOMPLETE)
        return binding.AlternateQuest;
    return 0;
}

bool QuestItemObjectUse::CanUse(GameObject const* object, Player const* player, Binding const& binding)
{
    bool eligible = object && player && player->IsAlive() && player->GetMap() == object->GetMap() &&
        object->GetEntry() == binding.ObjectEntry && object->GetMapId() == binding.MapId &&
        (!binding.Spawn || object->GetDBTableGUIDLow() == binding.Spawn) && (!binding.AreaId || object->GetAreaId() == binding.AreaId) &&
        ActiveQuest(player, binding) && FindUsableItem(*player, binding) &&
        object->isSpawned() && !object->HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE);
    if (!eligible)
        return false;
    if (binding.Quest == 5581 || binding.Quest == 35022)
    {
        uint32 const lock = binding.Quest == 35022 ? 2195 : 1239;
        return !player->IsSpectator() && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER && object->GetGOInfo()->GetLockId() == lock &&
            object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, object->GetInteractionDistance()) && player->IsWithinLOSInMap(object);
    }
    if (binding.Quest == HotLava::Quest)
        return object->GetDBTableGUIDLow() && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
            object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, 20.0f) && player->IsWithinLOSInMap(object);
    if (binding.Quest == BarrierToEntry::Quest)
        return object->GetDBTableGUIDLow() >= 41361 && object->GetDBTableGUIDLow() <= 41374 &&
            object->GetGoType() == GAMEOBJECT_TYPE_BUTTON && object->GetGOInfo()->GetLockId() == 1913 &&
            object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, object->GetInteractionDistance());
    if (binding.Quest == LegionObelisks::Quest)
        return !player->IsSpectator() && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
            object->GetGOInfo()->GetLockId() == LegionObelisks::Lock && object->getLootState() == GO_READY &&
            object->InSamePhase(player) && object->IsWithinDistInMap(player, object->GetInteractionDistance()) &&
            player->IsWithinLOSInMap(object);
    if (binding.Quest == 28029)
        return !player->IsSpectator() && object->GetZoneId() == 51 && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
            object->GetGOInfo()->GetLockId() == 559 && object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, object->GetInteractionDistance()) && player->IsWithinLOSInMap(object) &&
            !player->GetQuestObjectiveData(binding.Quest, binding.ObjectEntry);
    if (binding.Quest == ShadowHoldDousing)
        return !player->IsSpectator() && object->GetZoneId() == 361 && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
            object->GetGOInfo()->GetLockId() == 999 && object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, object->GetInteractionDistance()) && player->IsWithinLOSInMap(object) &&
            !player->GetQuestObjectiveData(binding.Quest, binding.ObjectEntry);
    if (binding.ObjectEntry == TwilightCreed)
        return !player->IsSpectator() && object->GetDBTableGUIDLow() && object->GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
            object->GetGOInfo()->GetLockId() == 1940 && object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, object->GetInteractionDistance()) && player->IsWithinLOSInMap(object);
    if (binding.ObjectEntry == DarkIronRationSack)
        return !player->IsSpectator() && object->GetMap()->IsDungeon() && object->GetDBTableGUIDLow() &&
            object->GetGoType() == GAMEOBJECT_TYPE_GOOBER && object->GetGOInfo()->GetLockId() == 1941 &&
            object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, object->GetInteractionDistance()) && player->IsWithinLOSInMap(object);
    if (binding.Quest == IncendiciteOre::Quest)
        return object->GetZoneId() == 11 && object->GetDBTableGUIDLow() && player->HasQuestForItem(IncendiciteOre::Ore);
    if (binding.Quest == PricelessTreasures::Quest)
        return object->GetZoneId() == 1 && object->GetDBTableGUIDLow() && player->HasQuestForItem(PricelessTreasures::Artifact);
    if (binding.Quest == LiberationDay::Quest)
        return object->getLootState() == GO_READY && FindLiberationCaptive(*object);
    if (binding.Quest == QuestionTheSlaves::Quest)
    {
        if (object->GetZoneId() != QuestionTheSlaves::Zone || !object->GetDBTableGUIDLow() || player->IsSpectator() ||
            player->HasPendingTeleport() || object->GetGoType() != GAMEOBJECT_TYPE_GOOBER ||
            object->GetGOInfo()->GetLockId() != QuestionTheSlaves::Lock || object->getLootState() != GO_READY ||
            !player->canSeeOrDetect(object) || !object->IsWithinDistInMap(player, object->GetInteractionDistance()) ||
            !player->IsWithinLOSInMap(object))
            return false;
        Creature const* captive = object->FindNearestCreature(QuestionTheSlaves::Miner, 2.0f);
        return captive && captive->GetDBTableGUIDLow() && captive->InSamePhase(player) && captive->AI() &&
            captive->AI()->GetData(QuestionTheSlaves::InChains);
    }
    if (auto cage = FindHuntressCage(binding.ObjectEntry))
        return object->GetGoType() == GAMEOBJECT_TYPE_BUTTON && object->getLootState() == GO_READY && object->InSamePhase(player) &&
            object->IsWithinDistInMap(player, object->GetInteractionDistance()) && FindHuntress(*object, *cage);
    if (UsesNativeRedridgeLock(binding))
    {
        if (object->getLootState() != GO_READY || !object->InSamePhase(player) ||
            !object->IsWithinDistInMap(player, object->GetInteractionDistance()))
            return false;
        if (binding.ObjectEntry == BlackrockHoldingPen)
            return object->GetGoType() == GAMEOBJECT_TYPE_BUTTON && HasBlackrockPrisoners(*object);
        return object->GetGoType() == GAMEOBJECT_TYPE_DOOR;
    }
    if (binding.Quest == SavingPrincessStillpine::Quest)
    {
        Creature const* princess = SavingPrincessStillpine::FindPrincess(*object);
        return object->getLootState() == GO_READY && princess && princess->AI() &&
            princess->AI()->GetData(SavingPrincessStillpine::ReadyForRescue);
    }
    if (binding.Quest != ProphecyOfAkida::Quest)
        return true;

    if (object->getLootState() != GO_READY)
        return false;
    Creature const* captive = ProphecyOfAkida::FindCaptive(*object);
    return captive && captive->AI() && captive->AI()->GetData(ProphecyOfAkida::CaptiveReady);
}

bool QuestLootChest::IsEyeHolder(GameObject const& object)
{
    return object.GetEntry() == 240570 && object.GetGoType() == GAMEOBJECT_TYPE_CHEST &&
        object.GetMapId() == 1464 && object.GetDBTableGUIDLow();
}

bool QuestLootChest::IsBlackMarketShipment(GameObject const& object)
{
    return object.GetEntry() == 243345 && object.GetGoType() == GAMEOBJECT_TYPE_CHEST &&
        object.GetMapId() == 1116 && object.GetDBTableGUIDLow() == 25392780;
}

bool QuestLootChest::IsUnavailable(GameObject const& object, Player* player)
{
    if (ElementalPowerExtraction::IsChest(object))
    {
        auto const* chest = ElementalPowerExtraction::GetChest(object);
        return !chest || !player || !chest->CanLoot(*player);
    }

    uint32 quest = GetRequiredLootQuest(object);
    if (IsHeartOfTheMagnaron(object))
    {
        if (!player)
            return true;

        quest = player->GetTeam() == HORDE ? 35136 : 35702;
        if (!player->GetQuestObjectiveData(quest, 81254))
            return true;
    }
    if (!quest && !IsQuestGrainSack(object) && !IsImperialLotus(object) && !IsTwilightSharedLootChest(object))
        return false;

    if ((quest == 34461 || quest == 34587) && (!player || player->GetGUIDLow() != object.GetInstanceId() ||
        (player->GetQuestObjectiveData(quest, quest == 34461 ? 39015 : 39422) &&
         player->GetQuestObjectiveData(quest, quest == 34461 ? 39012 : 36163))))
        return true;

    if (!player)
        return true;

    bool const eligibleLegacyThyme = quest == LivingIreThyme::Quest &&
        player->GetQuestStatus(LivingIreThyme::LegacyQuest) == QUEST_STATUS_INCOMPLETE;
    return (quest && player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE && !eligibleLegacyThyme) ||
        !LootTemplates_Gameobject.HaveQuestLootForPlayer(object.GetGOInfo()->GetLootId(), player);
}

bool Siegebreaker::CanSabotage(GameObject const& engine, Player const& player)
{
    return engine.GetEntry() == Engine && engine.GetMapId() == 1 && engine.GetDBTableGUIDLow() &&
        engine.GetZoneId() == 4709 && engine.GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
        engine.GetGOInfo()->GetLockId() == 93 && engine.getLootState() == GO_READY && engine.isSpawned() &&
        !engine.HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE) &&
        player.IsAlive() && player.IsInMap(&engine) && player.InSamePhase(&engine) && !player.IsSpectator() &&
        player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasQuestForGO(Engine) &&
        player.HasItemCount(Stickybombs, 1, false);
}

bool GameObject::ActivateToQuest(Player* target) const
{
    if (IsSharasdalPickup(*this))
    {
        Scenario const* scenario = sScenarioMgr->GetScenario(GetInstanceId());
        GameObjectAI* ai = AI();
        return scenario && scenario->GetScenarioId() == 1066 && scenario->GetCurrentStep() == 5 &&
            target->IsAlive() && target->getClass() == CLASS_SHAMAN && target->GetMap() == GetMap() &&
            target->InSamePhase(this) && !target->GetQuestRewardStatus(40341) &&
            (target->GetQuestStatus(40341) == QUEST_STATUS_INCOMPLETE ||
                target->GetQuestStatus(40341) == QUEST_STATUS_COMPLETE) &&
            !HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_NOT_SELECTABLE) && ai && ai->GetData(SharasdalLoot::PickupAvailable);
    }

    if (InvisibleRamparts::IsCrystal(GetMapId(), GetEntry(), GetDBTableGUIDLow()))
        return InvisibleRamparts::CanCarryCrystal(*target);

    if (BrokenPrecipice::IsRescueGlider(GetMapId(), GetEntry(), GetDBTableGUIDLow()))
        return target->GetQuestStatus(BrokenPrecipice::Rescue) == QUEST_STATUS_INCOMPLETE &&
            !target->GetQuestObjectiveData(BrokenPrecipice::Rescue, BrokenPrecipice::HangingGreblin);

    if (IsQuestLootChest(*this))
        return !QuestLootChest::IsUnavailable(*this, target);

    if (!CanUseAridenCampObject(this, target))
        return false;

    if (target->isGameMaster())
        return true;

    if (KorothBanner::IsBanner(*this))
        return KorothBanner::CanLoot(*this, *target);
    if (WoodsEndCoffer::IsCoffer(*this))
        return WoodsEndCoffer::CanLoot(*this, *target);

    if (auto binding = QuestItemObjectUse::ForObject(GetEntry()))
        return QuestItemObjectUse::CanUse(this, target, *binding);

    if (GetEntry() == Siegebreaker::Engine)
        return Siegebreaker::CanSabotage(*this, *target);

    if (GetEntry() == BloodcupBraid::Plant)
        return BloodcupBraid::CanGather(*this, *target);

    if (GetEntry() == ThelgenSeismograph::Seismograph && !ThelgenSeismograph::CanRead(*this, *target))
        return false;

    if (auto source = DarkmoonCrafting::FindMaterialSource(GetEntry()))
        return DarkmoonCrafting::CanGather(*this, *target, *source);

    if (GetEntry() == DarkmoonBanner::LooseStones)
        return DarkmoonBanner::IsPlantingSpot(*this) && DarkmoonBanner::CanPlant(*target);

    if (GetEntry() == IronforgeBait::Trap)
        return IronforgeBait::CanGather(*this, *target);

    if (GetEntry() == 181690)
        return target->HasItemCount(23788, 1, false) &&
            (target->GetQuestStatus(26446) == QUEST_STATUS_INCOMPLETE || target->GetQuestStatus(9526) == QUEST_STATUS_INCOMPLETE);

    if (GetEntry() == AnowynCrystal::Entry && !AnowynCrystal::IsQuestSpawn(GetMapId(), GetDBTableGUIDLow()))
        return false;

    if (GetEntry() == StratholmeWeaponPlans::Plans && GetMapId() == StratholmeWeaponPlans::MapId &&
        GetDBTableGUIDLow() == StratholmeWeaponPlans::PlansSpawn)
        return target->GetQuestStatus(StratholmeWeaponPlans::Quest) == QUEST_STATUS_INCOMPLETE;

    if (DreadmaulPots::PositionBit(GetMapId(), GetEntry(), GetDBTableGUIDLow()))
        return target->HasUncreditedDreadmaulPot(*this);

    if (target->HasQuestForGO(GetEntry()))
        return true;

    for (auto questItem : GetGOInfo()->QuestItems)
    {
        if (!questItem)
            break;
        if (target->HasQuestForItem(questItem))
            return true;
    }

    if (!sQuestDataStore->IsGameObjectForQuests(GetEntry()))
        return false;

    switch (GetGoType())
    {
        case GAMEOBJECT_TYPE_CHEST: // scan GO chest with loot including quest items
        {
            if (LootTemplates_Gameobject.HaveQuestLootForPlayer(GetGOInfo()->GetLootId(), target))
            {
                //TODO: fix this hack
                //look for battlegroundAV for some objects which are only activated after mine gots captured by own team
                if (GetEntry() == BG_AV_OBJECTID_MINE_N || GetEntry() == BG_AV_OBJECTID_MINE_S)
                    if (auto bg = target->GetBattleground())
                        if (bg->GetTypeID(true) == MS::Battlegrounds::BattlegroundTypeId::BattlegroundAlteracValley && !dynamic_cast<BattlegroundAlteracValley*>(bg)->PlayerCanDoMineQuest(GetEntry(), target->GetTeam()))
                            return false;
                return true;
            }
            break;
        }
        case GAMEOBJECT_TYPE_GENERIC:
            if (GetGOInfo()->generic.questID == -1 || target->GetQuestStatus(GetGOInfo()->generic.questID) == QUEST_STATUS_INCOMPLETE)
                return true;
            break;
        case GAMEOBJECT_TYPE_GOOBER:
        {
            uint32 const quest = GetGooberQuestForPlayer(*this, *target);
            if (GetGOInfo()->goober.questID == -1 || target->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE)
                return true;
            break;
        }
        case GAMEOBJECT_TYPE_SPELL_FOCUS:
            if (GetGOInfo()->spellFocus.questID == -1 || target->GetQuestStatus(GetGOInfo()->spellFocus.questID) == QUEST_STATUS_INCOMPLETE)
                return true;
            break;
        default:
            break;
    }

    return false;
}

void GameObject::TriggeringLinkedGameObject(uint32 trapEntry, Unit* target)
{
    GameObjectTemplate const* trapInfo = sObjectMgr->GetGameObjectTemplate(trapEntry);
    if (!trapInfo || trapInfo->type != GAMEOBJECT_TYPE_TRAP)
        return;

    SpellInfo const* trapSpell = sSpellMgr->GetSpellInfo(trapInfo->trap.spell);
    if (!trapSpell)                                          // checked at load already
        return;

    auto range = float(target->GetSpellMaxRangeForTarget(GetOwner(), trapSpell));

    // search nearest linked GO
    GameObject* trapGO = nullptr;
    {
        // using original GO distance
        CellCoord p(Trinity::ComputeCellCoord(GetPositionX(), GetPositionY()));
        Cell cell(p);

        Trinity::NearestGameObjectEntryInObjectRangeCheck go_check(*target, trapEntry, range);
        Trinity::GameObjectLastSearcher<Trinity::NearestGameObjectEntryInObjectRangeCheck> checker(this, trapGO, go_check);

        cell.Visit(p, makeGridVisitor(checker), *GetMap(), *target, range);
    }

    // found correct GO
    if (trapGO)
        trapGO->CastSpell(target, trapInfo->trap.spell);
}

GameObject* GameObject::LookupFishingHoleAround(Player const& angler, float range)
{
    GameObject* ok = nullptr;

    CellCoord p(Trinity::ComputeCellCoord(GetPositionX(), GetPositionY()));
    Cell cell(p);
    Trinity::NearestGameObjectFishingHole u_check(*this, angler, range);
    Trinity::GameObjectSearcher<Trinity::NearestGameObjectFishingHole> checker(&angler, ok, u_check);

    cell.Visit(p, makeGridVisitor(checker), *GetMap(), *this, range);

    return ok;
}

void GameObject::ResetDoorOrButton()
{
    if (m_lootState == GO_READY || m_lootState == GO_JUST_DEACTIVATED)
        return;

    RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
    SetGoState(m_prevGoState);

    SetLootState(GO_JUST_DEACTIVATED);
    m_cooldownTime = 0;
}

void GameObject::UseDoorOrButton(uint32 time_to_restore, bool alternative /* = false */, Unit* user /*=NULL*/)
{
    if (m_lootState != GO_READY)
        return;

    if (!time_to_restore)
        time_to_restore = GetGOInfo()->GetAutoCloseTime();

    SwitchDoorOrButton(true, alternative);
    SetLootState(GO_ACTIVATED, user);

    if (GetGoType() == GAMEOBJECT_TYPE_DOOR)
        AI()->OnStateChanged(GO_ACTIVATED, user);

    m_cooldownTime = GameTime::GetGameTime() + time_to_restore;
}

void GameObject::SetGoArtKit(uint8 kit)
{
    if (!sGameObjectArtKitStore.LookupEntry(kit))
        return;

    SetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOBJECT_BYTES_2_ART_KIT, kit);
    if (auto data = const_cast<GameObjectData*>(sObjectMgr->GetGOData(m_DBTableGuid)))
        data->artKit = kit;
}

void GameObject::SetGoArtKit(uint8 artkit, GameObject* go, ObjectGuid::LowType lowguid)
{
    if (!sGameObjectArtKitStore.LookupEntry(artkit))
        return;

    const GameObjectData* data = nullptr;
    if (go)
    {
        go->SetGoArtKit(artkit);
        data = go->GetGOData();
    }
    else if (lowguid)
        data = sObjectMgr->GetGOData(lowguid);

    if (data)
        const_cast<GameObjectData*>(data)->artKit = artkit;
}

void GameObject::SwitchDoorOrButton(bool activate, bool alternative /* = false */)
{
    if (activate)
        SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
    else
        RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);

    if (GetGoState() == GO_STATE_READY)                      //if closed -> open
        SetGoState(alternative ? GO_STATE_ACTIVE_ALTERNATIVE : GO_STATE_ACTIVE);
    else                                                    //if open -> close
        SetGoState(GO_STATE_READY);
}

//! Analog SwitchDoorOrButton but with force set state at enable/disable state
void GameObject::EnableOrDisableGo(bool enable, bool alternative)
{
    if (enable)
    {
        SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
        SetGoState(alternative ? GO_STATE_ACTIVE_ALTERNATIVE : GO_STATE_ACTIVE);    //if closed -> open
    }
    else
    {
        RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
        SetGoState(GO_STATE_READY);                                                 //if open -> close
    }
}

uint32 GameObject::GetVignetteId() const
{
    return m_goInfo ? m_goInfo->GetVignetteId() : 0;
}

void GameObject::Use(Unit* user)
{
    Use(user, 0);
}

void GameObject::Use(Unit* user, uint32 activationSpell)
{
    if (FollowingTheYoungHome::IsEgg(this) &&
        (activationSpell != FollowingTheYoungHome::Flame || !FollowingTheYoungHome::CanOpen(user->ToPlayer(), this)))
        return;

    if (GetMapId() == 1064 && GetEntry() >= 218731 && GetEntry() <= 218736)
    {
        Player* player = user->ToPlayer();
        bool const alliance = GetEntry() <= 218733;
        uint32 const quest = alliance ? 32635 : 32300;
        if (!player || player->GetTeam() != (alliance ? ALLIANCE : HORDE) || !player->IsAlive() ||
            !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            GetGoType() != GAMEOBJECT_TYPE_GOOBER || GetGOInfo()->goober.questID != quest || !GetGOData() ||
            !isSpawned() || getLootState() != GO_READY || !player->canSeeOrDetect(this) ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !player->IsWithinLOSInMap(this) ||
            player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || !player->HasQuestForGO(GetEntry()))
            return;
    }

    if (GetEntry() == 218084)
    {
        Player* player = user->ToPlayer();
        uint32 const quest = player && player->GetTeam() == HORDE ? 32676 : 32607;
        if (GetMapId() != 1064 || GetDBTableGUIDLow() != 100102 || GetGoType() != GAMEOBJECT_TYPE_SPELLCASTER ||
            !player || !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player->HasItemCount(95371, 1, false) ||
            !isSpawned() || !player->canSeeOrDetect(this) || !IsWithinDistInMap(player, GetInteractionDistance()) ||
            !IsWithinLOSInMap(player))
            return;
    }

    // Both bonus objective props use ordinary goober credit after a validated interaction.
    if (GetEntry() == 234433 || GetEntry() == 240566)
    {
        Player* player = user->ToPlayer();
        uint32 const area = GetAreaId();
        bool const inQuestArea = GetEntry() == 234433
            ? GetMapId() == 1116 && (area == 7418 || area == 7420)
            : GetMapId() == 1220 && area == 7366;
        if (!inQuestArea || GetGoType() != GAMEOBJECT_TYPE_GOOBER || !GetDBTableGUIDLow() ||
            !player || !player->IsAlive() || !player->CanContact() || player->IsSpectator() || player->HasPendingTeleport() ||
            !isSpawned() || getLootState() != GO_READY || !player->canSeeOrDetect(this) ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !IsWithinLOSInMap(player) ||
            !player->HasQuestForGO(GetEntry()))
            return;
    }

    bool const rampartsCrystal = InvisibleRamparts::IsCrystal(GetMapId(), GetEntry(), GetDBTableGUIDLow());
    if (rampartsCrystal)
    {
        Player* player = user->ToPlayer();
        if (!player || !InvisibleRamparts::CanCarryCrystal(*player) || !isSpawned() || getLootState() != GO_READY ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !IsWithinLOSInMap(player))
            return;
    }

    if (GetEntry() == NazgrimFirstborn::Gate && GetMapId() == NazgrimFirstborn::MapId &&
        GetSpellId() == NazgrimFirstborn::GateSpell && HasQuestObjectScope())
    {
        Player* player = user->ToPlayer();
        if (!NazgrimFirstborn::CanReturn(player) || player->GetGUID() != GetOwnerGUID() ||
            IsQuestObjectExpired() || !isSpawned() || getLootState() != GO_READY ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !IsWithinLOSInMap(player))
            return;
    }

    bool const vaultResearch = (GetEntry() == 243948 || GetEntry() == 243950) &&
        GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->goober.spell == 191346;
    bool const coveWeaponRack = (GetEntry() == 241909 || GetEntry() == 245862) &&
        GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->goober.spell == 181199;
    bool const coveTreasure = GetEntry() == 241908 && GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
        GetGOInfo()->goober.spell == 223095;
    bool const witchwoodEgg = GetEntry() == 243401 && GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->GetLockId() == 2168;
    bool const dimensionalAnchor = GetEntry() == 250375 && GetMapId() == 1220 && GetAreaId() == 8195 &&
        GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->goober.spell == 192511;
    bool const faronaarWhelpCage = (GetEntry() == 250265 || GetEntry() == 250266) && GetMapId() == 1220 &&
        (GetAreaId() == 8192 || GetAreaId() == 8194) && GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->goober.spell == 212748;
    bool const draenorQuestObject = GetMapId() == 1116 && GetGoType() == GAMEOBJECT_TYPE_GOOBER &&
        ((GetEntry() == 228051 && GetAreaId() == 6918 && GetGOInfo()->GetLockId() == 99) ||
         (GetEntry() == 229139 && GetAreaId() == 7021 && GetGOInfo()->GetLockId() == 99 &&
          GetGOInfo()->goober.questID == 33917 && GetGOInfo()->goober.spell == 158262) ||
         (GetEntry() == 231806 && GetAreaId() == 7067 && GetGOInfo()->GetLockId() == 43 && GetGOInfo()->goober.spell == 160224));
    bool const helheimSpoils = GetEntry() == 244565 && GetMapId() == 1463 && GetAreaId() == 7588 &&
        GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->GetLockId() == 1691 &&
        GetGOInfo()->goober.questID == 38343 && GetGOInfo()->goober.spell == 192433;
    uint32 tideskornCredit = 0;
    if (GetMapId() == 1220 && GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->GetLockId() == 1691)
    {
        uint32 const spell = GetGOInfo()->goober.spell;
        if (GetEntry() == 244704 && spell == 193190 && GetAreaId() == 7643)
            tideskornCredit = 97947;
        if ((GetEntry() == 244703 || GetEntry() == 244729 || GetEntry() == 244730 || GetEntry() == 244731 || GetEntry() == 244733) &&
            spell == 193191 && GetAreaId() == 7643)
            tideskornCredit = 97949;
    }

    if (vaultResearch || coveWeaponRack || coveTreasure || witchwoodEgg || dimensionalAnchor || faronaarWhelpCage ||
        draenorQuestObject || tideskornCredit || helheimSpoils)
    {
        uint32 const area = GetAreaId();
        bool const inQuestArea = tideskornCredit || dimensionalAnchor || faronaarWhelpCage ||
            (witchwoodEgg ? area == 7769 : vaultResearch ? area == 7806 || area == 8096 : area == 7348);
        if (!helheimSpoils && !draenorQuestObject && (GetMapId() != 1220 || !inQuestArea))
            return;

        Player* player = user->ToPlayer();
        if (!player || !player->IsAlive() || !player->CanContact() || player->IsSpectator() ||
            !isSpawned() || getLootState() != GO_READY || !player->InSamePhase(this) ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !player->IsWithinLOSInMap(this))
            return;

        if (tideskornCredit || helheimSpoils || faronaarWhelpCage)
        {
            // The original spells grant monster objective credit for both versions of the activity.
            uint32 const credit = faronaarWhelpCage ? 107171 : helheimSpoils ? 91926 : tideskornCredit;
            auto needsCredit = [player, credit](uint32 questId)
            {
                if (player->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || player->FindQuestSlot(questId) == MAX_QUEST_LOG_SIZE)
                    return false;

                Quest const* quest = sQuestDataStore->GetQuestTemplate(questId);
                if (!quest || (player->GetGroup() && player->GetGroup()->isRaidGroup() && !quest->IsAllowedInRaid(player->GetMap()->GetDifficultyID())))
                    return false;

                for (QuestObjective const& objective : quest->GetObjectives())
                    if (objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == credit &&
                        player->GetQuestObjectiveData(quest, objective.StorageIndex) < objective.Amount)
                        return true;
                return false;
            };
            uint32 const bonusQuest = helheimSpoils ? 38343 : 39998;
            uint32 const worldQuest = faronaarWhelpCage ? 42274 : helheimSpoils ? 41925 : 41930;
            if (!GetDBTableGUIDLow() || !(needsCredit(worldQuest) || (!faronaarWhelpCage && needsCredit(bonusQuest))))
                return;
        }
        else if (witchwoodEgg || dimensionalAnchor || draenorQuestObject)
        {
            // Use the active objective, including the shared Witchwood variants.
            if (!player->HasQuestForGO(GetEntry()))
                return;
        }
        else
        {
            uint32 const quest = vaultResearch ? 39576 : 37495;
            if (player->GetQuestStatus(quest) != QUEST_STATUS_INCOMPLETE || player->FindQuestSlot(quest) == MAX_QUEST_LOG_SIZE)
                return;
        }
    }

    if (TanaanEyeOfKilrogg::IsRitual(*this))
    {
        using namespace TanaanEyeOfKilrogg;
        Player* player = user->ToPlayer();
        if (!player || !CanBegin(*player) || !isSpawned() || !player->InSamePhase(this) ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !IsWithinLOSInMap(player) ||
            player->HasAura(Start) || player->HasAura(RitualPulse) || player->HasAura(Visions) ||
            HasActor(*player, Guldan) || HasActor(*player, Kilrogg) || HasActor(*player, Eye))
            return;

        // The native pulses play an individual vision. The shared altar must
        // stay available for the next eligible visitor during that sequence.
        player->RemoveAurasDueToSpell(GuldanController);
        player->RemoveAurasDueToSpell(KilroggController);
        CastSpell(player, Start);
        return;
    }

    if (GetEntry() == 502031) // Farondale battle map
    {
        constexpr uint32 quest = 45058, mapCredit = 117757, mapSpell = 234183;
        auto* player = user->ToPlayer();
        if (GetMapId() == 1220 && GetAreaId() == 7556 && GetDBTableGUIDLow() && isSpawned() &&
            GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER && GetGOInfo()->spellCaster.spell == mapSpell &&
            player && player->IsAlive() && player->CanContact() && !player->IsSpectator() && !player->HasPendingTeleport() &&
            IsWithinDistInMap(player, GetInteractionDistance()) && player->IsWithinLOSInMap(this) &&
            player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && !player->GetQuestObjectiveData(quest, mapCredit) &&
            player->CanRewardWorldQuest(sQuestDataStore->GetQuestTemplate(quest)))
            CastSpell(player, mapSpell);
        return;
    }

    if (auto egg = DustwallowEggs::Find(*this))
    {
        Player* player = user->ToPlayer();
        if (!player || !DustwallowEggs::CanOpen(*this, *player, *egg))
            return;
        if (!activationSpell)
        {
            player->CastSpell(this, egg->Opening, false);
            return;
        }
        if (activationSpell != egg->Opening)
            return;
    }

    if (BaeldunRescue::IsValve(*this))
    {
        if (Player* player = user->ToPlayer(); !activationSpell && player && BaeldunRescue::CanOpenValve(*this, *player))
            player->CastSpell(this, BaeldunRescue::Opening, false);
        return;
    }

    if (GetEntry() == PirateAccuracy::Fire)
    {
        Player* player = user->ToPlayer();
        Unit* cannon = player ? player->GetVehicleBase() : nullptr;
        if (activationSpell != PirateAccuracy::FrostShot || !player || PirateAccuracy::FrostCannonRider(cannon) != player ||
            player->GetQuestStatus(PirateAccuracy::GetGuide(*player).Quest) != QUEST_STATUS_INCOMPLETE ||
            GetOwnerGUID() != cannon->GetVehicleBase()->GetGUID() ||
            GetQuestObjectScope().lock() != cannon->GetQuestObjectScope().lock() || getLootState() != GO_READY)
            return;
    }

    if (QuestLootChest::IsUnavailable(*this, user->ToPlayer()))
        return;

    if (WorldbreakerTurret::IsControl(*this, WorldbreakerTurret::Cannon, WorldbreakerTurret::CannonSpawn))
    {
        Player* player = user->ToPlayer();
        if (!player || !WorldbreakerTurret::CanFireCannon(*this, *player))
            return;
        if (!activationSpell)
            player->CastSpell(this, WorldbreakerTurret::CannonOpening, false);
        if (activationSpell != WorldbreakerTurret::CannonOpening)
            return;
    }

    if (KorothBanner::IsBanner(*this))
        if (Player* player = user->ToPlayer(); !player || !KorothBanner::CanLoot(*this, *player))
            return;

    if (WoodsEndCoffer::IsCoffer(*this))
        if (Player* player = user->ToPlayer(); !player || !WoodsEndCoffer::CanLoot(*this, *player))
            return;

    if (GetEntry() == Siegebreaker::Engine)
    {
        Player* player = user->ToPlayer();
        if (!player || !player->CanContact() || !Siegebreaker::CanSabotage(*this, *player) ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !player->IsWithinLOSInMap(this))
            return;

        if (activationSpell != Siegebreaker::Tinkering)
        {
            if (!activationSpell)
                player->CastSpell(this, Siegebreaker::Tinkering, false);
            return;
        }
    }

    // Both Nighttime in the Jungle variants share the placed Zul'Mamwe braziers.
    if (GetEntry() == 204247 && GetMapId() == 0)
    {
        Player* player = user->ToPlayer();
        if (!GetDBTableGUIDLow() || !player || !player->CanContact() || !player->IsAlive() || player->IsSpectator() ||
            !IsWithinDistInMap(player, GetInteractionDistance()) || !player->InSamePhase(this) ||
            !player->IsWithinLOSInMap(this) || !player->HasQuestForGO(GetEntry()))
            return;
    }

    if (GetEntry() == 245188 && GetMapId() == 1511)
        TC_LOG_INFO("scripts", "Warswords bonfire native Use: db=%llu state=%u flags=%u script=%s ai=%s",
            GetDBTableGUIDLow(), uint32(GetGoState()), GetUInt32Value(GAMEOBJECT_FIELD_FLAGS),
            sObjectMgr->GetScriptName(GetScriptId()).c_str(), AI() ? typeid(*AI()).name() : "none");
    if (IsQuestObjectExpired())
        return;

    for (ChallengerBrazier const& brazier : ChallengerBraziers)
        if (GetEntry() == brazier.Entry && !CanUseChallengerBrazier(*this, user->ToPlayer(), brazier))
            return;

    if (auto binding = QuestItemObjectUse::ForObject(GetEntry()))
    {
        if (activationSpell != binding->Spell || !QuestItemObjectUse::CanUse(this, user->ToPlayer(), *binding))
            return;
        if (binding->Quest == BarrierToEntry::Quest)
        {
            UseDoorOrButton(0, false, user);
            return;
        }
        if (auto cage = FindHuntressCage(GetEntry()))
        {
            if (SmartAI* captive = FindHuntress(*this, *cage))
            {
                UseDoorOrButton(0, false, user);
                captive->GetScript()->ProcessEventsFor(SMART_EVENT_DATA_SET, user, 1, 1);
            }
            return;
        }
        if (binding->Quest == QuestionTheSlaves::Quest)
        {
            Creature* miner = FindNearestCreature(QuestionTheSlaves::Miner, 2.0f);
            miner->AI()->SetGUID(user->GetGUID(), QuestionTheSlaves::ReleasedBy);
            SetGoState(GO_STATE_ACTIVE);
            SetLootState(GO_JUST_DEACTIVATED, user);
            return;
        }
        if (UsesNativeRedridgeLock(*binding))
        {
            UseDoorOrButton(0, false, user);
            GetMap()->ScriptsStart(sGameObjectScripts, GetDBTableGUIDLow(), user, this);
            return;
        }
        if (GetGoType() == GAMEOBJECT_TYPE_DOOR || GetGoType() == GAMEOBJECT_TYPE_BUTTON)
        {
            AI()->GossipHello(user->ToPlayer(), true);
            return;
        }
    }

    if (GetEntry() == 181690)
    {
        Player* gardener = user->ToPlayer();
        if (!gardener || !gardener->IsAlive() || !ActivateToQuest(gardener))
            return;
    }

    if (GetEntry() == 209059 && (!user->IsPlayer() || IsNeverVisible(user)))
        return;

    bool const dreadmaulPot = DreadmaulPots::PositionBit(GetMapId(), GetEntry(), GetDBTableGUIDLow()) != 0;
    if (dreadmaulPot)
    {
        Player const* player = user->ToPlayer();
        if (!player || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
            !player->canSeeOrDetect(this) || !IsWithinDistInMap(player, GetInteractionDistance()) ||
            !IsWithinLOSInMap(player) || !player->HasUncreditedDreadmaulPot(*this))
            return;
    }

    // Both the interaction packet and the lock spell reach this goober path.
    if (GetMapId() == 1116 && GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->goober.questID == 33115 &&
        (GetEntry() == 222690 || GetEntry() == 227271 || GetEntry() == 227272))
    {
        Player const* player = user->ToPlayer();
        if (!player || !player->IsAlive() || player->IsSpectator() || player->HasPendingTeleport() ||
            !player->canSeeOrDetect(this) || !IsWithinDistInMap(player, GetInteractionDistance()) ||
            !IsWithinLOSInMap(player) || player->GetQuestStatus(33115) != QUEST_STATUS_INCOMPLETE ||
            player->GetQuestObjectiveData(33115, GetEntry()))
            return;
    }

    // Broken Shore's Libram uses the ordinary goober credit and spell paths.
    // Check the actual interaction before either path can change player or object state.
    if (GetEntry() == 269154 && GetMapId() == 1220)
    {
        Player const* player = user->ToPlayer();
        if (!player || !player->IsAlive() || !IsWithinDistInMap(player, GetInteractionDistance())
            || !IsWithinLOSInMap(player) || player->GetQuestStatus(46073) != QUEST_STATUS_INCOMPLETE
            || !player->CanRewardWorldQuest(sQuestDataStore->GetQuestTemplate(46073)))
            return;
    }

    bool const shipwreckCage = ShipwreckCove::IsCage(*this);
    if (shipwreckCage && !ShipwreckCove::CanOpen(*this, user->ToPlayer()))
        return;

    if (Player* player = user->ToPlayer())
        if (!CanUseAridenCampObject(this, player))
            return;
    // by default spell caster is user
    Unit* spellCaster = user;
    uint32 spellId = 0;
    bool triggered = false;

    if (Player* playerUser = user->ToPlayer())
    {
        if (sScriptMgr->OnGossipHello(playerUser, this))
            return;

        if (AI()->GossipUse(playerUser))
            return;

        // We do not allow players to use the hidden objects.
        if (!isSpawned() || HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE | GO_FLAG_NOT_SELECTABLE))
            return;
    }

    // If cooldown data present in template
    if (uint32 cooldown = GetGOInfo()->GetCooldown())
    {
        if (m_cooldownTime > GameTime::GetGameTime())
            return;

        m_cooldownTime = GameTime::GetGameTime() + cooldown;
    }

    switch (GetGoType())
    {
        case GAMEOBJECT_TYPE_DOOR:                          //0
        case GAMEOBJECT_TYPE_BUTTON:                        //1
            //doors/buttons never really despawn, only reset to default state/flags
            UseDoorOrButton(0, false, user);

            if (Player* player = user->ToPlayer())
                if (Battleground* bg = player->GetBattleground())
                    bg->EventPlayerUsedGO(player, this);

            // activate script
            GetMap()->ScriptsStart(sGameObjectScripts, GetDBTableGUIDLow(), spellCaster, this);
            return;
        case GAMEOBJECT_TYPE_QUESTGIVER:                    //2
        {
            if (!user->IsPlayer())
                return;

            if (!sConditionMgr->IsPlayerMeetingCondition(user, GetGOInfo()->questgiver.conditionID1))
                return;

            Player* player = user->ToPlayer();
            player->PrepareGossipMenu(this, GetGOInfo()->questgiver.gossipID);
            player->SendPreparedGossip(this);
            return;
        }
        case GAMEOBJECT_TYPE_TRAP:                          //6
        {
            if (GetEntry() == WardensWatching::Trap && GetSpellId() == WardensWatching::SetTrap)
                return;

            GameObjectTemplate const* goInfo = GetGOInfo();
            if (!sConditionMgr->IsPlayerMeetingCondition(user, goInfo->trap.conditionID1))
                return;

            if (goInfo->trap.spell)
                CastSpell(user, goInfo->trap.spell);

            m_cooldownTime = GameTime::GetGameTime() + (goInfo->trap.cooldown ? goInfo->trap.cooldown : uint32(4));   // template or 4 seconds

            if (goInfo->trap.charges == 1)         // Deactivate after trigger
                SetLootState(GO_JUST_DEACTIVATED);
            return;
        }
        //Sitting: Wooden bench, chairs enzz
        case GAMEOBJECT_TYPE_CHAIR:                         //7
        {
            if (!user->IsPlayer())
                return;

            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            if (!sConditionMgr->IsPlayerMeetingCondition(user, info->chair.conditionID1))
                return;

            if (ChairListSlots.empty())        // this is called once at first chair use to make list of available slots
            {
                if (info->chair.chairslots > 0)     // sometimes chairs in DB have error in fields and we dont know number of slots
                    for (uint32 i = 0; i < info->chair.chairslots; ++i)
                        ChairListSlots[i].Clear(); // Last user of current slot set to 0 (none sit here yet)
                else
                    ChairListSlots[0].Clear();     // error in DB, make one default slot
            }

            Player* player = user->ToPlayer();

            // a chair may have n slots. we have to calculate their positions and teleport the player to the nearest one

            float lowestDist = DEFAULT_VISIBILITY_DISTANCE;

            uint32 nearest_slot = 0;
            float x_lowest = GetPositionX();
            float y_lowest = GetPositionY();

            // the object orientation + 1/2 pi
            // every slot will be on that straight line
            float orthogonalOrientation = GetOrientation()+M_PI*0.5f;
            // find nearest slot
            bool found_free_slot = false;
            for (auto& chairListSlot : ChairListSlots)
            {
                // the distance between this slot and the center of the go - imagine a 1D space
                float relativeDistance = GetObjectScale()* chairListSlot.first - GetObjectScale()*(info->chair.chairslots - 1) / 2.0f;

                float x_i = GetPositionX() + relativeDistance * std::cos(orthogonalOrientation);
                float y_i = GetPositionY() + relativeDistance * std::sin(orthogonalOrientation);

                if (chairListSlot.second)
                {
                    if (Player* ChairUser = ObjectAccessor::FindPlayer(chairListSlot.second))
                    {
                        if (ChairUser->IsSitState() && ChairUser->getStandState() != UNIT_STAND_STATE_SIT && ChairUser->GetExactDist2d(x_i, y_i) < 0.1f)
                            continue;        // This seat is already occupied by ChairUser. NOTE: Not sure if the ChairUser->getStandState() != UNIT_STAND_STATE_SIT check is required.
                        chairListSlot.second.Clear();
                    }
                    else // This seat is unoccupied.
                        chairListSlot.second.Clear();     // The seat may of had an occupant, but they're offline.
                }

                found_free_slot = true;

                // calculate the distance between the player and this slot
                float thisDistance = player->GetDistance2d(x_i, y_i);

                /* debug code. It will spawn a npc on each slot to visualize them.
                Creature* helper = player->SummonCreature(14496, x_i, y_i, GetPositionZ(), GetOrientation(), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 10000);
                std::ostringstream output;
                output << i << ": thisDist: " << thisDistance;
                helper->MonsterSay(output.str().c_str(), LANG_UNIVERSAL, 0);
                */

                if (thisDistance <= lowestDist)
                {
                    nearest_slot = chairListSlot.first;
                    lowestDist = thisDistance;
                    x_lowest = x_i;
                    y_lowest = y_i;
                }
            }

            if (found_free_slot)
            {
                auto itr = ChairListSlots.find(nearest_slot);
                if (itr != ChairListSlots.end())
                {
                    itr->second = player->GetGUID(); //this slot in now used by player
                    player->TeleportTo(GetMapId(), x_lowest, y_lowest, GetPositionZ(), GetOrientation(), TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);
                    player->SetStandState(UNIT_STAND_STATE_SIT_LOW_CHAIR + info->chair.chairheight);
                    return;
                }
            }
            //else
                //player->GetSession()->SendNotification("There's nowhere left for you to sit.");

            return;
        }
        //big gun, its a spell/aura
        case GAMEOBJECT_TYPE_GOOBER:                        //10
        {
            GameObjectTemplate const* info = GetGOInfo();
            ShipwreckCove::CaptiveGroup shipwreckCaptives{};

            if (user->IsPlayer())
            {
                Player* player = user->ToPlayer();
                if (CharmingDeception::IsCharm(*this) &&
                    (!player->IsAlive() || player->GetQuestStatus(CharmingDeception::Quest) != QUEST_STATUS_INCOMPLETE))
                    return;
                // Grave Mound requires the Mother of Wolves' remains collected by the active quest.
                if (GetEntry() == 228029 && GetMapId() == 1116 && GetDBTableGUIDLow() == 126073 &&
                    (!player->HasItemCount(106237, 1) || !player->GetQuestObjectiveData(34227, 89137)))
                    return;
                // Telmor's body piles require the torch looted from the forge and a fresh pile.
                if (GetEntry() == 227525 && GetMapId() == 1116 && GetAreaId() == 6920 && GetDBTableGUIDLow() &&
                    (!player->IsAlive() || player->GetQuestStatus(33988) != QUEST_STATUS_INCOMPLETE ||
                     !player->HasItemCount(108886, 1) || getLootState() != GO_READY || !isSpawned() ||
                     !player->InSamePhase(this) || !IsWithinDistInMap(player, GetInteractionDistance()) ||
                     !player->IsWithinLOSInMap(this)))
                    return;
                Creature* liberationCaptive = nullptr;
                if (GetEntry() == LiberationDay::Chain && !(liberationCaptive = FindLiberationCaptive(*this)))
                    return;
                if (shipwreckCage && !(shipwreckCaptives = ShipwreckCove::FindCaptives(*this)).front())
                    return;

                if (info->goober.pageID)                    // show page...
                    player->SendDirectMessage(WorldPackets::GameObject::PageText(GetGUID()).Write());
                else if (info->goober.gossipID)
                {
                    player->PrepareGossipMenu(this, info->goober.gossipID);
                    player->SendPreparedGossip(this);
                }

                if (info->goober.eventID)
                {
                    TC_LOG_DEBUG("maps.script", "Goober ScriptStart id %u for GO entry %u (GUID %lu).", info->goober.eventID, GetEntry(), GetDBTableGUIDLow());
                    GetMap()->ScriptsStart(sEventScripts, info->goober.eventID, player, this);
                    EventInform(info->goober.eventID);
                }

                // possible quest objective for active quests
                uint32 const gooberQuest = GetGooberQuestForPlayer(*this, *player);
                if (!dreadmaulPot && !helheimSpoils && gooberQuest && sQuestDataStore->GetQuestTemplate(gooberQuest))
                {
                    //Quest require to be active for GO using
                    if (player->GetQuestStatus(gooberQuest) != QUEST_STATUS_INCOMPLETE)
                        break;
                }

                if (Battleground* bg = player->GetBattleground())
                    bg->EventPlayerUsedGO(player, this);

                if (dreadmaulPot)
                {
                    if (!player->CreditDreadmaulPot(*this))
                        return;
                }
                else if (!shipwreckCage)
                    player->KillCreditGO(info->entry, GetGUID());
                if (liberationCaptive)
                    ReleaseLiberationCaptive(*this, *player, *liberationCaptive);

                GetMap()->ScriptsStart(sGameObjectScripts, GetDBTableGUIDLow(), player, this);
            }

            if (uint32 trapEntry = info->goober.linkedTrap)
                TriggeringLinkedGameObject(trapEntry, user);

            SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_IN_USE);
            SetLootState(GO_ACTIVATED, user);

            // this appear to be ok, however others exist in addition to this that should have custom (ex: 190510, 188692, 187389)
            if (info->goober.customAnim)
                SendCustomAnim(GetGoAnimProgress());
            else
                SetGoState(GO_STATE_ACTIVE);

            if (shipwreckCage)
            {
                Player& player = *user->ToPlayer();
                ShipwreckCove::ReleaseCaptives(shipwreckCaptives, player);
                player.KillCreditGO(info->entry, GetGUID());
            }

            m_cooldownTime = GameTime::GetGameTime() + (info->GetAutoCloseTime() ? info->GetAutoCloseTime() : 60);

            // cast this spell later if provided
            spellId = info->goober.spell;
            spellCaster = nullptr;

            break;
        }
        case GAMEOBJECT_TYPE_CAMERA:                        //13
        {
            if (!user->IsPlayer())
                return;

            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            Player* player = user->ToPlayer();

            if (info->camera.camera)
                player->SendCinematicStart(info->camera.camera);

            if (info->camera.eventID)
                GetMap()->ScriptsStart(sEventScripts, info->camera.eventID, player, this);

            return;
        }
        case GAMEOBJECT_TYPE_FISHINGNODE:                   //17
        {
            Player* player = user->ToPlayer();
            if (!player)
                return;

            if (player->GetGUID() != GetOwnerGUID())
                return;

            switch (getLootState())
            {
                case GO_READY:                              // ready for loot
                {
                    uint32 zone, subzone;
                    GetZoneAndAreaId(zone, subzone);

                    int32 zone_skill = sObjectMgr->GetFishingBaseSkillLevel(subzone);
                    if (!zone_skill)
                        zone_skill = sObjectMgr->GetFishingBaseSkillLevel(zone);

                    //provide error, no fishable zone or area should be 0
                    if (!zone_skill)
                        TC_LOG_ERROR("sql.sql", "Fishable areaId %u are not properly defined in `skill_fishing_base_level`.", subzone);

                    int32 skill = player->GetSkillValue(SKILL_FISHING);

                    int32 chance;
                    if (skill < zone_skill)
                    {
                        chance = int32(pow(static_cast<double>(skill)/zone_skill, 2) * 100);
                        if (chance < 1)
                            chance = 1;
                    }
                    else
                        chance = 100;

                    int32 roll = irand(1, 100);

                    TC_LOG_DEBUG("misc", "Fishing check (skill: %i zone min skill: %i chance %i roll: %i", skill, zone_skill, chance, roll);

                    // but you will likely cause junk in areas that require a high fishing skill (not yet implemented)
                    if (chance >= roll)
                    {
                        player->UpdateFishingSkill();

                        //TODO: I do not understand this hack. Need some explanation.
                        // prevent removing GO at spell cancel
                        RemoveFromOwner();
                        SetOwnerGUID(player->GetGUID());

                        //TODO: find reasonable value for fishing hole search
                        if (auto ok = LookupFishingHoleAround(*player, 20.0f + CONTACT_DISTANCE))
                        {
                            ok->Use(player);
                            SetLootState(GO_JUST_DEACTIVATED);
                        }
                        else
                            player->SendLoot(GetGUID(), LOOT_FISHING);
                    }
                    else // else: junk
                        player->SendLoot(GetGUID(), LOOT_FISHING_JUNK);
                    break;
                }
                case GO_JUST_DEACTIVATED:                   // nothing to do, will be deleted at next update
                    break;
                default:
                {
                    SetLootState(GO_JUST_DEACTIVATED);
                    player->SendDirectMessage(WorldPackets::GameObject::FishNotHooked().Write());
                    break;
                }
            }

            player->FinishSpell(CURRENT_CHANNELED_SPELL);
            return;
        }
        case GAMEOBJECT_TYPE_RITUAL:              //18
        {
            if (!user->IsPlayer())
                return;

            Player* player = user->ToPlayer();

            if (GetEntry() == 253679)
            {
                JoinDreadscarRitual(*player);
                return;
            }

            Unit* owner = GetOwner();

            GameObjectTemplate const* info = GetGOInfo();

            // ritual owner is set for GO's without owner (not summoned)
            if (!m_ritualOwner && !owner)
                m_ritualOwner = player;

            if (owner)
            {
                if (!owner->IsPlayer())
                    return;

                // accept only use by player from same group as owner, excluding owner itself (unique use already added in spell effect)
                if (player == owner->ToPlayer() || info->ritual.castersGrouped && !player->IsInSameRaidWith(owner->ToPlayer()))
                    return;

                // expect owner to already be channeling, so if not...
                if (!owner->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                    return;

                // in case summoning ritual caster is GO creator
                spellCaster = owner;
            }
            else
            {
                if (player != m_ritualOwner && (info->ritual.castersGrouped && !player->IsInSameRaidWith(m_ritualOwner)))
                    return;

                spellCaster = player;
            }

            AddUniqueUse(player);

            if (info->ritual.animSpell)
            {
                player->CastSpell(player, info->ritual.animSpell, true);

                // for this case, ritual.spellId is always triggered
                triggered = true;
            }

            // full amount unique participants including original summoner
            if (GetUniqueUseCount() == info->ritual.casters)
            {
                spellCaster = m_ritualOwner ? m_ritualOwner : spellCaster;
                if (m_ritualOwner)
                    spellCaster = m_ritualOwner;

                spellId = info->ritual.spell;

                if (spellId == 62330)                       // GO store nonexistent spell, replace by expected
                {
                    // spell have reagent and mana cost but it not expected use its
                    // it triggered spell in fact casted at currently channeled GO
                    spellId = 61993;
                    triggered = true;
                }

                // Cast casterTargetSpell at a random GO user
                // on the current DB there is only one gameobject that uses this (Ritual of Doom)
                // and its required target number is 1 (outter for loop will run once)
                if (info->ritual.casterTargetSpell && info->ritual.casterTargetSpell != 1) // No idea why this field is a bool in some cases
                    for (uint32 i = 0; i < info->ritual.casterTargetSpellTargets; i++)
                        // m_unique_users can contain only player GUIDs
                        if (Player* target = ObjectAccessor::GetPlayer(*this, Trinity::Containers::SelectRandomContainerElement(m_unique_users)))
                            spellCaster->CastSpell(target, info->ritual.casterTargetSpell, true);

                // finish owners spell
                if (owner)
                    owner->FinishSpell(CURRENT_CHANNELED_SPELL);

                // can be deleted now, if
                if (!info->ritual.ritualPersistent)
                    SetLootState(GO_JUST_DEACTIVATED);
                else
                {
                    // reset ritual for this GO
                    m_ritualOwner = nullptr;
                    m_unique_users.clear();
                    m_usetimes = 0;
                }
            }
            else
                return;

            // go to end function to spell casting
            break;
        }
        case GAMEOBJECT_TYPE_SPELLCASTER:                   //22
        {
            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            if (GetEntry() == TotalWar::Keg)
            {
                if (auto player = user->ToPlayer(); TotalWar::CanSmash(this, player))
                {
                    if (player->NeedDismount())
                        player->RemoveAurasByType(SPELL_AURA_MOUNTED);
                    player->CastSpell(this, TotalWar::Smash, false);
                }
                return;
            }

            if (info->spellCaster.partyOnly)
            {
                Unit* caster = GetOwner();
                if (!caster || !caster->IsPlayer())
                    return;

                if (!user->IsPlayer() || !user->ToPlayer()->IsInSameRaidWith(caster->ToPlayer()))
                    return;
            }

            if (user->NeedDismount())
                user->RemoveAurasByType(SPELL_AURA_MOUNTED);

            spellId = info->spellCaster.spell;

            AddUse();
            break;
        }
        case GAMEOBJECT_TYPE_MEETINGSTONE:                  //23
        {
            GameObjectTemplate const* info = GetGOInfo();

            if (!user->IsPlayer())
                return;

            Player* player = user->ToPlayer();

            Player* targetPlayer = ObjectAccessor::FindPlayer(player->GetSelection());

            // accept only use by player from same raid as caster, except caster itself
            if (!targetPlayer || targetPlayer == player || !targetPlayer->IsInSameRaidWith(player))
                return;

            if (Group* group = player->GetGroup())
                if (group->InChallenge() && player->InInstance() != targetPlayer->InInstance())
                    return;

            //required lvl checks!
            uint8 level = player->getLevel();
            if (level < info->meetingStone.minLevel)
                return;
            level = targetPlayer->getLevel();
            if (level < info->meetingStone.minLevel)
                return;

            if (info->entry == 194097)
                spellId = 61994;                            // Ritual of Summoning
            else
                spellId = 59782;                            // Summoning Stone Effect

            break;
        }

        case GAMEOBJECT_TYPE_FLAGSTAND:                     // 24
        case GAMEOBJECT_TYPE_CAPTURE_POINT:                 // 42
        {
            auto player = user->ToPlayer();
            if (!player)
                return;

            if (player->CanUseBattlegroundObject())
            {
                auto bg = player->GetBattleground();
                if (!bg)
                    return;

                if (player->GetVehicle())
                    return;

                player->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
                player->RemoveAurasByType(SPELL_AURA_MOD_INVISIBILITY);
                bool needDelete = true;
                bg->EventPlayerClickedOnFlag(player, this, needDelete);
                return;
            }
            break;
        }
        case GAMEOBJECT_TYPE_FISHINGHOLE:                   // 25
        {
            if (!user->IsPlayer())
                return;

            auto player = user->ToPlayer();

            player->SendLoot(GetGUID(), LOOT_FISHINGHOLE);
            player->UpdateAchievementCriteria(CRITERIA_TYPE_FISH_IN_GAMEOBJECT, GetGOInfo()->entry);
            player->UpdateAchievementCriteria(CRITERIA_TYPE_CATCH_FROM_POOL, GetGOInfo()->entry);
            return;
        }
        case GAMEOBJECT_TYPE_FLAGDROP:                      // 26
        case GAMEOBJECT_TYPE_NEW_FLAG_DROP:
        {
            if (!user->IsPlayer())
                return;

            auto player = user->ToPlayer();
            if (player->CanUseBattlegroundObject())
            {
                auto bg = player->GetBattleground();
                if (!bg)
                    return;

                if (player->GetVehicle())
                    return;

                bool needDelete = true;

                if (auto info = GetGOInfo())
                {
                    switch (info->entry)
                    {
                        case 227745: // Silverwing && Warsong Flags
                        case 227744:
                        case 228508: // Netherstorm Flag
                        {
                            switch (bg->GetTypeID(true))
                            {
                                case MS::Battlegrounds::BattlegroundTypeId::BattlegroundWarsongGulch:
                                case MS::Battlegrounds::BattlegroundTypeId::BrawlBattlegroundWarsongScramble:
                                case MS::Battlegrounds::BattlegroundTypeId::BrawlBattlegroundHotmoguTemplate:
                                case MS::Battlegrounds::BattlegroundTypeId::BrawlBattlegroundKotmoguTemplateSix:
                                case MS::Battlegrounds::BattlegroundTypeId::BattlegroundRatedEyeOfTheStorm:
                                case MS::Battlegrounds::BattlegroundTypeId::BattlegroundTwinPeaks:
                                case MS::Battlegrounds::BattlegroundTypeId::BattlegroundEyeOfTheStorm:
                                case MS::Battlegrounds::BattlegroundTypeId::BrawlEyeOfStorm:
                                case MS::Battlegrounds::BattlegroundTypeId::BattlegroundKotmoguTemplate:
                                case MS::Battlegrounds::BattlegroundTypeId::BrawlBattlegroundWarsongSix:
                                    bg->EventPlayerClickedOnFlag(player, this, needDelete);
                                    break;
                                default:
                                    break;
                            }
                            break;
                        }
                        case 266599: // Purple Dunkball
                        case 266678: // Orange Dunkball
                        case 266680: // Green Dunkball
                            if (bg->GetTypeID(true) == MS::Battlegrounds::BattlegroundTypeId::BrawlBattleground5 ||
                                bg->GetTypeID(true) == MS::Battlegrounds::BattlegroundTypeId::BrawlBattleground6)
                                bg->EventPlayerClickedOnFlag(player, this, needDelete);
                            break;
                        default:
                            break;
                    }
                }
                //this cause to call return, all flags must be deleted here!!
                if (needDelete)
                {
                    spellId = 0;
                    Delete();
                }
            }
            break;
        }
        case GAMEOBJECT_TYPE_BARBER_CHAIR:                  //32
        {
            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            if (!user->IsPlayer())
                return;

            Player* player = user->ToPlayer();
            if (!player)
                return;

            // fallback, will always work
            player->TeleportTo(GetMapId(), GetPositionX(), GetPositionY(), GetPositionZ(), GetOrientation(), TELE_TO_NOT_LEAVE_TRANSPORT | TELE_TO_NOT_LEAVE_COMBAT | TELE_TO_NOT_UNSUMMON_PET);
            player->SendDirectMessage(WorldPackets::Misc::EnableBarberShop().Write());
            player->SetStandState(UNIT_STAND_STATE_SIT_LOW_CHAIR + info->barberChair.chairheight, info->barberChair.SitAnimKit);

            if (IsHolidayActive(HOLIDAY_TRIAL_OF_STYLE))
                player->RemoveAura(241834);
            return;
        }
        case GAMEOBJECT_TYPE_NEW_FLAG:     //36
        {
            GameObjectTemplate const* goInfo = GetGOInfo();
            if (!goInfo)
                return;

            if (!sConditionMgr->IsPlayerMeetingCondition(user, goInfo->newflag.conditionID1))
                return;

            Player* player = user->ToPlayer();
            if (!player)
                return;

            if (!player->CanUseBattlegroundObject())
                return;

            bool needDelete = true;
            if (Battleground* bg = player->GetBattleground())
            {
                player->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
                player->RemoveAurasByType(SPELL_AURA_MOD_INVISIBILITY);
                bg->EventPlayerClickedOnFlag(player, this, needDelete);
                bg->EventPlayerUsedGO(player, this);
            }

            if (needDelete)
            {
                SetLootState(GO_JUST_DEACTIVATED);
                spellId = 0;
            }
            break;
        }
        case GAMEOBJECT_TYPE_ARTIFACT_FORGE:     //47
        {
            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            // if (!sConditionMgr->IsPlayerMeetingCondition(user, info->artifactForge.conditionID1))
                // return;

            if (!user->IsPlayer())
                return;

            Player* player = user->ToPlayer();
            Item* artifact = player->GetArtifactWeapon();
            if (!artifact)
            {
                WorldPackets::Misc::DisplayGameError display;
                display.Error = UIErrors::ERR_MUST_EQUIP_ARTIFACT;
                player->SendDirectMessage(display.Write());
                return;
            }
            uint32 categoryID = 0;
            if (ItemTemplate const* proto = artifact->GetTemplate())
                if (uint32 artifactID = proto->GetArtifactID())
                    if (ArtifactEntry const* entry = sArtifactStore.LookupEntry(artifactID))
                        categoryID = entry->ArtifactCategoryID;

            if (GetEntry() == 246520) // Fishing forge
            {
                if (categoryID != ARTIFACT_CATEGORY_FISH)
                {
                    WorldPackets::Misc::DisplayGameError display;
                    display.Error = UIErrors::ERR_MUST_EQUIP_ARTIFACT;
                    player->SendDirectMessage(display.Write());
                    return;
                }
            }
            else if (categoryID == ARTIFACT_CATEGORY_FISH)
            {
                WorldPackets::Misc::DisplayGameError display;
                display.Error = UIErrors::ERR_MUST_EQUIP_ARTIFACT;
                player->SendDirectMessage(display.Write());
                return;
            }

            WorldPackets::Artifact::ForgeOpenResult artifactForgeOpened;
            artifactForgeOpened.ArtifactGUID = artifact->GetGUID();
            artifactForgeOpened.GameObjectGUID = GetGUID();
            player->SendDirectMessage(artifactForgeOpened.Write());
            return;
        }
        case GAMEOBJECT_TYPE_MAILBOX:
        {
            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            if (!user->IsPlayer())
                return;

            if (!sConditionMgr->IsPlayerMeetingCondition(user, info->mailbox.conditionID1))
                return;

            return;
        }
        case GAMEOBJECT_TYPE_TEXT:
        {
            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            Player* player = user->ToPlayer();
            if (!player)
                return;

            // Both Stormwind wanted notices are mounted on walls in the quest phase.
            if (GetEntry() == 252347 && GetMapId() == 0 &&
                (GetDBTableGUIDLow() == 11712130 || GetDBTableGUIDLow() == 11712131) &&
                (!player->IsAlive() || !player->canSeeOrDetect(this) ||
                    !IsWithinDistInMap(player, GetInteractionDistance()) || !player->IsWithinLOSInMap(this)))
                return;

            if (!sConditionMgr->IsPlayerMeetingCondition(player, info->text.conditionID1))
                return;

            if (info->text.pageID)
                player->SendDirectMessage(WorldPackets::GameObject::PageText(GetGUID()).Write());

            return;
        }
        case GAMEOBJECT_TYPE_CHALLENGE_MODE_REWARD:
        {
            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            if (!user->IsPlayer())
                return;

            user->ToPlayer()->SendLoot(GetGUID(), LOOT_CORPSE);
            return;
        }
        case GAMEOBJECT_TYPE_UI_LINK:
        {
            GameObjectTemplate const* info = GetGOInfo();
            if (!info)
                return;

            if (!user->IsPlayer())
                return;

            if (Player* player = user->ToPlayer())
                player->SendDirectMessage(WorldPackets::GameObject::GameObjectUiAction(GetGUID(), info->UILink.UILinkType).Write());
            return;
        }
        default:
            if (GetGoType() >= MAX_GAMEOBJECT_TYPE)
                TC_LOG_ERROR("misc", "GameObject::Use(): unit (type: %u, guid: %u, name: %s) tries to use object (guid: %u, entry: %u, name: %s) of unknown type (%u)",
                    user->GetTypeId(), user->GetGUIDLow(), user->GetName(), GetGUIDLow(), GetEntry(), GetGOInfo()->name.c_str(), GetGoType());
            break;
    }

    if (!spellId)
        return;

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        if (!user->IsPlayer() || !sOutdoorPvPMgr->HandleCustomSpell(user->ToPlayer(), spellId, this))
            TC_LOG_DEBUG("misc", "WORLD: unknown spell id %u at use action for gameobject (Entry: %u GoType: %u)", spellId, GetEntry(), GetGoType());
        else
            TC_LOG_DEBUG("misc", "WORLD: %u non-dbc spell was handled by OutdoorPvP", spellId);
        return;
    }

    if (spellCaster)
        spellCaster->CastSpell(user, spellInfo, triggered);
    else
        CastSpell(user, spellId);

    if (rampartsCrystal && user->HasAura(InvisibleRamparts::Charged))
        user->ToPlayer()->UpdateForQuestWorldObjects();
}

SpellCastResult GameObject::CastSpell(Unit* target, uint32 spellId)
{
    if (target)
        if (Player* tmpPlayer = target->ToPlayer())
            if (tmpPlayer->IsSpectator())
                return SPELL_FAILED_ERROR;

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
        return SPELL_FAILED_ERROR;

    bool self = false;

    GameObjectTemplate const* goInfo = GetGOInfo();
    bool const illusionCharm = spellId == CharmingDeception::Illusion && CharmingDeception::IsCharm(*this);
    Player* sabermawOpener = nullptr;
    if (spellId == 130873 && GetEntry() == 230115 && GetMapId() == 1116 && GetAreaId() == 7052 && GetDBTableGUIDLow() &&
        goInfo->type == GAMEOBJECT_TYPE_GOOBER && goInfo->goober.questID == 34515 && goInfo->goober.spell == spellId)
    {
        sabermawOpener = target ? target->ToPlayer() : nullptr;
        if (!sabermawOpener || sabermawOpener->GetQuestStatus(34515) != QUEST_STATUS_INCOMPLETE)
            return SPELL_FAILED_ERROR;
    }

    // The village scroll's credit spell targets the player using the actual goober.
    if (spellId == 104127 && GetMapId() == 860 && goInfo->type == GAMEOBJECT_TYPE_GOOBER && goInfo->goober.questID == 29778 &&
        goInfo->goober.spell == spellId && GetDBTableGUIDLow() &&
        (GetEntry() == 209656 || GetEntry() == 209660 || GetEntry() == 209661 || GetEntry() == 209663))
        self = true;
    if (!illusionCharm && !sabermawOpener && goInfo->type != GAMEOBJECT_TYPE_TRAP && target && target->HasAuraType(SPELL_AURA_MOD_STEALTH))
        self = true;

    for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (spellInfo->EffectMask < uint32(1 << i))
            break;

        if (spellInfo->Effects[i]->TargetA.GetTarget() == TARGET_UNIT_CASTER)
        {
            self = true;
            break;
        }
    }

    if (goInfo->type == GAMEOBJECT_TYPE_TRAP && GetOwner() && target && target->HasAuraType(SPELL_AURA_MOD_STEALTH))
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (spellInfo->EffectMask < uint32(1 << i))
                break;

            if (spellInfo->Effects[i]->TargetA.GetTarget() == TARGET_DEST_DYNOBJ_ENEMY)
            {
                self = true;
                break;
            }
        }
    }

    if (self)
    {
        if (target)
            return target->CastSpell(target, spellInfo, true);

        return SPELL_FAILED_ERROR;
    }

    if (goInfo->type == GAMEOBJECT_TYPE_TRAP && target && target->IsPlayer())
    {
        target->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_USE);
    }

    //summon world trigger
    Creature* trigger = SummonTrigger(GetPositionX(), GetPositionY(), GetPositionZ(), 0, spellInfo->CalcCastTime() + 100);
    if (!trigger)
        return SPELL_FAILED_ERROR;
    if (illusionCharm)
        trigger->SetGuidValue(UNIT_FIELD_CREATED_BY, GetGUID());
    if (spellId == FollowingTheYoungHome::SummonWhelp && FollowingTheYoungHome::IsEgg(this))
        trigger->SetGuidValue(UNIT_FIELD_CREATED_BY, GetGUID());
    if (sabermawOpener)
    {
        // Keep the flare centered on the cage and let SmartAI resolve the actual opener.
        trigger->SetGuidValue(UNIT_FIELD_CREATED_BY, sabermawOpener->GetGUID());
        trigger->SetPhaseId(GetPhases(), false);
    }

    if (Unit* owner = GetOwner())
    {
        trigger->setFaction(owner->getFaction());
        // needed for GO casts for proper target validation checks
        trigger->SetGuidValue(UNIT_FIELD_SUMMONED_BY, owner->GetGUID());
        return trigger->CastSpell(target ? target : trigger, spellInfo, true, nullptr, nullptr, owner->GetGUID());
    }
    else
    {
        if (target)
            trigger->SetPhaseMask(target->GetPhaseMask(), true);
        if (spellId == BaeldunRescue::FireCue && GetEntry() == BaeldunRescue::ValveTrap &&
            GetMapId() == MarleyFlight::MapId && GetAreaId() == BaeldunRescue::Interior && GetDBTableGUIDLow())
            trigger->SetPhaseId(GetPhases(), false);
        trigger->setFaction(14);
        // Set owner guid for target if no owner available - needed by trigger auras
        // - trigger gets despawned and there's no caster avalible (see AuraEffect::TriggerSpell())
        return trigger->CastSpell(target ? target : trigger, spellInfo, true, nullptr, nullptr, target ? target->GetGUID() : ObjectGuid::Empty);
    }
}

void GameObject::SendCustomAnim(uint32 animID, bool playAsDespawn /*= false*/)
{
    WorldPackets::GameObject::GoCustomAnim customAnim;
    customAnim.ObjectGUID = GetGUID();
    customAnim.CustomAnim = animID;
    customAnim.PlayAsDespawn = playAsDespawn;
    SendMessageToSet(customAnim.Write(), true);
}

void GameObject::SendGOPlaySpellVisual(uint32 spellVisualID, ObjectGuid activatorGuid /*= ObjectGuid::Empty*/)
{
    WorldPackets::GameObject::GameObjectPlaySpellVisual objectSpellVisual;
    objectSpellVisual.ActivatorGUID = activatorGuid;
    objectSpellVisual.ObjectGUID = GetGUID();
    objectSpellVisual.SpellVisualID = spellVisualID;
    SendMessageToSet(objectSpellVisual.Write(), true);
}

void GameObject::SetAnimKitId(uint16 animKitID, bool maintain /*= false*/)
{
    if (_animKitId == animKitID)
        return;

    if (animKitID && !sAnimKitStore.LookupEntry(animKitID))
        return;

    if (!maintain)
        _animKitId = animKitID;
    else
        _animKitId = 0;

    WorldPackets::GameObject::GameObjectActivateAnimKit activateAnimKit;
    activateAnimKit.ObjectGUID = GetGUID();
    activateAnimKit.AnimKitID = animKitID;
    activateAnimKit.Maintain = !maintain;
    SendMessageToSet(activateAnimKit.Write(), true);
}

bool GameObject::IsInRange(float x, float y, float z, float radius) const
{
    GameObjectDisplayInfoEntry const* info = sGameObjectDisplayInfoStore.LookupEntry(m_goInfo->displayId);
    if (!info)
        return IsWithinDist3d(x, y, z, radius);

    float sinA = std::sin(GetOrientation());
    float cosA = std::cos(GetOrientation());
    float dx = x - GetPositionX();
    float dy = y - GetPositionY();
    float dz = z - GetPositionZ();
    // Matching 7.3.5 GameObjectModel uses orientation about Z and object scale.
    // Invert that same world transform; swapping X/Y rejects valid faces of
    // non-square models. Radius stays in world yards after scaling the DB2 box.
    float localX = cosA * dx + sinA * dy;
    float localY = -sinA * dx + cosA * dy;
    float scale = GetObjectScale();
    return localX < info->GeoBoxMax.X * scale + radius && localX > info->GeoBoxMin.X * scale - radius
        && localY < info->GeoBoxMax.Y * scale + radius && localY > info->GeoBoxMin.Y * scale - radius
        && dz < info->GeoBoxMax.Z * scale + radius && dz > info->GeoBoxMin.Z * scale - radius;
}

void GameObject::EventInform(uint32 eventId)
{
    if (!eventId)
        return;

    if (AI())
        AI()->EventInform(eventId);

    if (m_zoneScript)
        m_zoneScript->ProcessEvent(this, eventId);
}

// overwrite WorldObject function for proper name localization
const char* GameObject::GetNameForLocaleIdx(LocaleConstant localeConstant) const
{
    if (localeConstant != DEFAULT_LOCALE)
    {
        auto uloc_idx = uint8(localeConstant);
        if (GameObjectLocale const* cl = sObjectMgr->GetGameObjectLocale(GetEntry()))
            if (cl->Name.size() > uloc_idx && !cl->Name[uloc_idx].empty())
                return cl->Name[uloc_idx].c_str();
    }

    return GetName();
}

void GameObject::UpdatePackedRotation()
{
    static const int32 PACK_YZ = 1 << 20;
    static const int32 PACK_X = PACK_YZ << 1;

    static const int32 PACK_YZ_MASK = (PACK_YZ << 1) - 1;
    static const int32 PACK_X_MASK = (PACK_X << 1) - 1;

    int8 w_sign = (m_worldRotation.w >= 0.f ? 1 : -1);
    int64 x = int32(m_worldRotation.x * PACK_X)  * w_sign & PACK_X_MASK;
    int64 y = int32(m_worldRotation.y * PACK_YZ) * w_sign & PACK_YZ_MASK;
    int64 z = int32(m_worldRotation.z * PACK_YZ) * w_sign & PACK_YZ_MASK;
    m_packedRotation = z | (y << 21) | (x << 42);
}

void GameObject::SetWorldRotation(float qx, float qy, float qz, float qw)
{
    G3D::Quat rotation(qx, qy, qz, qw);
    rotation.unitize();
    m_worldRotation.x = rotation.x;
    m_worldRotation.y = rotation.y;
    m_worldRotation.z = rotation.z;
    m_worldRotation.w = rotation.w;
    UpdatePackedRotation();
}

void GameObject::SetParentRotation(G3D::Quat const& rotation)
{
    SetFloatValue(GAMEOBJECT_FIELD_PARENT_ROTATION + 0, rotation.x);
    SetFloatValue(GAMEOBJECT_FIELD_PARENT_ROTATION + 1, rotation.y);
    SetFloatValue(GAMEOBJECT_FIELD_PARENT_ROTATION + 2, rotation.z);
    SetFloatValue(GAMEOBJECT_FIELD_PARENT_ROTATION + 3, rotation.w);
}

void GameObject::SetWorldRotationAngles(float z_rot, float y_rot, float x_rot)
{
    G3D::Quat quat(G3D::Matrix3::fromEulerAnglesZYX(z_rot, y_rot, x_rot));
    SetWorldRotation(quat.x, quat.y, quat.z, quat.w);
}

void GameObject::ModifyHealth(int32 change, Unit* caster /*= NULL*/, uint32 spellId /*= 0*/, ObjectGuid CasterGUID)
{
    if (!m_goValue.Building.MaxHealth || !change)
        return;

    // prevent double destructions of the same object
    if (change < 0 && !m_goValue.Building.Health)
        return;

    if (int32(m_goValue.Building.Health) + change <= 0)
        m_goValue.Building.Health = 0;
    else if (int32(m_goValue.Building.Health) + change >= int32(m_goValue.Building.MaxHealth))
        m_goValue.Building.Health = m_goValue.Building.MaxHealth;
    else
        m_goValue.Building.Health += change;

    // Set the health bar, value = 255 * healthPct;
    SetGoAnimProgress(m_goValue.Building.Health * 255 / m_goValue.Building.MaxHealth);

    Player* player = caster ? caster->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;

    // dealing damage, send packet
    // TODO: is there any packet for healing?
    if (change < 0 && player)
    {
        WorldPackets::GameObject::DestructibleBuildingDamage buildingDamage;
        buildingDamage.Target = GetGUID();
        buildingDamage.Caster = player->GetGUID(); // Origian caster GUID. This Player
        buildingDamage.Owner = CasterGUID;         // Caster GUID. This Player, Unit or GO
        buildingDamage.Damage = -change;
        buildingDamage.SpellID = spellId;
        player->SendDirectMessage(buildingDamage.Write());
    }

    GameObjectDestructibleState newState = GetDestructibleState();

    if (!m_goValue.Building.Health)
        newState = GO_DESTRUCTIBLE_DESTROYED;
    else if (m_goValue.Building.Health <= 10000/*GetGOInfo()->destructibleBuilding.damagedNumHits*/) // TODO: Get health somewhere
        newState = GO_DESTRUCTIBLE_DAMAGED;
    else if (m_goValue.Building.Health == m_goValue.Building.MaxHealth)
        newState = GO_DESTRUCTIBLE_INTACT;

    if (newState == GetDestructibleState())
        return;

    SetDestructibleState(newState, player, false);
}

void GameObject::SetDestructibleState(GameObjectDestructibleState state, Player* eventInvoker /*= NULL*/, bool setHealth /*= false*/)
{
    // the user calling this must know he is already operating on destructible gameobject
    ASSERT(GetGoType() == GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING);

    switch (state)
    {
        case GO_DESTRUCTIBLE_INTACT:
            RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DAMAGED | GO_FLAG_DESTROYED);
            SetDisplayId(m_goInfo->displayId);
            if (setHealth)
            {
                m_goValue.Building.Health = m_goValue.Building.MaxHealth;
                SetGoAnimProgress(255);
            }
            EnableCollision(true);
            break;
        case GO_DESTRUCTIBLE_DAMAGED:
        {
            EventInform(m_goInfo->destructibleBuilding.DamagedEvent);
            sScriptMgr->OnGameObjectDamaged(this, eventInvoker);
            if (eventInvoker)
                if (Battleground* bg = eventInvoker->GetBattleground())
                    bg->EventPlayerDamagedGO(eventInvoker, this, m_goInfo->destructibleBuilding.DamagedEvent);

            RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DESTROYED);
            SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DAMAGED);

            uint32 modelId = m_goInfo->destructibleBuilding.DestructibleModelRec;
            if (DestructibleModelDataEntry const* modelData = sDestructibleModelDataStore.LookupEntry(m_goInfo->destructibleBuilding.DestructibleModelRec))
                if (modelData->State1Wmo)
                    modelId = modelData->State1Wmo;
            SetDisplayId(modelId);

            if (setHealth)
            {
                m_goValue.Building.Health = 10000/*m_goInfo->destructibleBuilding.damagedNumHits*/;
                uint32 maxHealth = m_goValue.Building.MaxHealth;
                // in this case current health is 0 anyway so just prevent crashing here
                if (!maxHealth)
                    maxHealth = 1;
                SetGoAnimProgress(m_goValue.Building.Health * 255 / maxHealth);
            }
            break;
        }
        case GO_DESTRUCTIBLE_DESTROYED:
        {
            sScriptMgr->OnGameObjectDestroyed(this, eventInvoker);
            EventInform(m_goInfo->destructibleBuilding.DestroyedEvent);
            if (eventInvoker)
            {
                if (Battleground* bg = eventInvoker->GetBattleground())
                {
                    bg->EventPlayerDamagedGO(eventInvoker, this, m_goInfo->destructibleBuilding.DestroyedEvent);
                    bg->DestroyGate(eventInvoker, this);
                }
            }

            RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DAMAGED);
            SetFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DESTROYED);

            uint32 modelId = m_goInfo->displayId;
            if (DestructibleModelDataEntry const* modelData = sDestructibleModelDataStore.LookupEntry(m_goInfo->destructibleBuilding.DestructibleModelRec))
                if (modelData->State2Wmo)
                    modelId = modelData->State2Wmo;
            SetDisplayId(modelId);

            if (setHealth)
            {
                m_goValue.Building.Health = 0;
                SetGoAnimProgress(0);
            }
            EnableCollision(false);
            break;
        }
        case GO_DESTRUCTIBLE_REBUILDING:
        {
            EventInform(m_goInfo->destructibleBuilding.RebuildingEvent);
            RemoveFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DAMAGED | GO_FLAG_DESTROYED);

            uint32 modelId = m_goInfo->displayId;
            if (DestructibleModelDataEntry const* modelData = sDestructibleModelDataStore.LookupEntry(m_goInfo->destructibleBuilding.DestructibleModelRec))
                if (modelData->State3Wmo)
                    modelId = modelData->State3Wmo;
            SetDisplayId(modelId);

            // restores to full health
            if (setHealth)
            {
                m_goValue.Building.Health = m_goValue.Building.MaxHealth;
                SetGoAnimProgress(255);
            }
            EnableCollision(true);
            break;
        }
    }

    UpdateObjectVisibility();
}

GameObjectDestructibleState GameObject::GetDestructibleState() const
{
    if (HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DESTROYED))
        return GO_DESTRUCTIBLE_DESTROYED;
    if (HasFlag(GAMEOBJECT_FIELD_FLAGS, GO_FLAG_DAMAGED))
        return GO_DESTRUCTIBLE_DAMAGED;
    return GO_DESTRUCTIBLE_INTACT;
}

void GameObject::SetLootState(LootState state, Unit* unit)
{
    m_lootState = state;
    AI()->OnStateChanged(state, unit);
    sScriptMgr->OnGameObjectLootStateChanged(this, state, unit);
    // Door collision follows its physical pose in SetGoState. Applying the
    // generic loot rule here re-blocks open doors and unblocks closed resets.
    if (GetGoType() == GAMEOBJECT_TYPE_DOOR)
        return;
    if (m_model)
    {
        bool collision = false;

        // Use the current go state
        if (GetGoState() != GO_STATE_READY && (state == GO_ACTIVATED || state == GO_JUST_DEACTIVATED) || state == GO_READY)
            collision = !collision;

        EnableCollision(collision);
    }
}

void GameObject::SetGoState(GOState state)
{
    SetByteValue(GAMEOBJECT_FIELD_BYTES_1, GAMEOJBECT_BYTES_0_STATE, state);

    sScriptMgr->OnGameObjectStateChanged(this, state);
    if (m_model && !IsTransport())
    {
        if (!IsInWorld())
            return;

        // startOpen determines whether we are going to add or remove the LoS on activation
        auto collision = false;
        if (state == GO_STATE_READY)
            collision = !collision;

        EnableCollision(collision);
    }

    auto visualBeforeComplete = m_goInfo->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST];

    switch (state)
    {
        case GO_STATE_READY:
            if (!m_goInfo->visualQuestID)
            {
                if (auto worldEffectID = visualBeforeComplete.StateWorldEffectID)
                    SetUInt32Value(GAMEOBJECT_FIELD_STATE_WORLD_EFFECT_ID, worldEffectID);
                if (auto stateVisualID = visualBeforeComplete.SpellStateVisualID)
                    SetUInt32Value(GAMEOBJECT_FIELD_STATE_SPELL_VISUAL_ID, stateVisualID);
            }

            if (auto visualID = GetGOInfo()->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellVisualID)
                SetUInt32Value(GAMEOBJECT_FIELD_SPELL_VISUAL_ID, visualID);

            break;
        default:
            if (!m_goInfo->visualQuestID)
            {
                if (visualBeforeComplete.StateWorldEffectID)
                    SetUInt32Value(GAMEOBJECT_FIELD_STATE_WORLD_EFFECT_ID, 0);
                if (auto stateVisualID = visualBeforeComplete.SpellStateVisualID)
                    SetUInt32Value(GAMEOBJECT_FIELD_STATE_SPELL_VISUAL_ID, stateVisualID);
            }
            if (GetGOInfo()->visualData[GO_VISUAL_BEFORE_COMPLETE_QUEST].SpellVisualID)
                SetUInt32Value(GAMEOBJECT_FIELD_SPELL_VISUAL_ID, 0);

            break;
    }
}

uint32 GameObject::GetTransportPeriod() const
{
    return 0;
}

uint32 GameObject::GetPathProgress() const
{
    return 0;
}

void GameObject::SetTransportState(GOState state, uint32 stopFrame /*= 0*/)
{
    if (GetGoState() == state)
        return;

    if (state == GO_STATE_TRANSPORT_ACTIVE)
        SetGoState(GO_STATE_TRANSPORT_ACTIVE);
    else
        SetGoState(GOState(GO_STATE_TRANSPORT_STOPPED + stopFrame));
}

void GameObject::SetDisplayId(uint32 displayid)
{
    SetUInt32Value(GAMEOBJECT_FIELD_DISPLAY_ID, displayid);
    UpdateModel();
}

void GameObject::SetPhaseMask(uint32 newPhaseMask, bool update)
{
    WorldObject::SetPhaseMask(newPhaseMask, update);
    if (m_model && m_model->isCollisionEnabled())
        EnableCollision(true);
}

uint8 GameObject::GetNameSetId() const
{
    switch (GetGoType())
    {
        case GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING:
            if (DestructibleModelDataEntry const* modelData = sDestructibleModelDataStore.LookupEntry(m_goInfo->destructibleBuilding.DestructibleModelRec))
            {
                switch (GetDestructibleState())
                {
                    case GO_DESTRUCTIBLE_INTACT:
                        return modelData->State0NameSet;
                    case GO_DESTRUCTIBLE_DAMAGED:
                        return modelData->State1NameSet;
                    case GO_DESTRUCTIBLE_DESTROYED:
                        return modelData->State2NameSet;
                    case GO_DESTRUCTIBLE_REBUILDING:
                        return modelData->State3NameSet;
                    default:
                        break;
                }
            }
            break;
        case GAMEOBJECT_TYPE_GARRISON_BUILDING:
        case GAMEOBJECT_TYPE_GARRISON_PLOT:
        case GAMEOBJECT_TYPE_PHASEABLE_MO:
            return GetByteValue(GAMEOBJECT_FIELD_FLAGS, 1) & 0xF;
        default:
            break;
    }

    return 0;
}

void GameObject::EnableCollision(bool enable)
{
    if (!m_model || m_goInfo->IgnoreDynLos)
        return;

    /*if (enable && !GetMap()->ContainsGameObjectModel(*m_model))
        GetMap()->InsertGameObjectModel(*m_model);*/

    m_model->enableCollision(enable);
}

void GameObject::UpdateModel()
{
    if (!IsInWorld())
        return;
    if (m_model)
        if (GetMap()->ContainsGameObjectModel(*m_model))
            GetMap()->RemoveGameObjectModel(*m_model);
    delete m_model;
    m_model = CreateModel();
    if (m_model)
        GetMap()->InsertGameObjectModel(*m_model);
}

bool GameObject::_IsWithinDist(WorldObject const* obj, float dist2compare, bool is3D, bool ignoreObjectSize) const
{
    //! Following check does check 3d distance
    return IsInRange(obj->GetPositionX(), obj->GetPositionY(), obj->GetPositionZ(), dist2compare);
}

Player* GameObject::GetLootRecipient() const
{
    if (!m_lootRecipient)
        return nullptr;
    return ObjectAccessor::FindPlayer(m_lootRecipient);
}

Group* GameObject::GetLootRecipientGroup() const
{
    if (!m_lootRecipientGroup)
        return nullptr;
    return sGroupMgr->GetGroupByGUID(m_lootRecipientGroup);
}

void GameObject::SetLootRecipient(Unit* unit)
{
    // set the player whose group should receive the right
    // to loot the creature after it dies
    // should be set to NULL after the loot disappears

    if (!unit)
    {
        m_lootRecipient.Clear();
        m_lootRecipientGroup.Clear();
        return;
    }

    if (!unit->IsPlayer() && !unit->IsVehicle())
        return;

    Player* player = unit->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!player)                                             // normal creature, no player involved
        return;

    m_lootRecipient = player->GetGUID();
    if (Group* group = player->GetGroup())
        m_lootRecipientGroup = group->GetGUID();
}

bool GameObject::IsLootAllowedFor(Player const* player) const
{
    if (!m_lootRecipient && !m_lootRecipientGroup)
        return true;

    if (player->GetGUID() == m_lootRecipient)
        return true;

    Group const* playerGroup = player->GetGroup();
    if (!playerGroup || playerGroup != GetLootRecipientGroup()) // if we dont have a group we arent the recipient
        return false;                                           // if go doesnt have group bound it means it was solo killed by someone else

    return true;
}

bool GameObject::HasLootRecipient() const
{
    return m_lootRecipient || m_lootRecipientGroup;
}

void GameObject::BuildValuesUpdate(uint8 updateType, ByteBuffer* data, Player* target) const
{
    if (!target)
        return;

    bool campObject = IsAridenCampObject(this);
    bool const invasionBanner = MardumInvasionBanner::IsBanner(*this);
    bool const sagaGrave = TruthguardSaga::IsGrave(GetMapId(), GetEntry(), GetDBTableGUIDLow());
    bool const rampartsCrystal = InvisibleRamparts::IsCrystal(GetMapId(), GetEntry(), GetDBTableGUIDLow());
    bool const personalFlags = campObject || IsQuestLootChest(*this) || invasionBanner || sagaGrave || rampartsCrystal ||
        IsSharasdalPickup(*this);
    bool const bannerUsed = invasionBanner && (target->GetQuestRewardStatus(MardumInvasionBanner::Quest) ||
        target->GetQuestObjectiveData(MardumInvasionBanner::Quest, GetEntry()) > 0);
    bool const unavailable = (campObject && !CanUseAridenCampObject(this, target)) ||
        QuestLootChest::IsUnavailable(*this, target) || bannerUsed ||
        (sagaGrave && TruthguardSaga::IsGraveUseBlocked(*target, GetEntry())) ||
        (rampartsCrystal && !InvisibleRamparts::CanCarryCrystal(*target));
    bool forcedFlags = personalFlags || (GetGoType() == GAMEOBJECT_TYPE_CHEST && GetGOInfo()->chest.usegrouplootrules && HasLootRecipient());
    bool targetIsGM = target->isGameMaster();

    std::size_t blockCount = UpdateMask::GetBlockCount(m_valuesCount);

    ObjectGuid ownerGUID = GetOwnerGUID();
    uint32* flags = GameObjectUpdateFieldFlags;
    uint32 visibleFlag = UF_FLAG_PUBLIC;
    if (ownerGUID == target->GetGUID())
        visibleFlag |= UF_FLAG_OWNER;

    *data << uint8(blockCount);
    std::size_t maskPos = data->wpos();
    data->resize(data->size() + blockCount * sizeof(UpdateMask::BlockType));

    for (uint16 index = 0; index < m_valuesCount; ++index)
    {
        if (_fieldNotifyFlags & flags[index] || (updateType == UPDATETYPE_VALUES ? _changesMask[index] : m_uint32Values[index]) && flags[index] & visibleFlag || index == GAMEOBJECT_FIELD_FLAGS && forcedFlags || personalFlags && index == OBJECT_FIELD_DYNAMIC_FLAGS)
        {
            UpdateMask::SetUpdateBit(data->contents() + maskPos, index);

            if (index == OBJECT_FIELD_DYNAMIC_FLAGS)
            {
                uint16 dynFlags = 0;
                int16 pathProgress = -1;
                switch (GetGoType())
                {
                    case GAMEOBJECT_TYPE_QUESTGIVER:
                        if (ActivateToQuest(target))
                            dynFlags |= GO_DYNFLAG_LO_ACTIVATE;
                        break;
                    case GAMEOBJECT_TYPE_CHEST:
                    case GAMEOBJECT_TYPE_GOOBER:
                    case GAMEOBJECT_TYPE_CAPTURE_POINT:
                        if (ActivateToQuest(target))
                            dynFlags |= GO_DYNFLAG_LO_ACTIVATE | GO_DYNFLAG_LO_SPARKLE;
                        else if (targetIsGM)
                            dynFlags |= GO_DYNFLAG_LO_ACTIVATE;
                        break;
                    case GAMEOBJECT_TYPE_GENERIC:
                    case GAMEOBJECT_TYPE_SPELL_FOCUS:
                        if (ActivateToQuest(target))
                            dynFlags |= GO_DYNFLAG_LO_SPARKLE;
                        break;
                    case GAMEOBJECT_TYPE_SPELLCASTER:
                        if (rampartsCrystal && ActivateToQuest(target))
                            dynFlags |= GO_DYNFLAG_LO_ACTIVATE | GO_DYNFLAG_LO_SPARKLE;
                        break;
                    case GAMEOBJECT_TYPE_GATHERING_NODE:
                        // Serpentbloom, Blood Nettle and Budding Flowers use quest-only gathering loot.
                        if ((IsQuestLootChest(*this) || GetEntry() == 13891 || GetEntry() == 209059 ||
                            GetEntry() == 201737 || GetEntry() == 201738) &&
                            ActivateToQuest(target))
                            dynFlags |= GO_DYNFLAG_LO_ACTIVATE | GO_DYNFLAG_LO_SPARKLE;
                        break;
                    case GAMEOBJECT_TYPE_TRANSPORT:
                    {
                        dynFlags = GetUInt16Value(OBJECT_FIELD_DYNAMIC_FLAGS, 0);
                        pathProgress = GetUInt16Value(OBJECT_FIELD_DYNAMIC_FLAGS, 1);
                        break;
                    }
                    case GAMEOBJECT_TYPE_MAP_OBJ_TRANSPORT:
                    {
                        if (uint32 transportPeriod = GetTransportPeriod())
                        {
                            auto timer = float(m_goValue.Transport.PathProgress % transportPeriod);
                            pathProgress = int16(timer / float(transportPeriod) * 65535.0f);
                        }
                        break;
                    }
                    case GAMEOBJECT_TYPE_CHALLENGE_MODE_REWARD:
                        if (sChallengeMgr->HasOploteLoot(target->GetGUID()))
                            dynFlags |= GO_DYNFLAG_LO_CHALLENGE_UNLOCK; // Unlock Go for 7.2.0
                        else
                            dynFlags |= GO_DYNFLAG_LO_CHALLENGE_ERROR; // Error unlock go
                        break;
                    default:
                        break;
                }

                if (unavailable)
                    dynFlags &= ~(GO_DYNFLAG_LO_ACTIVATE | GO_DYNFLAG_LO_SPARKLE);
                *data << uint16(dynFlags);
                *data << int16(pathProgress);
            }
            else if (index == GAMEOBJECT_FIELD_FLAGS)
            {
                uint32 goFlags = m_uint32Values[GAMEOBJECT_FIELD_FLAGS];
                if (unavailable)
                    goFlags |= GO_FLAG_NOT_SELECTABLE;
                if (GetGoType() == GAMEOBJECT_TYPE_CHEST)
                    if (GetGOInfo()->chest.usegrouplootrules && !IsLootAllowedFor(target))
                        goFlags |= GO_FLAG_LOCKED | GO_FLAG_NOT_SELECTABLE;

                *data << goFlags;
            }
            else if (index == GAMEOBJECT_FIELD_STATE_WORLD_EFFECT_ID || index == GAMEOBJECT_FIELD_STATE_SPELL_VISUAL_ID)
            {
                if (GetGOInfo()->visualQuestID)
                    *data << target->GetGoVisualQuestData(this, index);
                else
                    *data << m_uint32Values[index];
            }
            else if (index == GAMEOBJECT_FIELD_DISPLAY_ID)
            {
                uint32 modelID = m_uint32Values[index];
                if (GetGoType() == GAMEOBJECT_TYPE_CHALLENGE_MODE_REWARD)
                {
                    if (sChallengeMgr->HasOploteLoot(target->GetGUID()))
                        modelID = GetGOInfo()->challengeModeReward.WhenAvailable;
                }
                else if (GetGoType() == GAMEOBJECT_TYPE_GARRISON_SHIPMENT)
                {
                    if (Garrison* g = target->GetGarrisonPtr())
                        modelID = g->GoBuildValuesUpdate(this, index, m_uint32Values[index]);
                }                    

                *data << modelID;
            }
            else
            {
                //! custom field support by g
                if (GetGoType() == GAMEOBJECT_TYPE_GARRISON_SHIPMENT)
                {   
                    if (Garrison* g = target->GetGarrisonPtr())
                    {
                        *data << g->GoBuildValuesUpdate(this, index, m_uint32Values[index]);
                        continue;   // not do in this case *data << m_uint32Values[index];
                    }
                }
                *data << m_uint32Values[index];                // other cases
            }
        }
    }
}

void GameObject::GetRespawnPosition(float &x, float &y, float &z, float* ori /* = nullptr*/) const
{
    if (m_DBTableGuid)
    {
        if (GameObjectData const* data = sObjectMgr->GetGOData(m_DBTableGuid))
        {
            x = data->posX;
            y = data->posY;
            z = data->posZ;
            if (ori)
                *ori = data->orientation;
            return;
        }
    }

    x = GetPositionX();
    y = GetPositionY();
    z = GetPositionZ();
    if (ori)
        *ori = GetOrientation();
}

float GameObject::GetInteractionDistance() const
{
    switch (GetGoType())
    {
        /// @todo find out how the client calculates the maximal usage distance to spellless working
        // gameobjects like guildbanks and mailboxes - 10.0 is a just an abitrary choosen number
        case GAMEOBJECT_TYPE_GUILD_BANK:
        case GAMEOBJECT_TYPE_MAILBOX:
            return 10.0f;
        case GAMEOBJECT_TYPE_FISHINGHOLE:
        case GAMEOBJECT_TYPE_FISHINGNODE:
            return 20.0f + CONTACT_DISTANCE; // max spell range
        default:
            return INTERACTION_DISTANCE;
    }
}

void GameObject::UpdateModelPosition(bool full)
{
    if (!m_model)
        return;

    if (GetMap()->ContainsGameObjectModel(*m_model))
    {
        if (full)
            GetMap()->RemoveGameObjectModel(*m_model);
        m_model->UpdatePosition();
        if (full)
            GetMap()->InsertGameObjectModel(*m_model);
    }
}

uint32 GameObject::CalculateAnimDuration(GOState oldState, GOState newState) const
{
    if (oldState == newState || oldState >= MAX_GO_STATE || newState >= MAX_GO_STATE)
        return 0;

    auto const& itr = sDB2Manager._transportAnimationsByEntry.find(GetEntry());
    if (itr == sDB2Manager._transportAnimationsByEntry.end())
        return 0;

    uint32 frameByState[MAX_GO_STATE] = { 0, m_goInfo->transport.Timeto2ndfloor, m_goInfo->transport.Timeto3rdfloor };
    if (oldState == GO_STATE_ACTIVE)
        return frameByState[newState];

    if (newState == GO_STATE_ACTIVE)
        return frameByState[oldState];

    return uint32(std::abs(int32(frameByState[oldState]) - int32(frameByState[newState])));
}

bool GameObject::IsPersonal() const
{
    if(GetGOInfo()->chest.chestPersonalLoot)
        return true;

    if(GetGOInfo()->IsOploteChest())
        return true;

    return false;
}

void GameObject::AddToSkillupList(ObjectGuid const& PlayerGuidLow)
{
    m_SkillupList.insert(PlayerGuidLow);
}

bool GameObject::IsInSkillupList(ObjectGuid const& playerGuid) const
{
    return m_SkillupList.count(playerGuid) > 0;
}

void GameObject::ClearSkillupList()
{
    m_SkillupList.clear();
}

void GameObject::setVisibilityCDForPlayer(ObjectGuid const& guid, uint32 sec/* = 300*/)
{
    // By default set 5 min.
    m_lastUser[guid] = GameTime::GetGameTime() + sec;
}

void GameObject::GameObjectAction()
{
    if (!m_actionActive)
        return;

    std::list<Player*> playerList;
    GetPlayerListInGrid(playerList, m_maxActionDistance);
    if (playerList.empty())
        return;

    for (const auto& itr : *m_actionVector)
    {
        for (auto player : playerList)
        {
            if (player->GetDistance2d(this) > float(itr.Distance))
                continue;

            if ((itr.SpellID || itr.WorldSafeLocID) && (itr.X != 0.0f || itr.Y != 0.0f || itr.Z != 0.0f))
                if (GetExactDist(itr.X, itr.Y, itr.Z) > float(itr.Distance))
                    continue;

            if (itr.SpellID)
                player->CastSpell(player, itr.SpellID, true);

            if (auto safelockID = itr.WorldSafeLocID)
            {
                if (auto entry = sWorldSafeLocsStore.LookupEntry(safelockID))
                    player->TeleportTo(entry->MapID, entry->Loc.X, entry->Loc.Y, entry->Loc.Z, float(entry->Loc.O * M_PI / 180.0f));
            }
            else if (itr.X != 0.0f || itr.Y != 0.0f || itr.Z != 0.0f)
                player->TeleportTo(itr.MapID, itr.X, itr.Y, itr.Z, itr.O);
        }
    }
}

void GameObject::CalculatePassengerPosition(float& x, float& y, float& z, float* /*o*/)
{
    float inx = x, iny = y, inz = z;
    x = GetPositionX() + inx * std::cos(GetOrientation()) - iny * std::sin(GetOrientation());
    y = GetPositionY() + iny * std::cos(GetOrientation()) + inx * std::sin(GetOrientation());
    z = GetPositionZ() + inz;
}

//! This method transforms supplied global coordinates into local offsets
void GameObject::CalculatePassengerOffset(float& x, float& y, float& z, float* /*o*/)
{
    z -= GetPositionZ();
    y -= GetPositionY();
    x -= GetPositionX();
    float inx = x, iny = y;
    y = (iny - inx * tan(GetOrientation())) / (cos(GetOrientation()) + std::sin(GetOrientation()) * tan(GetOrientation()));
    x = (inx + iny * tan(GetOrientation())) / (cos(GetOrientation()) + std::sin(GetOrientation()) * tan(GetOrientation()));
}

class GameObjectModelOwnerImpl : public GameObjectModelOwnerBase
{
public:
    explicit GameObjectModelOwnerImpl(GameObject const* owner) : _owner(owner) { }

    bool IsSpawned() const override { return _owner->isSpawned(); }
    uint32 GetDisplayId() const override { return _owner->GetDisplayId(); }
    uint8 GetNameSetId() const override { return _owner->GetNameSetId(); }
    bool InSamePhaseId(std::set<uint32> const& phases, bool otherUsePlayerPhasingRules) const override { return _owner->InSamePhaseId(phases, otherUsePlayerPhasingRules); }
    uint32 GetPhaseMask() const override { return _owner->GetPhaseMask(); }
    G3D::Vector3 GetPosition() const override { return G3D::Vector3(_owner->GetPositionX(), _owner->GetPositionY(), _owner->GetPositionZ()); }
    float GetOrientation() const override { return _owner->GetOrientation(); }
    float GetScale() const override { return _owner->GetObjectScale(); }
    bool IsDoor() const override  { return _owner->GetGoType() == GAMEOBJECT_TYPE_DOOR; }
    GameObject const* GetOwner() const override  { return _owner; }
    uint32 GetGUIDLow() const override  { return _owner->GetGUIDLow(); }

    void DebugVisualizeCorner(G3D::Vector3 const& corner) const override
    {
        Position pos;
        pos.Relocate(corner.x, corner.y, corner.z, 0.0f);
        _owner->SummonCreature(1, pos, TEMPSUMMON_MANUAL_DESPAWN);
    }

private:
    GameObject const* _owner;
};

GameObjectModel* GameObject::CreateModel()
{
    return GameObjectModel::Create(Trinity::make_unique<GameObjectModelOwnerImpl>(this), sWorld->GetDataPath());
}

bool GameObject::DistanceCheck()
{
    return !MaxVisible;
}

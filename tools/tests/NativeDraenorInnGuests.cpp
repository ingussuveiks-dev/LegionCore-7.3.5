#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#undef DataHeader
#include "../../src/server/scripts/Draenor/Auchindoun/auchindoun.hpp"
#undef DataHeader
#include "ConditionMgr.h"
#include "CreatureTextMgr.h"
#include "DisableMgr.h"
#include "DraenorInnGuests.h"
#include "Garrison.h"
#include "GarrisonMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LootMgr.h"
#include "LootPackets.h"
#include "QuestPackets.h"
#include "Vehicle.h"
#include "ScriptPCH.h"
#include "AreaTriggerAI.h"
#include "TaskScheduler.h"

namespace Grimrail
{
#include "../../src/server/scripts/Draenor/GrimrailDepot/grimrail_depot.hpp"
}
#undef InvisibleDisplay
#undef FriendlyFaction
#undef HostileFaction
#undef AttackableYetNotHostileFaction

namespace IronDocks
{
#include "../../src/server/scripts/Draenor/IronDocks/iron_docks.h"
}
#undef DataHeader

namespace Skyreach
{
#include "../../src/server/scripts/Draenor/Skyreach/skyreach.h"
}
#undef DataHeader

namespace Everbloom
{
#include "../../src/server/scripts/Draenor/TheEverbloom/the_everbloom.h"
}
#undef DataHeader

void AddSC_garrison_general();
void AddSC_instance_auchindoun();
void AddSC_instance_iron_docks();
void AddSC_boss_skulloc();
void AddSC_instance_skyreach();
void AddSC_boss_high_sage_viryx();
void AddSC_instance_the_everbloom();
void AddSC_boss_yalnu();
void AddSC_instance_grimrail_depot();
void AddSC_grimrail_depot();
void AddSC_boss_skylord_tovra();

struct DailyResetTimeTag
{
    using Type = time_t World::*;
    friend Type Access(DailyResetTimeTag);
};
template struct FixtureAccess<DailyResetTimeTag, &World::m_NextDailyQuestReset>;

struct InnGarrisonTag
{
    using Type = Garrison* Player::*;
    friend Type Access(InnGarrisonTag);
};
template struct FixtureAccess<InnGarrisonTag, &Player::_garrison>;

struct InnLootTableTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(InnLootTableTag);
};
template struct FixtureAccess<InnLootTableTag, &LootStore::LoadLootTable>;

struct InnPetControlTag
{
    using Type = bool Unit::*;
    friend Type Access(InnPetControlTag);
};
template struct FixtureAccess<InnPetControlTag, &Unit::m_ControlledByPlayer>;

struct InnGroupGuidTag
{
    using Type = ObjectGuid Group::*;
    friend Type Access(InnGroupGuidTag);
};
template struct FixtureAccess<InnGroupGuidTag, &Group::m_guid>;

namespace
{
constexpr uint32 Opening = 3365;
constexpr ObjectGuid::LowType BloodmaulSlaver = 256384, BloodmaulEnforcer = 256418;
constexpr ObjectGuid::LowType SecondBloodmaulSlaver = 146788846;

struct Route
{
    DraenorInn::Guest const& Guest;
    uint32 LootObject;
    ObjectGuid::LowType LootSpawn;
    ObjectGuid::LowType BossSpawn;
    uint32 Item;
    uint32 IntroReward;
    uint32 DailyReward = 119037;
};

Route const Routes[] = {
    {DraenorInn::Guests[0], 237471, 105382, 256377, 118626, 118923},
    {DraenorInn::Guests[1], 237474, 25700080, 147000088, 118643, 118924},
    {DraenorInn::Guests[2], 237469, 25990370, 255898, 118624, 118927},
    {DraenorInn::Guests[3], 237465, 25990372, 146900174, 118620, 118931},
    {DraenorInn::Guests[4], 237464, 25680018, 146900174, 118619, 119039},
    {DraenorInn::Guests[5], 237479, 25800023, 146900174, 118648, 0, 119042},
    {DraenorInn::Guests[6], 237477, 105411, 146788013, 118646, 0, 119040},
    {DraenorInn::Guests[7], 237478, 105196, 255573, 118647, 0, 119041},
    {DraenorInn::Guests[8], 237480, 105691, 256816, 118649, 0, 119043},
    {DraenorInn::Guests[9], 237481, 105290, 255898, 118650, 118922, 119036},
    {DraenorInn::Guests[10], 237482, 105379, 256377, 118651, 118936, 119036},
    {DraenorInn::Guests[11], 237483, 106388, 261083, 118652, 118921, 119036},
    {DraenorInn::Guests[12], 237484, 25700083, 147000088, 118653, 118918, 119036},
    {DraenorInn::Guests[13], 237461, 105412, 146789504, 118616, 118929},
    {DraenorInn::Guests[14], 237462, 105187, 255573, 118617, 119092},
    {DraenorInn::Guests[15], 237463, 105177, 255573, 118618, 118925},
    {DraenorInn::Guests[16], 237466, 105699, 256816, 118621, 118928},
    {DraenorInn::Guests[17], 237467, 105698, 256816, 118622, 119093},
    {DraenorInn::Guests[18], 237468, 105335, 255898, 118623, 118926},
    {DraenorInn::Guests[19], 237470, 105377, 256377, 118625, 119003},
    {DraenorInn::Guests[20], 237472, 106386, 261083, 118627, 118935},
    {DraenorInn::Guests[21], 237473, 106383, 261083, 118628, 118930},
    {DraenorInn::Guests[22], 237475, 25700081, 147000088, 118644, 118937},
    {DraenorInn::Guests[23], 0, 0, 146789504, 118534, 119083}
};
static_assert(std::size(Routes) == DraenorInn::RegularVisitorCount);

Route const MillhouseRoute{DraenorInn::Guests.back(), 237476, 105277, 255898, 118645, 118938};
constexpr std::size_t MillhouseVisit = std::size(Routes) - 1;

class Inn : public Garrison
{
public:
    Inn(Player& owner, uint32 mapId) : Garrison(&owner)
    {
        for (auto const* site : sGarrSiteLevelStore)
            if (site->MapID == mapId)
                _siteLevel[GARRISON_TYPE_GARRISON] = site;
        Require(_siteLevel[GARRISON_TYPE_GARRISON] != nullptr, "The native Draenor site was missing");
        InitializePlots(GARRISON_TYPE_GARRISON);
    }
};

class InnPlayer : public NativePlayer
{
public:
    InnPlayer(WorldSession& session, Map& map, uint32 low, Position const& start, uint8 race) :
        NativePlayer(&session, map, low, start), Estate(*this, map.GetId())
    {
        SetRace(race);
        SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
        setFactionForRace(race);
        SetLevel(100);
        InitDisplayIds();
        SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(getLevel()));
        GetMotionMaster()->Initialize();
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            SetFloatValue(field, 1.0f);
        (this->*Access(InnGarrisonTag{})) = &Estate;
        session.SetMap(&map);
    }

    ~InnPlayer()
    {
        for (auto const& guest : DraenorInn::Guests)
            DestroyItemCount(guest.LootItem, GetItemCount(guest.LootItem), true);
        DestroyItemCount(MillhouseRoute.IntroReward, GetItemCount(MillhouseRoute.IntroReward), true);
        for (Route const& route : Routes)
        {
            if (route.IntroReward)
                DestroyItemCount(route.IntroReward, GetItemCount(route.IntroReward), true);
            DestroyItemCount(route.DailyReward, GetItemCount(route.DailyReward), true);
        }
        (this->*Access(InnGarrisonTag{})) = nullptr;
        GetSession()->SetPlayer(nullptr);
    }

    void MoveTo(Map& map, Position const& destination)
    {
        if (GetMap() == &map)
        {
            map.PlayerRelocation(this, destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(), destination.GetOrientation());
            return;
        }

        CombatStop(true);
        CastStop();
        Unit::RemoveFromWorld();
        RemoveFromGrid();
        ResetMap();
        SetMap(&map);
        Relocate(destination);
        map.LoadGrid(GetPositionX(), GetPositionY());
        map.AddToGrid(static_cast<Player*>(this), Cell(Trinity::ComputeCellCoord(GetPositionX(), GetPositionY())));
        Unit::AddToWorld();
        GetSession()->SetMap(&map);
    }

    Inn Estate;
};

void ApplyDungeonPhase(InnPlayer& player)
{
    uint32 zone = 0, area = 0;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

struct DungeonVisit
{
    InnPlayer& Player;
    Map& InnMap;
    Position Anchor;
    InstanceMap& Dungeon;

    ~DungeonVisit()
    {
        if (Player.GetMap() == &Dungeon)
            Player.MoveTo(InnMap, Anchor);
        Player.UnbindInstance(Dungeon.GetId(), Dungeon.GetDifficultyID(), true);
    }
};

void PrepareInstance(InstanceMap& map)
{
    Require(sInstanceSaveMgr->AddInstanceSave(map.GetId(), map.GetInstanceId(), map.GetDifficultyID(), 0, "", 0, true, true),
        "The fixture could not create an isolated dungeon save");
    if (map.GetId() == 1182)
    {
        map.CreateInstanceData(nullptr);
        auto* instance = map.GetInstanceScript();
        Require(instance && instance->SetBossState(DataBossAzzakael, DONE), "The Auchindoun phase checkpoint failed to load");
    }
    if (map.GetId() == 1195)
    {
        map.CreateInstanceData(nullptr);
        auto* instance = map.GetInstanceScript();
        Require(instance && instance->SetBossState(IronDocks::DATA_NOKGAR, DONE) &&
            instance->SetBossState(IronDocks::DATA_G_ENFORCERS, DONE) && instance->SetBossState(IronDocks::DATA_OSHIR, DONE),
            "The Iron Docks checkpoints failed to load");
    }
    if (map.GetId() == 1209)
    {
        map.CreateInstanceData(nullptr);
        auto* instance = map.GetInstanceScript();
        Require(instance && instance->SetBossState(Skyreach::DATA_RANJIT, DONE) &&
            instance->SetBossState(Skyreach::DATA_ARAKNATH, DONE) && instance->SetBossState(Skyreach::DATA_RUKHRAN, DONE),
            "The Skyreach checkpoints failed to load");
    }
    if (map.GetId() == 1279)
    {
        map.CreateInstanceData(nullptr);
        auto* instance = map.GetInstanceScript();
        Require(instance && instance->SetBossState(Everbloom::DATA_WITHERBARK, DONE) &&
            instance->SetBossState(Everbloom::DATA_PROTECTORS, DONE) &&
            instance->SetBossState(Everbloom::DATA_ARCHMAGE_SOL, DONE), "The Everbloom checkpoints failed to load");
    }
    if (map.GetId() == 1208)
    {
        map.CreateInstanceData(nullptr);
        Require(map.GetInstanceScript(), "The Grimrail Depot instance script did not load");
    }
}

GameObject& BuildInn(InnPlayer& owner, Plot& plot, uint32 level, bool active = true)
{
    WorldPackets::Garrison::GarrisonBuildingInfo info{};
    info.GarrBuildingID = 33 + level;
    info.GarrPlotInstanceID = plot.PacketInfo.GarrPlotInstanceID;
    info.Active = active;
    plot.BuildingInfo.PacketInfo = info;
    owner.MoveTo(*owner.GetMap(), plot.PacketInfo.PlotPos);
    Require(owner.GetMap()->IsGarrison(), "The selected native site does not use a garrison map");
    GameObject* building = plot.CreateGameObject(owner.GetMap(), owner.Estate.GetFaction(), &owner.Estate);
    Require(building && owner.GetMap()->AddToMap(building), "The authentic inn model did not publish");
    return *building;
}

Creature* FindGuest(Plot const& plot, Map& map, uint32 entry)
{
    Creature* result = nullptr;
    for (auto const& guid : plot.BuildingInfo.Spawns)
        if (guid.GetEntry() == entry)
            if (Creature* actor = map.GetCreature(guid))
            {
                Require(!result, "One inn published duplicate copies of a guest");
                result = actor;
            }
    return result;
}

void SetDay(std::size_t visitor, unsigned cycles = 0)
{
    constexpr auto count = std::size(Routes);
    constexpr auto firstRotation = 20160 / count;
    (sWorld->*Access(DailyResetTimeTag{})) = time_t(count * (firstRotation + cycles) + visitor) * DAY;
}

void Refresh(InnPlayer& player)
{
    player.Estate.Update(16000);
}

void Accept(InnPlayer& player, Creature& guest, uint32 quest)
{
    player.MoveTo(*guest.GetMap(), guest.GetPosition());
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = guest.GetGUID();
    accept.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
}

void Reward(InnPlayer& player, Creature& guest, uint32 quest, uint32 expectedItem)
{
    player.MoveTo(*guest.GetMap(), guest.GetPosition());
    uint32 const before = player.GetItemCount(expectedItem);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = guest.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetItemCount(expectedItem) == before + 1, "The ordinary quest reward interaction did not grant the native item");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetItemCount(expectedItem) == before + 1, "Repeating the reward request issued a second reward");
    // Keep room for later routes after checking both reward requests.
    player.DestroyItemCount(expectedItem, 1, true);
}

Creature& ActivateTovra(InnPlayer& player, InstanceMap& dungeon)
{
    auto* instance = dungeon.GetInstanceScript();
    auto* rakun = dungeon.GetCreature(instance->GetGuidData(Grimrail::DataSkyLordTovraDragon));
    Require(rakun && rakun->GetVehicleKit(), "The placed Rakun did not load as a vehicle");
    auto* tovra = dungeon.GetCreature(instance->GetGuidData(Grimrail::DataSkyLordTovra));
    Require(tovra && tovra->GetEntry() == Grimrail::BossSkylordTovra && tovra->ToTempSummon(),
        "Rakun did not summon the authentic SkyLord Tovra passenger");
    for (unsigned tick = 0; tick < 40 && !rakun->GetVehicleKit()->GetPassenger(0); ++tick)
        tovra->Update(50);
    Require(rakun->GetVehicleKit()->GetPassenger(0) == tovra, "The authentic SkyLord Tovra passenger did not board Rakun");

    std::list<Creature*> farseers;
    player.GetCreatureListWithEntryInGrid(farseers, 82579, 80.f);
    Require(farseers.size() == 3, "The three Grom'kar Farseers at the train end did not load");
    for (Creature* farseer : farseers)
    {
        Require(farseer->IsAlive(), "The train's intro started with a dead Farseer");
        player.MoveTo(dungeon, farseer->GetPosition());
        player.DealDamage(farseer, farseer->GetHealth());
    }

    for (unsigned tick = 0; tick < 360 && tovra->GetVehicle(); ++tick)
    {
        rakun->Update(50);
        tovra->Update(50);
    }
    Require(tovra->IsAlive() && !tovra->GetVehicle() &&
        !tovra->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC), "The native Tovra intro did not reach a fight on the train");
    player.MoveTo(dungeon, tovra->GetPosition());
    return *tovra;
}

void KillBoss(InnPlayer& player, Route const& route, Map& dungeon, bool withPet)
{
    auto const* placement = sObjectMgr->GetCreatureData(route.BossSpawn);
    bool const grimrail = dungeon.GetId() == 1208;
    Require(placement && placement->id == (grimrail ? Grimrail::CreatureSkylordTovraDragon : route.Guest.Boss) &&
        placement->mapid == dungeon.GetId(), "The real dungeon boss has no placement");
    player.MoveTo(dungeon, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    ApplyDungeonPhase(player);
    std::list<Creature*> targets;
    if (grimrail)
        targets.push_back(&ActivateTovra(player, *dungeon.ToInstanceMap()));
    else
    {
        player.GetCreatureListWithEntryInGrid(targets, route.Guest.Boss, 15.0f);
        std::string const missingBoss = "Boss " + std::to_string(route.Guest.Boss) + " did not publish in the actual dungeon mode and player phase";
        Require(targets.size() == 1, missingBoss.c_str());
    }
    Creature& boss = *targets.front();
    Require(boss.IsAlive() && player.InSamePhase(&boss), "The placed dungeon boss is dead or outside the player's native phase");
    if (dungeon.GetId() == 1195)
    {
        auto* instance = dungeon.ToInstanceMap()->GetInstanceScript();
        for (uint32 entry : {IronDocks::NPC_KORAMAR, IronDocks::NPC_ZOGGOSH})
        {
            std::list<Creature*> crew;
            player.GetCreatureListWithEntryInGrid(crew, entry, 35.0f);
            Require(crew.size() == 1 && crew.front()->IsAlive(), "The real Skulloc crew member failed to publish");
            player.DealDamage(crew.front(), crew.front()->GetHealth());
            Require(!crew.front()->IsAlive(), "The real Skulloc crew member did not die");
        }
        Require(instance->GetBossState(IronDocks::DATA_SKULLOC) != DONE &&
            (!route.Guest.IntroQuest || !player.GetQuestObjectiveData(route.Guest.IntroQuest, IronDocks::NPC_SKULLOC)) &&
            (!route.Guest.DailyQuest || !player.GetQuestObjectiveData(route.Guest.DailyQuest, IronDocks::NPC_SKULLOC)),
            "Defeating the crew alone completed Skulloc");
    }
    if (withPet)
    {
        DungeonPet pet(player, dungeon);
        pet.*Access(InnPetControlTag{}) = true;
        pet.SetPhaseId(boss.GetPhases(), false);
        pet.DealDamage(&boss, boss.GetHealth());
    }
    else
        player.DealDamage(&boss, boss.GetHealth());
    for (unsigned tick = 0; tick < 5; ++tick)
        player.Unit::Update(50);
    Require(!boss.IsAlive(), "The real player or pet blow did not kill the boss");
    if (dungeon.GetId() == 1195)
        Require(dungeon.ToInstanceMap()->GetInstanceScript()->GetBossState(IronDocks::DATA_SKULLOC) == DONE,
            "The real Iron Docks encounter did not finish after Skulloc and his crew died");
    if (dungeon.GetId() == 1209)
        Require(dungeon.ToInstanceMap()->GetInstanceScript()->GetBossState(Skyreach::DATA_VIRYX) == DONE,
            "The real Skyreach encounter did not finish after Viryx died");
    if (dungeon.GetId() == 1279)
        Require(dungeon.ToInstanceMap()->GetInstanceScript()->GetBossState(Everbloom::DATA_YALNU) == DONE,
            "The real Everbloom encounter did not finish after Yalnu died");
}

GameObject& MoveToQuestObject(InnPlayer& player, Route const& route, Map& dungeon)
{
    auto const* placement = sObjectMgr->GetGOData(route.LootSpawn);
    Require(placement && placement->id == route.LootObject && placement->mapid == dungeon.GetId(), "The original quest source was missing");
    player.MoveTo(dungeon, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    ApplyDungeonPhase(player);
    std::list<GameObject*> sources;
    player.GetGameObjectListWithEntryInGrid(sources, route.LootObject, 12.f);
    Require(sources.size() == 1 && sources.front()->IsPersonal(), "The real chest did not publish with personal loot");
    GameObject& source = *sources.front();
    Require(player.InSamePhase(&source), "The original quest container is outside the player's native phase");
    if (route.Guest.Entry == DraenorInn::Johnny || route.Guest.Entry == DraenorInn::Lunk ||
        route.Guest.Entry == DraenorInn::Budd || route.Guest.Entry == DraenorInn::Taoshi ||
        route.Guest.Entry == DraenorInn::Oralius || route.Guest.Entry == DraenorInn::Impsy ||
        route.Guest.Entry == DraenorInn::Mylune || route.Guest.Entry == DraenorInn::Millhouse || route.Guest.InnX || route.Guest.InnY)
    {
        float const floor = dungeon.GetHeight(placement->posX, placement->posY, placement->posZ + 0.5f, true, 12.f);
        Require(std::abs(placement->posZ - floor) < 6.f, "The original quest container has no nearby standing surface");
        player.MoveTo(dungeon, {placement->posX, placement->posY, floor, placement->orientation});
    }
    if (route.Guest.Entry == DraenorInn::Maximillian || route.Guest.Entry == DraenorInn::Leonid)
    {
        float const floor = dungeon.GetHeight(source.GetPositionX(), source.GetPositionY(), source.GetPositionZ() + 1.f, true, 4.f);
        Require(std::abs(floor - source.GetPositionZ()) < 1.f, "The quest container is off the dungeon floor");
    }
    return source;
}

void LootOgreHead(InnPlayer& player, Route const& route, Map& dungeon, ObjectGuid::LowType spawn, bool expected)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == dungeon.GetId(), "The real Giant Ogre Head source has no placement");
    player.MoveTo(dungeon, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    std::list<Creature*> targets;
    player.GetCreatureListWithEntryInGrid(targets, placement->id, 12.0f);
    auto const found = std::find_if(targets.begin(), targets.end(), [spawn](Creature const* actor)
    {
        return actor->GetDBTableGUIDLow() == spawn;
    });
    std::string const missing = "Bloodmaul spawn " + std::to_string(spawn) + " did not publish in difficulty " +
        std::to_string(dungeon.GetDifficultyID());
    Require(found != targets.end(), missing.c_str());
    Creature* ogre = *found;
    Require(ogre->IsAlive() && player.CanContact() && !dungeon.GetPlayers().isEmpty(),
        "Expected a living ogre and a player admitted to native map loot");
    uint32 const before = player.GetItemCount(route.Item);
    player.DealDamage(ogre, ogre->GetHealth());
    Require(!ogre->IsAlive() && ogre->GetLootRecipient() == &player, "The native ogre kill did not establish its loot recipient");
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = ogre->GetGUID();
    player.GetSession()->HandleLootUnit(open);
    std::size_t visibleItems = 0;
    for (Loot* loot : {&ogre->loot, player.GetPersonalLoot(ogre->GetGUID())})
    {
        if (!loot || !loot->isOpen)
            continue;
        WorldPackets::Loot::LootResponse response;
        loot->BuildLootResponse(response, &player, loot->personal ? ALL_PERMISSION : OWNER_PERMISSION);
        visibleItems += response.Items.size();
        for (auto const& item : response.Items)
            if (item.Loot.ItemID == route.Item)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({loot->GetGUID(), item.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
            }
    }
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = ogre->GetGUID();
    player.GetSession()->HandleLootRelease(release);
    std::string const mismatch = "Giant Ogre Head loot mismatch for spawn " + std::to_string(spawn) + " in difficulty " +
        std::to_string(dungeon.GetDifficultyID()) + " expected " + std::to_string(expected) + " received " +
        std::to_string(int(player.GetItemCount(route.Item)) - int(before)) + " across " + std::to_string(visibleItems) +
        " visible items, quest states " + std::to_string(player.GetQuestStatus(route.Guest.IntroQuest)) + "/" +
        std::to_string(player.GetQuestStatus(route.Guest.DailyQuest));
    Require(player.GetItemCount(route.Item) == before + expected, mismatch.c_str());
}

void LootQuestObject(InnPlayer& player, Route const& route, Map& dungeon)
{
    if (!route.LootObject)
    {
        LootOgreHead(player, route, dungeon,
            dungeon.GetDifficultyID() == DIFFICULTY_MYTHIC_DUNGEON ? BloodmaulEnforcer : BloodmaulSlaver, true);
        return;
    }
    GameObject& source = MoveToQuestObject(player, route, dungeon);
    Require(player.CastSpell(&source, Opening, false) == SPELL_CAST_OK, "The native opening spell did not start");
    for (unsigned tick = 0; tick < 40 && player.GetLootGUID() != source.GetGUID(); ++tick)
        player.Unit::Update(100);
    auto* loot = player.GetPersonalLoot(source.GetGUID());
    Require(player.GetLootGUID() == source.GetGUID() && loot && loot->GetLootOwner() == &player, "The ordinary opening path gave no player-owned loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == route.Item, "The chest gave a wrong item or unusable loot");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.HasItemCount(route.Item, 1, false), "The ordinary loot packet failed to store the quest item");
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(release);
    Require(!player.IsPlayerLootCooldown(route.LootObject, TYPE_GO, dungeon.GetDifficultyID()),
        "A per-entry cooldown blocked another legitimate quest use of the container");
}

void CheckLayout(uint32 mapId, uint32 plotId, uint8 race, bool baseline)
{
    constexpr uint32 ownerId = 2456090;
    MapInstanced parent(mapId, 300);
    InstanceMap map(mapId, 300, ownerId, DIFFICULTY_NORMAL, &parent);
    auto const* plotAnchor = sGarrisonMgr.GetPlotGameObject(mapId, plotId);
    Require(plotAnchor, "The authentic medium plot has no model anchor");
    WorldSession session(0, "Draenor inn layout", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    InnPlayer player(session, map, ownerId, {plotAnchor->Position.X, plotAnchor->Position.Y, plotAnchor->Position.Z, 0.f}, race);
    auto* plot = player.Estate.GetPlot(plotId);
    Require(plot, "The actual garrison manager did not initialize a medium plot");
    for (uint32 level : {1u, 2u, 3u})
    {
        SetDay(0);
        auto& building = BuildInn(player, *plot, level);
        Refresh(player);
        auto* first = FindGuest(*plot, map, Routes[0].Guest.Entry);
        if (baseline)
        {
            Require(!first, "The original inn unexpectedly published a guest");
            std::cout << "EXPECTED COUNTERFACTUAL original inn lacked a visitor on " << mapId << '/' << plotId << '\n';
            return;
        }
        Require(first && building.GetExactDist(first) < 10.f && first->IsInPersonnalVisibilityList(player.GetGUID()),
            "The first daily guest was missing from an actual inn model");
        auto const firstGuid = first->GetGUID();
        Refresh(player);
        Require(FindGuest(*plot, map, Routes[0].Guest.Entry)->GetGUID() == firstGuid, "Repeating the same-day update replaced the visitor");
        auto previous = firstGuid;
        for (std::size_t visitor = 1; visitor < std::size(Routes); ++visitor)
        {
            SetDay(visitor);
            Refresh(player);
            map.RemoveAllObjectsInRemoveList();
            auto* next = FindGuest(*plot, map, Routes[visitor].Guest.Entry);
            Require(!map.GetCreature(previous) && next && building.GetExactDist(next) < 10.f &&
                next->IsInPersonnalVisibilityList(player.GetGUID()), "The reset did not publish the next guest on the inn model");
            previous = next->GetGUID();
        }
        auto* millhouse = FindGuest(*plot, map, DraenorInn::Millhouse);
        Require(bool(millhouse) == (level >= 2), "Only an active level 2 or 3 inn should publish Millhouse");
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(37179), false) == (level >= 2),
            "Millhouse quest admission did not match the inn level");
        if (millhouse)
        {
            float const localHeight = millhouse->GetPositionZ() - building.GetPositionZ();
            float const floor = building.m_model->getHeight(millhouse->GetPositionX(), millhouse->GetPositionY(),
                millhouse->GetPositionZ() + 0.25f, 1.5f, building.GetPhases(), false);
            Require(millhouse->IsInPersonnalVisibilityList(player.GetGUID()) && std::abs(floor - millhouse->GetPositionZ()) < 0.1f &&
                (race == RACE_ORC ? localHeight > 9.f && localHeight < 10.f : localHeight > 6.f && localHeight < 7.f),
                "Millhouse was not published on the actual upper floor for the owner");
        }
        plot->DeleteGameObject(&map);
        map.RemoveAllObjectsInRemoveList();
    }
    std::cout << "PASS native inn geometry, personal placement and every reset window on " << mapId << '/' << plotId << " for three inn levels\n";
}

void CheckRoutes(uint8 race, uint32 mapId, bool mythic)
{
    constexpr uint32 ownerId = 2456091, outsiderId = 2456092;
    MapInstanced estateParent(mapId, 300);
    InstanceMap estate(mapId, 300, ownerId, DIFFICULTY_NORMAL, &estateParent);
    auto const* plotAnchor = sGarrisonMgr.GetPlotGameObject(mapId, 22);
    Position const anchor{plotAnchor->Position.X, plotAnchor->Position.Y, plotAnchor->Position.Z, 0.f};
    WorldSession ownerSession(0, "Draenor inn owner", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession otherSession(0, "Draenor inn visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    InnPlayer owner(ownerSession, estate, ownerId, anchor, race);
    InnPlayer outsider(otherSession, estate, outsiderId, anchor, race);
    Plot& inn = *owner.Estate.GetPlot(22);
    BuildInn(owner, inn, 2, false);
    SetDay(0);
    Refresh(owner);
    Require(!FindGuest(inn, estate, Routes[0].Guest.Entry), "An unfinished building offered a visitor");
    inn.DeleteGameObject(&estate);
    estate.RemoveAllObjectsInRemoveList();
    BuildInn(owner, inn, 2);

    for (std::size_t index = 0; index < std::size(Routes); ++index)
    {
        auto const& route = Routes[index];
        bool const admitsNormal = route.Guest.LootModes & DraenorInn::NormalLoot;
        bool const admitsHeroic = route.Guest.LootModes & DraenorInn::HeroicLoot;
        bool const admitsMythic = route.Guest.LootModes & DraenorInn::MythicLoot;
        for (bool daily : {false, true})
        {
            auto const quest = daily ? route.Guest.DailyQuest : route.Guest.IntroQuest;
            if (!quest)
                continue;

            std::cout << "CHECK quest " << quest << " race " << unsigned(race) << std::endl;
            SetDay(index);
            owner.SetPhaseId({}, false);
            Refresh(owner);
            auto* giver = FindGuest(inn, estate, route.Guest.Entry);
            Require(giver, "The selected visitor has no actor on the rotation day");
            Accept(outsider, *giver, quest);
            Require(outsider.GetQuestStatus(quest) == QUEST_STATUS_NONE, "A visitor accepted the owner's personal quest");
            if (!daily)
            {
                Accept(owner, *giver, route.Guest.DailyQuest);
                Require(owner.GetQuestStatus(route.Guest.DailyQuest) == QUEST_STATUS_NONE, "The daily preceded the one-time quest reward");
            }
            Accept(owner, *giver, quest);
            Require(owner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The real eligible visitor refused the quest");

            if ((!daily || admitsNormal) && !(admitsNormal && admitsHeroic && admitsMythic))
            {
                MapInstanced excludedParent(route.Guest.Dungeon, 300);
                Difficulty const excludedDifficulty = !admitsNormal ? DIFFICULTY_NORMAL :
                    admitsHeroic ? DIFFICULTY_MYTHIC_DUNGEON : DIFFICULTY_HEROIC;
                InstanceMap excluded(route.Guest.Dungeon, 300, 9905000 + index,
                    excludedDifficulty, &excludedParent);
                PrepareInstance(excluded);
                DungeonVisit visit{owner, estate, anchor, excluded};
                if (route.LootObject)
                {
                    auto const* placement = sObjectMgr->GetGOData(route.LootSpawn);
                    Require(placement, "The inn quest chest has no placement");
                    owner.MoveTo(excluded, {placement->posX, placement->posY, placement->posZ, placement->orientation});
                    std::list<GameObject*> forbidden;
                    owner.GetGameObjectListWithEntryInGrid(forbidden, route.LootObject, 12.0f);
                    Require(forbidden.empty(), "The inn quest chest appeared in the excluded difficulty");
                }
                else
                    LootOgreHead(owner, route, excluded, BloodmaulEnforcer, false);
                Require(!DraenorInn::IsDungeonDifficultyAllowed(owner, route.Guest), "An excluded difficulty was allowed for the inn quest");
                if (excludedDifficulty != DIFFICULTY_MYTHIC_DUNGEON || (admitsNormal && route.Guest.IntroQuest))
                    KillBoss(owner, route, excluded, false);
                Require(!owner.GetQuestObjectiveData(quest, route.Guest.Boss), "An excluded difficulty credited an inn quest");
                owner.MoveTo(estate, anchor);
            }

            MapInstanced parent(route.Guest.Dungeon, 300);
            Difficulty const preferred = admitsNormal && (!daily || !admitsHeroic || !route.Guest.IntroQuest) ?
                DIFFICULTY_NORMAL : DIFFICULTY_HEROIC;
            Difficulty const difficulty = !mythic ? preferred :
                admitsMythic ? DIFFICULTY_MYTHIC_DUNGEON : admitsHeroic ? DIFFICULTY_HEROIC : DIFFICULTY_NORMAL;
            InstanceMap dungeon(route.Guest.Dungeon, 300, 9905100 + 2 * (std::size(Routes) * mythic + index) + daily, difficulty, &parent);
            PrepareInstance(dungeon);
            DungeonVisit visit{owner, estate, anchor, dungeon};
            if (route.LootObject && (!daily || admitsNormal))
            {
                DungeonVisit otherVisit{outsider, estate, anchor, dungeon};
                GameObject& chest = MoveToQuestObject(outsider, route, dungeon);
                outsider.CastSpell(&chest, Opening, false);
                for (unsigned tick = 0; tick < 40; ++tick)
                    outsider.Unit::Update(100);
                Require(!outsider.GetLootGUID() && !outsider.HasItemCount(route.Item, 1, false),
                    "A character without the inn quest could loot its dungeon container");
            }
            if (!route.LootObject && difficulty == DIFFICULTY_HEROIC)
            {
                DungeonVisit otherVisit{outsider, estate, anchor, dungeon};
                LootOgreHead(outsider, route, dungeon, BloodmaulEnforcer, false);
            }
            if (mythic)
            {
                KillBoss(owner, route, dungeon, daily);
                Require(owner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
                    "The boss completed the quest without its item");
            }
            Route lootRoute = route;
            if (mythic && route.Guest.LootSpawns[1] && route.Guest.Entry != DraenorInn::Guests[1].Entry)
                lootRoute.LootSpawn = route.Guest.LootSpawns[1];
            LootQuestObject(owner, lootRoute, dungeon);
            if (!mythic)
                Require(owner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE,
                    "Looting the native object completed the quest before the boss");
            if (!mythic && (admitsNormal || (!daily && (index == 0 || route.Guest.Entry == DraenorInn::Maximillian ||
                route.Guest.Entry == DraenorInn::Leonid || route.Guest.Entry == DraenorInn::Lilian ||
                route.Guest.InnX || route.Guest.InnY))))
            {
                WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
                abandon.Entry = owner.FindQuestSlot(quest);
                owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
                Require(owner.GetQuestStatus(quest) == QUEST_STATUS_NONE && !owner.HasItemCount(route.Item, 1, false),
                    "Abandoning the inn quest retained the source item");
                owner.SetPhaseId({}, false);
                Accept(owner, *giver, quest);
                Require(owner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The visitor refused a legitimate reacceptance");
                if (route.LootObject)
                    LootQuestObject(owner, route, dungeon);
                else
                    LootOgreHead(owner, route, dungeon, SecondBloodmaulSlaver, true);
            }
            if (!mythic)
                KillBoss(owner, route, dungeon, daily && route.Guest.Entry != DraenorInn::Budd && route.Guest.Entry != DraenorInn::Taoshi);
            Require(owner.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && owner.GetQuestObjectiveData(quest, route.Guest.Boss) == 1,
                "The actual boss death did not complete the two objectives exactly once");

            std::size_t const next = (index + 1) % std::size(Routes);
            SetDay(next);
            owner.MoveTo(estate, anchor);
            owner.SetPhaseId({}, false);
            Refresh(owner);
            auto* receiver = FindGuest(inn, estate, route.Guest.Entry);
            auto* nextGuest = FindGuest(inn, estate, Routes[next].Guest.Entry);
            auto offer = sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_QUEST_ACCEPT, quest);
            Require(receiver && nextGuest && receiver->GetExactDist(nextGuest) > 1.f &&
                !offer.empty() && !sConditionMgr->IsObjectMeetToConditions(&owner, offer),
                "A previous day's receiver could not coexist with today's offer or still issues new offers");
            Reward(owner, *receiver, quest, daily ? route.DailyReward : route.IntroReward);
            Require(!owner.HasItemCount(route.Item, 1, false), "The quest reward did not consume its item");
            Refresh(owner);
            estate.RemoveAllObjectsInRemoveList();
            Require(!FindGuest(inn, estate, route.Guest.Entry), "An off-rotation receiver survived its last turn-in");
            if (daily)
            {
                SetDay(index);
                Require(!owner.CanTakeQuest(sQuestDataStore->GetQuestTemplate(quest), false), "The daily was eligible twice before reset");
                owner.DailyReset();
                SetDay(index, 1);
                Require(owner.CanTakeQuest(sQuestDataStore->GetQuestTemplate(quest), false), "The daily did not become eligible after reset");
            }
            std::cout << "PASS quest " << quest << " through ordinary reward, race " << unsigned(race) <<
                ", difficulty " << uint32(difficulty) << '\n';
        }
    }
}

void CheckMillhouseReward(uint8 race, uint32 mapId, bool mythic)
{
    constexpr uint32 ownerId = 2456096, outsiderId = 2456097, quest = 37179, followerId = 455;
    auto const& route = MillhouseRoute;
    MapInstanced estateParent(mapId, 300);
    InstanceMap estate(mapId, 300, ownerId, DIFFICULTY_NORMAL, &estateParent);
    auto const* placement = sGarrisonMgr.GetPlotGameObject(mapId, 22);
    Position const anchor{placement->Position.X, placement->Position.Y, placement->Position.Z, 0.f};
    WorldSession ownerSession(0, "Millhouse owner", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession outsiderSession(0, "Millhouse guest", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    InnPlayer owner(ownerSession, estate, ownerId, anchor, race);
    InnPlayer outsider(outsiderSession, estate, outsiderId, anchor, race);
    auto& inn = *owner.Estate.GetPlot(22);
    auto const* questInfo = sQuestDataStore->GetQuestTemplate(quest);
    Require(questInfo, "The native Millhouse quest is missing");
    auto const* spell = sSpellMgr->GetSpellInfo(questInfo->RewardSpell);
    Require(!questInfo->IsDaily() && spell && spell->HasEffect(SPELL_EFFECT_ADD_GARRISON_FOLLOWER),
        "Expected a one-time quest and the native follower reward spell");

    SetDay(MillhouseVisit);
    BuildInn(owner, inn, 2, false);
    Refresh(owner);
    Require(!owner.CanTakeQuest(questInfo, false) && !FindGuest(inn, estate, DraenorInn::Millhouse),
        "The unfinished level 2 inn admitted Millhouse");
    inn.DeleteGameObject(&estate);
    estate.RemoveAllObjectsInRemoveList();
    BuildInn(owner, inn, mythic ? 3 : 2);
    Refresh(owner);
    auto* giver = FindGuest(inn, estate, DraenorInn::Millhouse);
    Require(giver && !giver->IsInPersonnalVisibilityList(outsider.GetGUID()), "The upstairs visitor was missing or visible to an outsider");
    Accept(outsider, *giver, quest);
    Require(outsider.GetQuestStatus(quest) == QUEST_STATUS_NONE, "A visitor accepted the owner's Millhouse quest");
    Accept(owner, *giver, quest);
    Require(owner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Millhouse refused a first-time offer at the active inn");

    MapInstanced parent(route.Guest.Dungeon, 300);
    if (!mythic)
    {
        InstanceMap normal(route.Guest.Dungeon, 300, 9905492, DIFFICULTY_NORMAL, &parent);
        PrepareInstance(normal);
        DungeonVisit normalVisit{owner, estate, anchor, normal};
        auto const* star = sObjectMgr->GetGOData(route.LootSpawn);
        owner.MoveTo(normal, {star->posX, star->posY, star->posZ, star->orientation});
        std::list<GameObject*> forbidden;
        owner.GetGameObjectListWithEntryInGrid(forbidden, route.LootObject, 12.f);
        KillBoss(owner, route, normal, false);
        Require(forbidden.empty() && !owner.GetQuestObjectiveData(quest, route.Guest.Boss), "Normal mode supplied a Heroic inn objective");
    }
    InstanceMap dungeon(route.Guest.Dungeon, 300, 9905490 + mythic, mythic ? DIFFICULTY_MYTHIC_DUNGEON : DIFFICULTY_HEROIC, &parent);
    PrepareInstance(dungeon);
    DungeonVisit visit{owner, estate, anchor, dungeon};
    {
        DungeonVisit otherVisit{outsider, estate, anchor, dungeon};
        GameObject& star = MoveToQuestObject(outsider, route, dungeon);
        outsider.CastSpell(&star, Opening, false);
        for (uint32 step = 0; step < 20; ++step)
            outsider.Unit::Update(100);
        Require(!outsider.GetLootGUID() && !outsider.HasItemCount(route.Item, 1), "An outsider opened Millhouse's quest source");
    }
    if (mythic)
    {
        KillBoss(owner, route, dungeon, true);
        Require(owner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "Zaela completed Millhouse's quest before the star");
    }
    LootQuestObject(owner, route, dungeon);
    if (!mythic)
    {
        Require(owner.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The star completed Millhouse's quest before Zaela");
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = owner.FindQuestSlot(quest);
        owner.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(owner.GetQuestStatus(quest) == QUEST_STATUS_NONE && !owner.HasItemCount(route.Item, 1),
            "Abandoning Millhouse's quest left the star behind");
        Accept(owner, *giver, quest);
        LootQuestObject(owner, route, dungeon);
        KillBoss(owner, route, dungeon, false);
    }
    Require(owner.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE && owner.GetQuestObjectiveData(quest, route.Guest.Boss) == 1,
        "The star and actual Zaela death failed to complete Millhouse's quest");

    SetDay(0);
    owner.MoveTo(estate, anchor);
    Refresh(owner);
    auto* receiver = FindGuest(inn, estate, DraenorInn::Millhouse);
    Require(receiver && !owner.Estate.GetFollowerByID(followerId), "An off-day turn-in actor was missing or the follower was already granted");
    Reward(owner, *receiver, quest, route.IntroReward);
    auto const& followers = owner.Estate.GetFollowers(GARRISON_TYPE_GARRISON);
    Require(owner.GetQuestRewardStatus(quest) && !owner.HasItemCount(route.Item, 1) &&
        std::count_if(followers.begin(), followers.end(), [followerId](auto const& follower)
        {
            return follower.second.PacketInfo.GarrFollowerID == followerId;
        }) == 1, "The native reward did not consume the star and recruit exactly one Millhouse follower");
    Refresh(owner);
    estate.RemoveAllObjectsInRemoveList();
    Require(!FindGuest(inn, estate, DraenorInn::Millhouse), "The completed turn-in left an off-day Millhouse behind");
    owner.DailyReset();
    SetDay(MillhouseVisit, 1);
    Refresh(owner);
    Require(FindGuest(inn, estate, DraenorInn::Millhouse) && !owner.CanTakeQuest(questInfo, false),
        "The next visit reopened the one-time follower quest");
    std::cout << "PASS quest 37179: ordinary item and follower reward, race " << unsigned(race) << '\n';
}

void CheckSharedDungeon(std::size_t visitor, Route const& route)
{
    constexpr uint32 mapId = 1153, leaderId = 2456093, memberId = 2456094;
    MapInstanced estateParent(mapId, 300);
    InstanceMap leaderEstate(mapId, 300, leaderId, DIFFICULTY_NORMAL, &estateParent);
    InstanceMap memberEstate(mapId, 300, memberId, DIFFICULTY_NORMAL, &estateParent);
    auto const* plotAnchor = sGarrisonMgr.GetPlotGameObject(mapId, 22);
    Position const anchor{plotAnchor->Position.X, plotAnchor->Position.Y, plotAnchor->Position.Z, 0.f};
    WorldSession leaderSession(0, "Inn dungeon leader", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession memberSession(0, "Inn dungeon member", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    InnPlayer leader(leaderSession, leaderEstate, leaderId, anchor, RACE_ORC);
    InnPlayer member(memberSession, memberEstate, memberId, anchor, RACE_ORC);
    auto const quest = route.Guest.IntroQuest ? route.Guest.IntroQuest : route.Guest.DailyQuest;
    SetDay(visitor);
    for (auto* player : {&leader, &member})
    {
        Plot& plot = *player->Estate.GetPlot(22);
        BuildInn(*player, plot, route.Guest.Entry == DraenorInn::Millhouse ? 2 : 1);
        Refresh(*player);
        auto* guest = FindGuest(plot, *player->GetMap(), route.Guest.Entry);
        Require(guest, "The independent garrison did not publish its own visitor");
        Accept(*player, *guest, quest);
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The party member had no valid quest");
    }

    MapInstanced parent(route.Guest.Dungeon, 300);
    InstanceMap dungeon(route.Guest.Dungeon, 300, 9905400 + route.Guest.Entry,
        route.Guest.LootModes & DraenorInn::NormalLoot ? DIFFICULTY_NORMAL : DIFFICULTY_HEROIC, &parent);
    PrepareInstance(dungeon);
    DungeonVisit leaderVisit{leader, leaderEstate, anchor, dungeon};
    DungeonVisit memberVisit{member, memberEstate, anchor, dungeon};
    LootQuestObject(leader, route, dungeon);
    if (route.LootObject)
        LootQuestObject(member, route, dungeon);
    else
        LootOgreHead(member, route, dungeon, BloodmaulEnforcer, true);
    Require(leader.HasItemCount(route.Item, 1) && member.HasItemCount(route.Item, 1),
        "The first eligible member consumed the second member's real loot");

    Group group;
    group.*Access(InnGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(2456095, 0);
    for (auto* player : {&leader, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = player->GetGUID();
        slot.Class = player->getClass();
        const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
        player->SetGroup(&group, 0);
    }
    sGroupMgr->AddGroup(&group);
    try
    {
        auto const* boss = sObjectMgr->GetCreatureData(route.BossSpawn);
        member.MoveTo(dungeon, {boss->posX, boss->posY, boss->posZ, boss->orientation});
        ApplyDungeonPhase(member);
        KillBoss(leader, route, dungeon, true);
        member.Unit::Update(100);
    }
    catch (...)
    {
        leader.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&group);
        throw;
    }
    leader.SetGroup(nullptr);
    member.SetGroup(nullptr);
    sGroupMgr->RemoveGroup(&group);
    Require(leader.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
        member.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The native group death did not progress both eligible players");
    std::cout << "PASS quest " << quest << ": two independent inns, two personal items from "
        << (route.LootObject ? "one container" : "two ogres") << " and pet kill credit to both eligible party members\n";
}

void PrepareInputs()
{
    DisableMgr::LoadDisables();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_garrison_general();
    AddSC_instance_auchindoun();
    AddSC_instance_iron_docks();
    AddSC_boss_skulloc();
    AddSC_instance_skyreach();
    AddSC_boss_high_sage_viryx();
    AddSC_instance_the_everbloom();
    AddSC_boss_yalnu();
    AddSC_instance_grimrail_depot();
    AddSC_grimrail_depot();
    AddSC_boss_skylord_tovra();
    sScriptMgr->SwapScriptContext(true);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=19 AND SourceEntry IN(37142,37145,37146,37147,37148,37149,37150,37151,37152,37153,37154,37155,37156,37157,37158,37159,37160,37161,37162,37163,37164,37165,37166,37167,37179,37209,37227,37228,37229,37230,37231,37232,37233,37234,37235,37236,37237,37238,37239,37240,37241,37242,37243,37244,37245,42517)) OR "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=6932 AND SourceEntry=1)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=6932");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(255508,255573,255598,255898,256377,256384,256418,256536,256816,261083,146788846,146788013,146789504,146900174,147000088,147000099,147000123,147000124)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(105177,105187,105196,105277,105290,105335,105377,105379,105382,105411,105412,105691,105698,105699,106383,106386,106388,25680018,25700080,25700081,25700082,25700083,25700084,25800023,25990370,25990372)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37142,37145,37146,37147,37148,37149,37150,37151,37152,37153,37154,37155,37156,37157,37158,37159,37160,37161,37162,37163,37164,37165,37166,37167,37179,37209,37227,37228,37229,37230,37231,37232,37233,37234,37235,37236,37237,37238,37239,37240,37241,37242,37243,37244,37245)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(37142,37145,37146,37147,37148,37149,37150,37151,37152,37153,37154,37155,37156,37157,37158,37159,37160,37161,37162,37163,37164,37165,37166,37167,37179,37209,37227,37228,37229,37230,37231,37232,37233,37234,37235,37236,37237,37238,37239,37240,37241,37242,37243,37244,37245)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry BETWEEN 56753 AND 56776");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(74790,75191,76266,77120,76407,77734,80005,82579,83612,83613,83616,83846,84978)");
    WorldDatabase.DirectExecute("UPDATE creature_loot_template SET Chance=100 WHERE Item=118534");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters AS SELECT * FROM legion_world.instance_encounters WHERE creditEntry IN(74790,76266,77120,76407,77734,80005,83612,83846)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(76266,80005)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=80004");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=80004");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    auto const isolated = CharacterDatabase.Query("SELECT DATABASE()");
    Require(isolated && isolated->Fetch()[0].GetString() == "fixture_char", "Expected the isolated character database");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadInstanceEncounters();
    sCreatureTextMgr->LoadCreatureTexts();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    (LootTemplates_Gameobject.*Access(InnLootTableTag{}))();
    (LootTemplates_Creature.*Access(InnLootTableTag{}))();
    sGarrisonMgr.Initialize();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400000);
    std::unordered_map<uint32, std::vector<uint32>> maps{{1153,{}},{1159,{}},{1330,{}},{1331,{}},{1175,{}},{1176,{}},{1182,{}},{1195,{}},{1208,{}},{1209,{}},{1279,{}},{1358,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        PrepareInputs();
        bool const baseline = std::getenv("DRAENOR_INN_BASELINE") != nullptr;
        for (auto const [race, map, plot] : {std::tuple{RACE_HUMAN, 1159u, 22u}, {RACE_HUMAN, 1159u, 25u}, {RACE_HUMAN, 1331u, 22u},
            {RACE_ORC, 1153u, 22u}, {RACE_ORC, 1153u, 25u}, {RACE_ORC, 1330u, 22u}})
            CheckLayout(map, plot, race, baseline);
        if (!baseline)
        {
            CheckRoutes(RACE_HUMAN, 1159, false);
            CheckRoutes(RACE_ORC, 1153, true);
            CheckMillhouseReward(RACE_HUMAN, 1159, false);
            CheckMillhouseReward(RACE_ORC, 1153, true);
            for (std::size_t visitor = 1; visitor < std::size(Routes); ++visitor)
                CheckSharedDungeon(visitor, Routes[visitor]);
            CheckSharedDungeon(MillhouseVisit, MillhouseRoute);
        }
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}

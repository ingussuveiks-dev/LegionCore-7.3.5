#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "DisableMgr.h"
#include "LootPackets.h"
#include "MoveSpline.h"
#include "ScriptsData.h"
#include "SpellPackets.h"

void AddSC_stormheim_slippery_stormrays();

struct StormraysLootTag
{
    using Type = uint32 (LootStore::*)();
    friend Type Access(StormraysLootTag);
};
template struct FixtureAccess<StormraysLootTag, &LootStore::LoadLootTable>;

namespace
{
constexpr uint32 MapId = 1220, Zone = 7541, Area = 7847, QuestId = QUEST_SLIPPERY_STORMRAYS;
constexpr uint32 BaitPile = 247875, School = 104321, Fish = 104322, BaitAura = 226650, BaitCast = 206396;
constexpr uint32 BaitSpawn = 25301200, SchoolSpawn = 25301200;

struct FishingPlayer : DungeonPlayer
{
    using DungeonPlayer::DungeonPlayer;

    ~FishingPlayer()
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < GetInventoryEndSlot(); ++slot)
            if (GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
    }
};

void LoadStormrays(bool baseline)
{
    auto characterDb = CharacterDatabase.Query("SELECT DATABASE()");
    Require(characterDb && characterDb->Fetch()[0].GetString() == "fixture_char", "Use the private fixture character database");
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE id=104321 AND map=1220");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=247875 AND map=1220");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=247875");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE world_quest_update AS SELECT * FROM legion_world.world_quest_update WHERE QuestID=41278");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=7541 AND entry=1702");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=7541 AND SourceEntry=1702");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=206396");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    DisableMgr::LoadDisables();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadWorldQuestTemplates();
    if (baseline)
        return;

    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    (LootTemplates_Gameobject.*Access(StormraysLootTag{}))();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_stormheim_slippery_stormrays();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, SchoolSpawn + 128);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, BaitSpawn + 8);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void MovePlayer(Player& player, Position const& position)
{
    player.GetMap()->PlayerRelocation(&player, position.GetPositionX(), position.GetPositionY(),
        position.GetPositionZ(), position.GetOrientation());
}

void Tick(Player& player, uint32 diff)
{
    player.Unit::Update(diff);
    if (player.NeedPhaseRecalculate)
        player.GetPhaseMgr().Recalculate();
    if (player.NeedPhaseUpdate)
        player.GetPhaseMgr().Update();
    sScriptMgr->OnUpdate(&player, diff);
}

void LootBait(Player& player, GameObject& pile)
{
    Require(player.CastSpell(&pile, 6478, false) == SPELL_CAST_OK, "The 7.3.5 Opening Kneeling cast did not start");
    Tick(player, 6000);

    Loot* loot = pile.IsPersonal() ? player.GetPersonalLoot(pile.GetGUID()) : &pile.loot;
    Require(loot, "Boom Bait did not publish its native loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == ITEM_BOOM_BAIT)
        {
            WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
            request.Loot.push_back({loot->GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(request);
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = pile.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Tick(player, 150);
}

void CastBait(Player& player, Position const& position)
{
    auto const* spell = sSpellMgr->GetSpellInfo(BaitCast);
    auto const cooldown = player.GetGlobalCooldownMgr().GetGlobalCooldownEnd(spell);
    auto const now = getMSTime();
    if (cooldown > now)
        std::this_thread::sleep_for(std::chrono::milliseconds(cooldown - now));

    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, BaitCast, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.SpellID = BaitCast;
    packet.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, position};
    player.GetSession()->HandleCastSpellOpcode(packet);
    Tick(player, 2000);
}

void ClickFish(Player& player, ObjectGuid actor)
{
    WorldPackets::Spells::SpellClick request{WorldPacket(CMSG_SPELL_CLICK)};
    request.SpellClickUnitGuid = actor;
    player.GetSession()->HandleSpellClick(request);
}

void CheckFishing(uint8 race)
{
    Map map(MapId, QuestId * 10 + race, 0, DIFFICULTY_NONE);
    for (unsigned index = 0; index < 7; ++index)
    {
        auto const* placement = sObjectMgr->GetGOData(BaitSpawn + index);
        Require(placement && placement->id == BaitPile, "A placed Boom Bait chest is missing");
        map.LoadGrid(placement->posX, placement->posY);
        auto surface = map.GetHeight(placement->posX, placement->posY, placement->posZ + 2.f, true, 6.f);
        Require(std::abs(surface - placement->posZ) < 0.65f, "A Boom Bait chest is not on the native shore surface");
    }
    auto const* data = sObjectMgr->GetGOData(BaitSpawn + 2);
    Require(data && data->id == BaitPile, "Boom Bait placement is missing");
    Position const baitPosition{data->posX, data->posY, data->posZ, data->orientation};
    map.LoadGrid(data->posX, data->posY);
    auto* pile = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, BaitPile, BaitSpawn + 2));
    Require(pile && LootTemplates_Gameobject.GetLootFor(BaitPile), "The native Boom Bait chest could not load");
    FishingPlayer player(map, race, QuestId * 10 + race);
    FishingPlayer other(map, race, QuestId * 10 + race + 100);
    MovePlayer(player, baitPosition);
    MovePlayer(other, baitPosition);
    player.UpdateZone(Zone, Area);
    player.SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player.getLevel()));
    player.RefreshWorldQuestAreaTasks();
    Tick(player, 150);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && !player.InSamePhase(pile), "Locked visitor saw Boom Bait");
    player.SetRewardedQuest(45727);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(45727), true);
    player.RefreshWorldQuestAreaTasks();
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Fishing skill gate was lost");
    player.SetSkill(SKILL_FISHING, 1, 75, 800);
    player.RefreshWorldQuestAreaTasks();
    Tick(player, 150);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.InSamePhase(pile), "Unlocked fisher did not receive the task");

    LootBait(player, *pile);
    Require(player.GetItemCount(ITEM_BOOM_BAIT) == 1 && player.HasAura(BaitAura, player.GetGUID()) && player.HasActiveSpell(BaitCast),
        "Looting the bait did not supply the extra action");
    CastBait(player, baitPosition);
    Require(player.GetSummonList(Fish)->empty(), "Bombing the island created a fish");

    for (unsigned index = 0; index < 4; ++index)
    {
        unsigned const spawn = SchoolSpawn + index + (race == RACE_ORC ? 1 : 0);
        auto const* schoolData = sObjectMgr->GetCreatureData(spawn);
        Require(schoolData && schoolData->id == School, "Missing reconstructed Slippery Stormray school");
        map.LoadGrid(schoolData->posX, schoolData->posY);
        auto* school = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, School, spawn));
        Require(school && school->IsAlive() && player.InSamePhase(school), "Active Stormray school is missing");
        LiquidData water;
        Require(map.getLiquidStatus(schoolData->posX, schoolData->posY, schoolData->posZ, MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN, &water)
            != LIQUID_MAP_NO_WATER && water.level - water.depth_level >= 0.5f, "School is not in the native shallows");
        Position const source = school->GetPosition();
        MovePlayer(player, source);
        CastBait(player, source);

        auto fishGuids = *player.GetSummonList(Fish);
        std::cout << "SCHOOL " << spawn << " fish " << fishGuids.size() << " active " << school->IsAlive() << '\n';
        Require(fishGuids.size() == 6, "A successful bomb did not summon exactly six fish");
        if (index == 0)
        {
            CastBait(player, source);
            Require(player.GetSummonList(Fish)->size() == 6, "A repeated bomb counted the same school twice");
        }
        for (auto const& guid : fishGuids)
        {
            auto* fish = map.GetCreature(guid);
            Require(fish && fish->HasQuestObjectScope() && !fish->CanTargetQuestObject(&other), "Fish lost its private quest scope");
            ClickFish(other, guid);
            Require(!other.HasItemCount(ITEM_STUNNED_STORMRAY), "Other visitor received the fisher's catch");
            for (unsigned step = 0; step < 20 && !fish->movespline->Finalized(); ++step)
            {
                fish->Update(150);
                map.MoveAllCreaturesInMoveList();
            }
            auto before = player.GetItemCount(ITEM_STUNNED_STORMRAY);
            MovePlayer(player, fish->GetPosition());
            if (!index && !before)
            {
                for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
                    if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    {
                        ItemPosCountVec destinations{{uint16(INVENTORY_SLOT_BAG_0 << 8 | slot), 1}};
                        Require(player.StoreNewItem(destinations, 2589, true), "Could not fill bags for fish retry test");
                    }
                ClickFish(player, guid);
                Require(!player.HasItemCount(ITEM_STUNNED_STORMRAY) && !fish->IsDespawn(), "A full bag consumed one of the fish");
                player.DestroyItemCount(2589, player.GetInventoryEndSlot() - INVENTORY_SLOT_ITEM_START, true);
            }
            ClickFish(player, guid);
            ClickFish(player, guid);
            Tick(player, 150);
            if (!player.WorldQuestCompleted(QuestId))
                Require(player.GetItemCount(ITEM_STUNNED_STORMRAY) == before + 1, "One landed fish did not yield one receipt");
        }
        map.RemoveAllObjectsInRemoveList();
    }
    auto const reward = player.GetItemCount(ITEM_STORMRAY);
    Require(reward >= 20 && reward <= 30 && player.WorldQuestCompleted(QuestId) && !player.HasItemCount(ITEM_STUNNED_STORMRAY) &&
        !player.HasItemCount(ITEM_BOOM_BAIT) && !player.HasAura(BaitAura), "Collecting 24 real fish did not reward and clean up the task");
    std::cout << "PASS Slippery Stormrays bait chest, four schools, 24 pickups and automatic reward for race " << unsigned(race) << '\n';
}

void CheckRotationRollover()
{
    Map map(MapId, QuestId, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetGOData(BaitSpawn + 2);
    Require(placement, "Boom Bait placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    Position location{placement->posX, placement->posY, placement->posZ, placement->orientation};
    auto* pile = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, BaitPile, BaitSpawn + 2));
    Require(pile, "Boom Bait did not load for the rotation test");
    FishingPlayer player(map, RACE_HUMAN, QuestId);
    MovePlayer(player, location);
    player.SetRewardedQuest(45727);
    player.SetQuestCompletedBit(sDB2Manager.GetQuestUniqueBitFlag(45727), true);
    player.SetSkill(SKILL_FISHING, 1, 75, 800);
    player.UpdateZone(Zone, Area);
    player.RefreshWorldQuestAreaTasks();
    Tick(player, 150);
    LootBait(player, *pile);
    Require(player.HasItemCount(ITEM_BOOM_BAIT) && player.HasAura(BaitAura), "Missing prior rotation bait");
    player.RemoveAurasDueToSpell(BaitAura, player.GetGUID());
    Tick(player, 150);
    Require(player.HasActiveSpell(BaitCast) && player.HasAura(BaitAura), "Current bait did not restore its interrupted action bar");
    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    auto const* rotation = sQuestDataStore->GetWorldQuest(quest);
    Require(rotation && player.getQuestStatus(QuestId)->SavedScriptData == rotation->StartTime,
        "Active quest did not retain its rotation receipt");

    ++const_cast<WorldQuest*>(rotation)->StartTime;
    Require(!player.CanRewardWorldQuest(quest), "Old receipt remained rewardable during a new rotation");
    player.RefreshWorldQuestAreaTasks();
    Tick(player, 150);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.CanRewardWorldQuest(quest) &&
        !player.HasItemCount(ITEM_BOOM_BAIT) && !player.HasAura(BaitAura) && !player.HasActiveSpell(BaitCast),
        "The new fishing rotation kept the old bait or bonus action");
    std::cout << "PASS Slippery Stormrays invalidates the old receipt, item and action when the rotation changes\n";
}
}

int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        bool const baseline = std::getenv("LEGION_SLIPPERY_STORMRAYS_BASELINE") != nullptr;
        LoadStormrays(baseline);
        auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        Require(quest && quest->GetObjectives().size() == 2, "Missing the original two item objectives");
        if (baseline)
        {
            Require(!sQuestDataStore->GenerateNewWorldQuest(QuestId,10944), "The missing rotation was not reproduced");
            std::cout << "EXPECTED COUNTERFACTUAL: Slippery Stormrays has no rotation\n";
        }
        else
        {
            auto const* live = sQuestDataStore->GenerateNewWorldQuest(QuestId,10944);
            Require(live && live->State.count({10944,1}) && live->Timer == 43200, "Slippery Stormrays did not start its fishing rotation");
            CheckFishing(RACE_HUMAN);
            CheckFishing(RACE_ORC);
            CheckRotationRollover();
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; result = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close(); MySQL::Library_End();
    return result;
}

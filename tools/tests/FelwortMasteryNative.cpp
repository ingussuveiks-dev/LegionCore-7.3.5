#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "GameObjectModel.h"
#include "InstanceSaveMgr.h"
#include "MapInstanced.h"
#include "AreaTriggerData.h"
#include "LFGMgr.h"

void AddSC_instance_the_emerald_nightmare();

struct FelwortWeeklyResetTag
{
    using Type = time_t World::*;
    friend Type Access(FelwortWeeklyResetTag);
};
template struct FixtureAccess<FelwortWeeklyResetTag, &World::m_NextInstanceWeeklyReset>;

struct FelwortInstanceDataTag
{
    using Type = InstanceScript* InstanceMap::*;
    friend Type Access(FelwortInstanceDataTag);
};
template struct FixtureAccess<FelwortInstanceDataTag, &InstanceMap::i_data>;

namespace
{
constexpr uint32 Mastery = 40042, Seed = 136413, Trainer = 92464;
constexpr uint32 Cenarius = 104636, Chest = 254168, ChestSpawn = 115620;
constexpr uint32 Raid = 1520, CenariusBossId = 5, LootTable = 67803;
constexpr uint32 RankTwo[] = {193293, 193296, 193299, 193302, 193305, 193308};
constexpr uint32 RankThree[] = {193294, 193297, 193300, 193303, 193306};
struct EncounterChest
{
    uint32 MapId, Boss, Entry, Spawn, ExplicitTable, Table;
};
constexpr EncounterChest OtherChests[] = {
    {1530, 101002, 248513, 139147, 0, 248513},
    {1530, 104154, 266483, 139146, 0, 266483},
    {1648, 114263, 260526, 545038, 70585, 70585},
    {1676, 117269, 271099, 548777, 72256, 72256},
    {1712, 122500, 276503, 25304696, 75565, 75565},
    {1712, 124828, 277355, 25304751, 75591, 75591},
};
uint32 nextPlayer = 4004200;
Position const Chamber{11364.2f, -12743.2f, 488.075f, 0.0f};

struct RaidMember : LootPlayer
{
    RaidMember(Map& map, uint8 race, Position const& position = Chamber) :
        LootPlayer(KeepSession(map, "Felwort raid fixture"), map, ++nextPlayer, position)
    {
        PrepareVisitor(*this, race);
        SetLevel(110);
        SetSkill(SKILL_HERBALISM, 1, 100, 800);
        GetMapRef().link(&map, this);
    }

    ~RaidMember() { GetMapRef().unlink(); }
};

struct RaidGroup : Group
{
    RaidGroup(std::initializer_list<RaidMember*> members)
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(++nextPlayer, 0);
        this->*Access(GroupFlagsTag{}) = GROUP_FLAG_RAID;
        SetLootMethod(PERSONAL_LOOT);
        SetLooterGuid((*members.begin())->GetGUID());
        for (auto member : members)
        {
            MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            member->SetGroup(this, 0);
        }
        sGroupMgr->AddGroup(this);
    }

    ~RaidGroup()
    {
        while (auto ref = GetFirstMember())
            ref->getSource()->SetGroup(nullptr);
        sGroupMgr->RemoveGroup(this);
    }
};

void LoadFelwort(std::string const& migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("gameobject_loot_template", "Entry IN(67803,254168,248513,266483,70585,72256,75565,75591)");
    ShadowWorldTable("gameobject", "guid IN(115620,139147,139146,545038,548777,25304696,25304751)");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=19 AND SourceEntry=40042) OR "
        "(SourceTypeOrReferenceId=17 AND SourceEntry=74087 AND ConditionTypeOrReference=25 AND ConditionValue1=74073)");
    ShadowWorldTable("creature_queststarter", "quest=40042");
    ShadowWorldTable("creature_questender", "quest=40042");
    if (!migration.empty())
    {
        ApplyMigration(migration);
        ApplyMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "FelwortMastery.inc"
        , 1);

    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons();
    sObjectMgr->LoadInstanceEncounters();
    sObjectMgr->LoadPersonalLootTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, OtherChests[5].Spawn + 1);
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    auto const loaded = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    Require(loaded == (migration.empty() ? 180 : 181) && LootTemplates_Gameobject.HaveLootFor(LootTable),
        "Expected all original encounter loot rows and the staged quest item");
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto nextItem = CharacterDatabase.Query("SELECT GREATEST(94000000,"
        "(SELECT COALESCE(MAX(guid),0)+1 FROM item_instance),"
        "(SELECT COALESCE(MAX(itemGuid),0)+1 FROM item_soulbound_trade_data))");
    Require(bool(nextItem), "The private fixture item GUID range could not be calculated");
    auto const firstItem = nextItem->Fetch()[0].GetUInt64();
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(firstItem);
    std::cout << "PRIVATE ITEM RANGE START " << firstItem << '\n';
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_the_emerald_nightmare();
    sScriptMgr->SwapScriptContext(true);
    LoadGameObjectModelList(sWorld->GetDataPath());
    std::unordered_map<uint32, std::vector<uint32>> tiles{{Raid,{}},{1220,{}}};
    for (auto const& other : OtherChests)
        tiles.try_emplace(other.MapId);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(tiles);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(tiles);
    sWorld->*Access(FelwortWeeklyResetTag{}) = GameTime::GetGameTime() + WEEK;
}

void CheckTrainer(bool original)
{
    Map map(1220, 300, 0, DIFFICULTY_NONE);
    Position const station{-766.273f, 4519.24f, 732.299f, 0.0f};
    Actor trainer(&map, Trainer, 272778, station);
    map.LoadGrid(station.GetPositionX(), station.GetPositionY());
    Require(map.AddToMap(static_cast<Creature*>(&trainer)), "The original Kuhuine could not be published");
    auto const* quest = sQuestDataStore->GetQuestTemplate(Mastery);
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "Felwort trainer fixture"), map, ++nextPlayer, station);
        PrepareVisitor(player, race);
        player.SetLevel(110);
        player.SetSkill(SKILL_HERBALISM, 1, 100, 800);
        Require(player.CanTakeQuest(quest, false) == original, "Kuhuine's acceptance without six gathering ranks differed");
        if (original)
            continue;
        for (auto rank : RankTwo)
            player.learnSpell(rank, false);
        for (auto rank : RankThree)
            player.learnSpell(rank, false);
        Require(player.CanTakeQuest(quest, false), "Higher native herb ranks did not retain the rank-two qualifications");
        for (auto rank : RankTwo)
        {
            player.removeSpell(rank, false, false);
            Require(!player.CanTakeQuest(quest, false), "A missing individual rank failed to restrict the trainer's offer");
            player.learnSpell(rank, false);
        }
        Accept(player, trainer, Mastery);
        Require(player.GetQuestStatus(Mastery) == QUEST_STATUS_INCOMPLETE, "The real trainer refused the qualified herbalist");
        ItemPosCountVec destination;
        Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destination, Seed, 1) == EQUIP_ERR_OK &&
            player.StoreNewItem(destination, Seed, true), "Could not set up the already acquired seed for the Dalaran turn-in");
        player.removeSpell(RankTwo[0], false, false);
        Reward(player, trainer, Mastery);
        Tick(player, 200);
        Require(player.GetQuestRewardStatus(Mastery) && !player.GetItemCount(Seed) && player.HasSpell(193309),
            "Native Kuhuine reward did not consume the seed and teach Felwort rank three");
    }
    std::cout << (original ? "EXPECTED COUNTERFACTUAL: untrained players can take Felwort Mastery\n" :
        "PASS: both factions accepted from Kuhuine with all six ranks, including higher native techniques\n");
}

unsigned TakeSeed(Player& player, Loot& container)
{
    WorldPackets::Loot::LootResponse response;
    container.BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == Seed)
        {
            WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
            request.Loot.push_back({container.GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(request);
            return item.Quantity;
        }
    return 0;
}

GameObject* PublishChest(InstanceMap& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "The original encounter chest placement was lost");
    map.LoadGrid(placement->posX, placement->posY);
    if (auto* existing = map.GetInstanceScript()->GetGameObjectByEntry(entry))
        return existing;

    // A socket-free instance can load the grid without running its visit
    // update. Publish the exact DB spawn through the normal object loader.
    auto placed = std::make_unique<GameObject>();
    Require(placed->LoadGameObjectFromDB(spawn, &map, true), "The original raid chest could not be published");
    return placed.release();
}

void CheckCenarius(Difficulty mode, bool original, bool oldLink)
{
    MapInstanced parent(Raid, 300);
    InstanceMap map(Raid, 300, 940000 + uint32(mode), mode, &parent);
    map.CreateInstanceData(nullptr);
    auto* instance = map.GetInstanceScript();
    Require(instance, "The registered Emerald Nightmare instance is missing");
    auto* chest = PublishChest(map, Chest, ChestSpawn);
    Require(chest->GetGOInfo()->GetLootId() == LootTable && chest->IsPersonal(), "The real Cenarius chest loot link changed");
    Require(!chest->isSpawned(), "Cenarius reward chest is usable before victory");
    RaidMember herbalist(map, RACE_HUMAN), second(map, RACE_ORC), bystander(map, RACE_HUMAN), saved(map, RACE_ORC);
    RaidGroup group{&herbalist, &second, &bystander, &saved};
    auto const* quest = sQuestDataStore->GetQuestTemplate(Mastery);
    for (auto player : {&herbalist, &second, &saved})
        player->AddQuestAndCheckCompletion(quest, nullptr);
    saved.AddPlayerLootCooldown(Chest, ChestSpawn, TYPE_GO, true, mode);
    Require(saved.IsPlayerLootCooldown(Chest, TYPE_GO, mode), "Saved raid member did not have the original chest cooldown");

    Actor boss(&map, Cenarius, 25000000, Chamber);
    Require(map.AddToMap(static_cast<Creature*>(&boss)) && boss.IsPersonal(), "The real Cenarius template lost its encounter loot profile");
    if (oldLink)
    {
        Require(!instance->GetGameObjectByEntry(Chest) && instance->GetGuidData(Chest).IsEmpty(),
            "The old instance stopped reproducing the missing chest registration");
        // Restore only the registration in this counterfactual to isolate
        // the old encounter loot-key lookup against the repaired SQL.
        instance->InstanceScript::OnGameObjectCreate(chest);
    }
    Require(instance->GetGameObjectByEntry(Chest) == chest, "The encounter did not retain the actual chest identity");
    Require(instance->SetBossState(CenariusBossId, DONE) && chest->isSpawned(), "Native Cenarius victory did not open the raid chest");
    herbalist.GeneratePersonalLoot(&boss, &herbalist);

    if (!map.IsLfr())
        for (auto player : {&herbalist, &second, &bystander, &saved})
        {
            player->SendLoot(chest->GetGUID(), LOOT_CORPSE);
            TakeSeed(*player, chest->loot);
            if (auto* loot = player->GetPersonalLoot(chest->GetGUID()))
                TakeSeed(*player, *loot);
        }
    else
        for (auto player : {&herbalist, &second, &bystander, &saved})
            if (auto* loot = player->GetPersonalLoot(boss.GetGUID()))
                TakeSeed(*player, *loot);

    unsigned const expected = original || oldLink ? 0 : 1;
    std::cout << "CENARIUS mode=" << uint32(mode) << " seed=" << herbalist.GetItemCount(Seed)
        << '/' << second.GetItemCount(Seed) << " shared=" << chest->loot.quest_items.size() << '\n';
    Require(herbalist.GetItemCount(Seed) == expected && second.GetItemCount(Seed) == expected,
        "Two eligible recipients did not receive their independent quest seeds");
    Require(!bystander.GetItemCount(Seed) && !saved.GetItemCount(Seed), "Raid loot ignored the active quest or entry/difficulty cooldown");
    if (expected)
    {
        Require(herbalist.GetQuestStatus(Mastery) == QUEST_STATUS_COMPLETE && second.GetQuestStatus(Mastery) == QUEST_STATUS_COMPLETE,
            "Native acquisition did not complete the herbalism objective");
        herbalist.GeneratePersonalLoot(&boss, &herbalist);
        TakeSeed(herbalist, chest->loot);
        Require(herbalist.GetItemCount(Seed) == 1, "Repeated raid generation duplicated the quest seed");

        InstanceSave checkpoint(Raid, 940100 + uint32(mode), mode, 0, instance->GetSaveData(), 0, true);
        InstanceMap restored(Raid, 300, checkpoint.GetInstanceId(), mode, &parent);
        restored.CreateInstanceData(&checkpoint);
        Require(restored.GetInstanceScript() && restored.GetInstanceScript()->GetBossState(CenariusBossId) == DONE &&
            PublishChest(restored, Chest, ChestSpawn)->isSpawned(), "A late chest load after the saved Cenarius victory hid the reward");
    }
}

void CheckOtherChests()
{
    for (auto const& other : OtherChests)
    {
        MapInstanced parent(other.MapId, 300);
        InstanceMap map(other.MapId, 300, ++nextPlayer, DIFFICULTY_LFR_RAID, &parent);
        map.*Access(FelwortInstanceDataTag{}) = new InstanceScript(&map);
        auto* instance = map.GetInstanceScript();
        auto const* chest = PublishChest(map, other.Entry, other.Spawn);
        auto const position = chest->GetPosition();
        Require(chest->GetGOInfo()->GetLootId() == other.ExplicitTable && LootTemplates_Gameobject.HaveLootFor(other.Table),
            "An explicit raid loot table or legacy entry fallback changed");
        RaidMember visitor(map, RACE_HUMAN, position);
        Actor boss(&map, other.Boss, 25000000, position);
        Require(map.AddToMap(static_cast<Creature*>(&boss)), "The real raid boss template could not enter the test instance");
        auto* profile = sObjectMgr->GetPersonalLootData(other.Boss, TYPE_CREATURE);
        Require(profile && profile->goEntry == other.Entry && instance->GetGameObjectByEntry(other.Entry) == chest,
            "The native loot path is missing the boss-to-chest link");
        visitor.GeneratePersonalLoot(&boss, &visitor);
        Require(visitor.IsPlayerLootCooldown(other.Entry, TYPE_GO, DIFFICULTY_LFR_RAID),
            "Native raid generation changed the cooldown identity from the chest entry to the loot table");
        std::cout << "CHEST " << other.Entry << " table=" << other.Table << " cooldown=" << other.Entry << '\n';
    }
}

void CheckFelwort()
{
    auto const migration = sConfigMgr->GetStringDefault("FelwortMastery.Migration", "");
    bool const original = sConfigMgr->GetBoolDefault("FelwortMastery.OriginalData", false);
    bool const oldLink = sConfigMgr->GetBoolDefault("FelwortMastery.OldLink", false);
    LoadFelwort(migration);
    CheckTrainer(original);
    for (auto mode : {DIFFICULTY_LFR_RAID, DIFFICULTY_NORMAL_RAID, DIFFICULTY_HEROIC_RAID, DIFFICULTY_MYTHIC_RAID})
        CheckCenarius(mode, original, oldLink);
    if (original || oldLink)
        std::cout << "EXPECTED COUNTERFACTUAL: eligible herbalists could not receive Seed of Corruption\n";
    else
    {
        CheckOtherChests();
        std::cout << "PASS: four Cenarius difficulties, six related raid chest keys, saved/inactive rejection and one seed per quest\n";
    }
    std::cout << "PRIVATE ITEM RANGE END " << sObjectMgr->GetGenerator<HighGuid::Item>()->GetNextAfterMaxUsed() << '\n';
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFelwort, false); }

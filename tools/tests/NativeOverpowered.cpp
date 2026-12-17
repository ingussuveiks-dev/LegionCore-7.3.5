#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "Overpowered.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 MapId = 1064;

struct Route
{
    uint32 Spell;
    uint8 Race;
    uint32 Giver;
    uint32 GiverSpawn;
    uint32 Ward;
    std::array<uint32, 7> Devices;
};

constexpr Route AllianceRoute{139603, RACE_HUMAN, 67992, 220693, 217758,
    {100127, 100128, 100140, 100147, 100151, 100155, 100163}};
constexpr Route HordeRoute{139736, RACE_ORC, 67663, 216803, 217169,
    {100605, 100609, 100614, 100615, 100791, 100793, 100809}};

void StartCrystal(LootPlayer& player, Overpowered::Objective const& objective)
{
    auto item = player.GetItemByEntry(objective.Crystal);
    Require(item, "The original daily must supply its real crystal");
    // The test relocates directly between devices while the real cooldown clock barely advances.
    player.RemoveSpellCooldown(objective.Spell);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(objective.Spell));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = objective.Spell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, objective.Spell, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
}

Creature& FindGiver(Map& map, Route const& route)
{
    auto data = sObjectMgr->GetCreatureData(route.GiverSpawn);
    Require(data && data->id == route.Giver && data->mapid == MapId, "The original questgiver spawn must be present");
    map.LoadGrid(data->posX, data->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.Giver, route.GiverSpawn));
    Require(giver, "The actual daily questgiver did not enter the map");
    return *giver;
}

GameObject& FindDevice(Map& map, uint32 entry, uint32 guid)
{
    auto data = sObjectMgr->GetGOData(guid);
    Require(data && data->id == entry && data->mapid == MapId, "The original mana device spawn must be present");
    map.LoadGrid(data->posX, data->posY);
    auto device = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, entry, guid));
    Require(device, "The original mana device did not enter the map");
    device->Update(10000);
    Require(device->getLootState() == GO_READY, "The original mana device did not initialize");
    return *device;
}

void CheckRoute(Map& map, Route const& route, bool baseline)
{
    auto const& objective = *Overpowered::ForSpell(route.Spell);
    auto& giver = FindGiver(map, route);
    LootPlayer main(KeepSession(map, "Overpowered"), map, objective.Quest, giver.GetPosition());
    LootPlayer rival(KeepSession(map, "Overpowered rival"), map, objective.Quest + 10, giver.GetPosition());
    for (auto player : {&main, &rival})
    {
        PrepareVisitor(*player, route.Race);
        player->SetLevel(90);
        Accept(*player, giver, objective.Quest);
        Require(player->GetQuestStatus(objective.Quest) == QUEST_STATUS_INCOMPLETE &&
            player->HasItemCount(objective.Crystal, 1, false), "The original quest or its provided crystal is missing");
    }

    auto& first = FindDevice(map, objective.Device, route.Devices.front());
    Move(main, first.GetPosition());
    if (baseline)
    {
        StartCrystal(main, objective);
        Tick(main, 1500);
        Require(main.GetQuestObjectiveData(objective.Quest, objective.Credit) == 0 &&
            first.getLootState() == GO_READY, "The original data did not reproduce the missing objective credit");
        std::cout << "EXPECTED COUNTERFACTUAL: unmodified crystal does not destroy its mana device at " << objective.Quest << '\n';
        return;
    }

    auto wardRows = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE map=1064 AND id=%u", route.Ward);
    Require(bool(wardRows), "The other outdoor objective's perimeter wards must remain present");
    GameObject* ward = nullptr;
    do
    {
        auto& current = FindDevice(map, route.Ward, wardRows->Fetch()[0].GetUInt32());
        Move(main, current.GetPosition());
        auto spell = sSpellMgr->GetSpellInfo(objective.Spell);
        if (!main.FindNearestGameObject(objective.Device, spell->GetMaxRange(spell->IsPositive(), &main)))
            ward = &current;
    }
    while (!ward && wardRows->NextRow());
    Require(ward, "A ward outside device range is required");
    StartCrystal(main, objective);
    Tick(main, 1500);
    Require(ward->getLootState() == GO_READY && main.GetQuestObjectiveData(objective.Quest, objective.Credit) == 0,
        "Using the crystal on an unrelated ward granted credit or destroyed the ward");

    Move(main, first.GetPosition());
    Require(main.CastSpell(&main, objective.Spell, true) != SPELL_CAST_OK, "A cast without an actual crystal was admitted");
    StartCrystal(main, objective);
    Require(main.GetCurrentSpell(CURRENT_GENERIC_SPELL), "Native crystal cast did not start");
    Tick(main, 300);
    main.InterruptNonMeleeSpells(false, objective.Spell);
    Tick(main, 1500);
    Require(main.GetQuestObjectiveData(objective.Quest, objective.Credit) == 0 && first.getLootState() == GO_READY,
        "An interrupted crystal destroyed a device or granted credit");

    StartCrystal(main, objective);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = main.FindQuestSlot(objective.Quest);
    main.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(main, 1500);
    Require(main.GetQuestStatus(objective.Quest) == QUEST_STATUS_NONE && first.getLootState() == GO_READY,
        "The abandoned quest's pending cast destroyed the device");
    Move(main, giver.GetPosition());
    Accept(main, giver, objective.Quest);
    Require(main.GetQuestStatus(objective.Quest) == QUEST_STATUS_INCOMPLETE, "The abandoned daily could not be accepted again");

    Move(main, first.GetPosition());
    Move(rival, first.GetPosition());
    StartCrystal(main, objective);
    StartCrystal(rival, objective);
    Tick(main, 1500);
    Require(first.getLootState() == GO_JUST_DEACTIVATED &&
        main.GetQuestObjectiveData(objective.Quest, objective.Credit) == 1, "The first genuine device destruction was not credited");
    first.Update(10000);
    Tick(rival, 1500);
    Require(!first.isSpawned() && rival.GetQuestObjectiveData(objective.Quest, objective.Credit) == 0,
        "The second player received double credit or selected a different device mid-cast");

    first.Respawn();
    first.Update(10000);
    Require(first.isSpawned() && first.getLootState() == GO_READY, "The mana device could not respawn");
    StartCrystal(rival, objective);
    Tick(rival, 1500);
    Require(rival.GetQuestObjectiveData(objective.Quest, objective.Credit) == 1, "The next player could not destroy the respawned device");
    first.Update(10000);

    int32 count = 1;
    for (uint32 guid : route.Devices)
    {
        if (guid == route.Devices.front())
            continue;
        auto& device = FindDevice(map, objective.Device, guid);
        Move(main, device.GetPosition());
        StartCrystal(main, objective);
        bool const started = main.GetCurrentSpell(CURRENT_GENERIC_SPELL) != nullptr;
        Tick(main, 1500);
        ++count;
        auto current = main.GetQuestObjectiveData(objective.Quest, objective.Credit);
        if (device.getLootState() != GO_JUST_DEACTIVATED || current != count)
            std::cout << "SITE device " << guid << " started=" << started << " state=" << unsigned(device.getLootState())
                << " count=" << current << " LOS=" << main.IsWithinLOSInMap(&device) << '\n';
        Require(device.getLootState() == GO_JUST_DEACTIVATED && current == count,
            "The nearest genuine device did not grant one destruction credit");
        device.Update(10000);
    }
    Require(main.GetQuestStatus(objective.Quest) == QUEST_STATUS_COMPLETE, "Seven destructions did not complete the daily");
    Move(main, giver.GetPosition());
    Reward(main, giver, objective.Quest);
    Require(main.GetDailyQuestStatus(objective.Quest) == QUEST_STATUS_REWARDED &&
        !main.HasItemCount(objective.Crystal, 1, false), "The original questgiver did not reward the daily and take back the crystal");
    Accept(main, giver, objective.Quest);
    Require(main.GetDailyQuestStatus(objective.Quest) == QUEST_STATUS_REWARDED, "The daily could be accepted twice before reset");
    std::cout << "PASS seven device destructions and daily reward for " << objective.Quest << '\n';
}

void CheckOverpowered()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32305,32637) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 2);
    for (uint32 id : {32305, 32637})
    {
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(addon), "The live quest addon is required to provide the original crystal");
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->LoadQuestTemplateAddon(addon->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(216803,220693)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1064 AND id IN(216299,216316,217169,217758)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32305,32637)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(32305,32637)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry IN(139603,139736)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 221000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 110000);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    LoadGameObjectModelList(sWorld->GetDataPath());
    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    bool baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    CheckRoute(map, AllianceRoute, baseline);
    CheckRoute(map, HordeRoute, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOverpowered, false); }

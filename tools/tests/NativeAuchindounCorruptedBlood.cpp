#define main RetainedAuchindounFinderMain
#include "NativeAuchindounFinder.cpp"
#undef main

namespace
{
constexpr uint32 BloodQuest = 35993, EyeQuest = 35994, CrystalQuest = 36158;
constexpr uint32 BloodItem = 114240, Talador = 1116, TeronogorSpawn = 146900174;
constexpr uint32 KhadgarEntry = 83823, KhadgarSpawn = 14620011;

void ApplyFixtureSql(char const* path)
{
    std::ifstream input(path);
    Require(bool(input), "A staged Auchindoun migration is missing");
    std::istringstream query(std::string((std::istreambuf_iterator<char>(input)), {}));
    for (std::string statement; std::getline(query, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadCorruptedBlood(char const* migration)
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(35990,35991,35992,35993,35994,36158)");
    LoadBarrensQuests(query.c_str(), 6);
    auto raidHistory = std::getenv("LEGION_AUCHINDOUN_ENCOUNTERS_MIGRATION");
    Require(raidHistory, "Missing released native encounter rows");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template SELECT * FROM legion_world.instance_template WHERE map=1182");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_encounters SELECT * FROM legion_world.instance_encounters WHERE entry IN(1678,1685,1686,1714)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(14620011,146900054,146900157,146900174) "
        "OR (map=1182 AND id=79248)");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35993,35994)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=35993");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(75839,75927,76177,77734)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(54289,55078)");
    for (char const* table : {"instance_encounters", "gameobject_loot_template"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The test may modify only private temporary world data");
    }
    ApplyFixtureSql(raidHistory);
    if (migration)
        ApplyFixtureSql(migration);
    auto chance = WorldDatabase.Query("SELECT Chance,LootMode,QuestRequired FROM gameobject_loot_template WHERE Entry=55078 AND Item=114240");
    Require(chance && chance->GetRowCount() == 1 && chance->Fetch()[1].GetUInt32() == 6 && chance->Fetch()[2].GetBool() &&
        std::abs(chance->Fetch()[0].GetFloat() - (migration ? 100.f : 99.8123f)) < .0001f, "Corrupted Blood's isolated loot data did not match the test");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadInstanceTemplate();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadAchievementReferenceList();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sAchievementMgr->LoadRewards();
    sAchievementMgr->LoadCompletedAchievements();
    sObjectMgr->LoadInstanceEncounters();
    LootIdSet lootIds;
    LootTemplates_Creature.LoadAndCollectLootIds(lootIds);
    auto& lootName = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = lootName;
    lootName += " WHERE Entry IN(54289,55078)";
    auto const lootRows = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    lootName = original;
    Require(lootRows > 1, "Missing the independent chest and puddle loot rows");

    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_instance_auchindoun();
    AddSC_boss_kaathar();
    AddSC_boss_nyami();
    AddSC_boss_azzakel();
    AddSC_boss_teronogor();
    sScriptMgr->SwapScriptContext(true);
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360000);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, KhadgarSpawn + 8);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 100000);
    HashMapHolder<Pet>::SetSize(100);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(359930000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Talador, {}}, {AuchindounMap, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

GameObject* PersonalPuddle(LootPlayer& player)
{
    std::list<GameObject*> puddles;
    player.GetGameObjectListWithEntryInGrid(puddles, GameobjectPuddle, 30.f);
    for (auto* puddle : puddles)
        if (auto scope = puddle->GetQuestObjectScope().lock(); scope && scope->Owner == player.GetGUID())
            return puddle;
    return nullptr;
}

void TakeBlood(LootPlayer& player, GameObject& puddle, bool fullBags)
{
    Move(player, puddle.GetPosition());
    puddle.Update(1);
    Require(player.CastSpell(&puddle, 3365, false) == SPELL_CAST_OK, "The native puddle Opening spell failed");
    Tick(player, 4000);
    Require(player.GetLootGUID() == puddle.GetGUID(), "The actual puddle loot window did not open");
    WorldPackets::Loot::LootResponse response;
    auto* loot = puddle.IsPersonal() ? player.GetPersonalLoot(puddle.GetGUID()) : &puddle.loot;
    Require(loot, "The native loot window did not establish the matching loot object");
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const slot = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == BloodItem; });
    if (slot == response.Items.end())
        std::cerr << "Puddle state=" << unsigned(puddle.getLootState()) << " mode=" << unsigned(puddle.GetMap()->GetLootDifficulty())
            << " personal=" << puddle.IsPersonal() << " quest loot=" << loot->quest_items.size() << " quest-eligible=" << player.HasQuestForItem(BloodItem) << '\n';
    Require(slot != response.Items.end(), "The native Corrupted Blood loot entry did not appear");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
    if (fullBags)
    {
        FillCoinBags(player);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(!player.HasItemCount(BloodItem) && player.GetQuestStatus(BloodQuest) == QUEST_STATUS_INCOMPLETE,
            "A failed inventory transfer must leave the blood objective incomplete");
        player.DestroyItemCount(25, player.GetItemCount(25), true);
    }
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(BloodItem) == 1 && player.GetQuestStatus(BloodQuest) == QUEST_STATUS_COMPLETE,
        "The blood objective must follow one real stored item");
    player.GetSession()->DoLootRelease(puddle.GetGUID());
}

void CheckCorruptedBlood(Map& tower, Creature& khadgar, Difficulty difficulty, bool fixed)
{
    uint32 const instanceId = 3599300 + unsigned(difficulty);
    uint32 const playerId = 359750 + 4 * unsigned(difficulty);
    MapInstanced host(AuchindounMap, 320);
    InstanceMap vault(AuchindounMap, 320, instanceId, difficulty, &host);
    auto* save = sInstanceSaveMgr->AddInstanceSave(AuchindounMap, instanceId, difficulty, 0, {}, 0, true, true);
    Require(save, "Missing private Auchindoun instance save");
    vault.CreateInstanceData(save);
    auto* instance = vault.GetInstanceScript();
    Require(instance, "Missing the normal Auchindoun instance script");
    Creature& boss = PlacedBoss(vault, TeronogorSpawn, DataBossTeronogor);
    LootPlayer traveler(KeepSession(tower, "Corrupted Blood recipient"), tower, playerId, khadgar.GetPosition());
    LootPlayer partner(KeepSession(tower, "Corrupted Blood party member"), tower, playerId + 1, khadgar.GetPosition());
    LootPlayer visitor(KeepSession(tower, "Auchindoun party visitor without quest"), tower, playerId + 2, khadgar.GetPosition());
    LootPlayer other(KeepSession(tower, "Auchindoun visitor outside the tapped party"), tower, playerId + 3, khadgar.GetPosition());
    Group party;
    party.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(instanceId, 0);
    sGroupMgr->AddGroup(&party);
    struct Detach
    {
        std::array<LootPlayer*, 4> Players;
        Difficulty Mode;
        Group& Party;
        ~Detach()
        {
            for (auto* player : Players)
            {
                player->UnbindInstance(AuchindounMap, Mode);
                player->SetGroup(nullptr, 0);
                if (player->GetMapRef().isValid())
                    player->GetMapRef().unlink();
                player->GetSession()->SetPlayer(nullptr);
            }
            sGroupMgr->RemoveGroup(&Party);
        }
    } detach{{&traveler, &partner, &visitor, &other}, difficulty, party};
    for (auto* player : detach.Players)
    {
        PrepareVisitor(*player, difficulty == DIFFICULTY_HEROIC ? RACE_HUMAN : RACE_ORC);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        if (player != &visitor)
        {
            for (auto id : {35990u, 35991u, 35992u})
                player->SetRewardedQuest(id);
            Accept(*player, khadgar, BloodQuest);
            Require(player->GetQuestStatus(BloodQuest) == QUEST_STATUS_INCOMPLETE, "Khadgar did not start the native blood quest");
        }
        Visit(*player, vault, boss.GetPosition());
        if (player != &other)
        {
            player->SetGroup(&party, 0);
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        }
    }
    Require(!PersonalPuddle(traveler), "The quest puddle appeared before the actual encounter death");

    Creature& kaathar = PlacedBoss(vault, 146900054, DataBossKathaar);
    Creature& trigger = PlacedBoss(vault, 146900157, DataTriggerAzzakelController);
    Creature* nyami = kaathar.SummonCreature(BossNyami, g_PositionNyamiSpawn, TEMPSUMMON_MANUAL_DESPAWN);
    Creature* azzakel = trigger.SummonCreature(BossAzaakel, trigger.GetPosition(), TEMPSUMMON_MANUAL_DESPAWN);
    Require(nyami && azzakel, "The original Auchindoun middle encounters are missing");
    for (Creature* encounter : {&kaathar, nyami, azzakel, &boss})
    {
        Move(traveler, encounter->GetPosition());
        encounter->SetLootRecipient(&traveler);
        encounter->LowerPlayerDamageReq(encounter->GetHealth());
        if (encounter == &boss && difficulty == DIFFICULTY_MYTHIC_DUNGEON)
        {
            LootPet pet(traveler, vault);
            pet.*Access(CoinPetOwner{}) = true;
            Require(pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &traveler, "Missing actual pet owner");
            pet.Kill(encounter, false);
        }
        else
            traveler.Kill(encounter, false);
        Require(encounter->isDead(false), "The original encounter did not die through native dispatch");
    }
    Require(instance->GetBossState(DataBossTeronogor) == DONE && traveler.FindNearestGameObject(GameobjectChestAucheni, 50.f),
        "Normal Auchindoun victory and chest must remain available");
    Require(!traveler.HasItemCount(BloodItem) && traveler.GetQuestStatus(BloodQuest) == QUEST_STATUS_INCOMPLETE,
        "A boss kill must leave the objective dependent on the actual puddle loot");
    auto* ownerPuddle = PersonalPuddle(traveler);
    auto* partnerPuddle = PersonalPuddle(partner);
    bool const eligibleMode = difficulty == DIFFICULTY_HEROIC || difficulty == DIFFICULTY_MYTHIC_DUNGEON;
    if (!fixed || !eligibleMode)
    {
        Require(!ownerPuddle && !partnerPuddle && !traveler.FindNearestGameObject(GameobjectPuddle, 30.f),
            "Unexpected puddle publication in the preceding or unsupported route");
        std::cout << (fixed ? "PASS unrelated mode" : "EXPECTED COUNTERFACTUAL missing puddle") << " difficulty=" << unsigned(difficulty) << '\n';
        return;
    }
    Require(ownerPuddle && partnerPuddle && ownerPuddle != partnerPuddle && ownerPuddle->GetSummonerGUID() == boss.GetGUID() &&
        ownerPuddle->GetGOInfo()->GetLootId() == 55078 && ownerPuddle->GetGOInfo()->GetLockId() == 1691,
        "The native Corrupted Blood source did not publish with the actual encounter and quest owners");
    Require(!ownerPuddle->CanTargetQuestObject(&partner) && !ownerPuddle->CanTargetQuestObject(&visitor) && !ownerPuddle->CanTargetQuestObject(&other) &&
        !PersonalPuddle(visitor) && !PersonalPuddle(other), "A different player can target an unearned puddle");
    Visit(traveler, tower, khadgar.GetPosition());
    Visit(traveler, vault, ownerPuddle->GetPosition());
    Require(PersonalPuddle(traveler) == ownerPuddle, "The same eligible owner lost the puddle on re-entry");
    TakeBlood(traveler, *ownerPuddle, true);
    TakeBlood(partner, *partnerPuddle, false);
    for (auto* player : {&traveler, &partner})
    {
        Visit(*player, tower, khadgar.GetPosition());
        Reward(*player, khadgar, BloodQuest);
        Require(player->GetQuestRewardStatus(BloodQuest) && !player->HasItemCount(BloodItem), "Khadgar did not consume the actual Corrupted Blood quest item");
        player->SetRewardedQuest(CrystalQuest);
        Accept(*player, khadgar, EyeQuest);
        Require(player->IsActiveQuest(EyeQuest), "The scrying quest did not open after the actual blood reward");
    }
    std::cout << "PASS Teron'gor corpse, native puddles, re-entry and reward difficulty=" << unsigned(difficulty) << '\n';
}

void CheckBlood()
{
    auto const* update = std::getenv("LEGION_TERONOGOR_BLOOD_UPDATE");
    LoadCorruptedBlood(update);
    auto const* placement = sObjectMgr->GetCreatureData(KhadgarSpawn);
    Require(placement, "Missing restored Zangarra Khadgar");
    Map tower(Talador, 320, 0, DIFFICULTY_NONE);
    tower.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = tower.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Talador, KhadgarEntry, KhadgarSpawn));
    Require(khadgar, "Zangarra Khadgar did not publish");
    CheckCorruptedBlood(tower, *khadgar, DIFFICULTY_HEROIC, update);
    if (update)
        for (auto difficulty : {DIFFICULTY_MYTHIC_DUNGEON, DIFFICULTY_NORMAL, DIFFICULTY_MYTHIC_KEYSTONE})
            CheckCorruptedBlood(tower, *khadgar, difficulty, true);
}
}

int main(int argc, char** argv)
{
    if (std::getenv("LEGION_RETAINED_AUCHINDOUN_FINDER"))
        return RetainedAuchindounFinderMain(argc, argv);
    return RunBarrensNativeProbe(argc, argv, CheckBlood, false);
}

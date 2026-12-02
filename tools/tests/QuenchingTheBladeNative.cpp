#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

namespace
{
constexpr uint32 MapId = 530, QuestId = 10679, OriginalBlade = 30875, QuenchedBlade = 30876, QuenchingChest = 185032;

void LoadQuenching()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10676,10679,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(10676,10679,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 AND guid IN(37153,30324)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=10679");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=10679");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=14143");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=37984");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=185032");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sScriptDataStore->LoadEventScripts();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The native blade chest must provide the original quest-only item");
    sConditionMgr->LoadConditions();
}

void UseBlade(LootPlayer& player, uint32 castCounter)
{
    Item* item = player.GetItemByEntry(OriginalBlade);
    Require(item && item->GetTemplate()->Effects.front()->SpellID == 37984, "Missing native Forged Illidari-Bane Blade spell");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = 37984;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, 37984, castCounter, SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 2000);
}

void CheckQuenching()
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& david = PlacedCreature(map, 21465, 37153);
    auto& pool = PlacedCreature(map, 21940, 30324);
    LootPlayer player(Session(), map, 70, david.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(69);
    Accept(player, david, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "David Wayne must enforce Bane of the Illidari");
    player.SetRewardedQuest(10676);
    Accept(player, david, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(OriginalBlade),
        "David Wayne must provide the real forged blade on acceptance");
    UseBlade(player, 1);
    Require(!player.FindNearestGameObject(QuenchingChest, 40.0f) && player.HasItemCount(OriginalBlade),
        "Using the forged blade away from the pool must yield no quest item");
    MovePlayer(player, pool);
    UseBlade(player, 2);
    for (uint32 elapsed = 0; elapsed < 2200 && !player.FindNearestGameObject(QuenchingChest, 40.0f); elapsed += 100)
    {
        Sleep(100);
        GameTime::UpdateGameTimers();
        (map.*Access(BoreanQueueTag{}))();
        Tick(player, 100);
    }
    auto* chest = player.FindNearestGameObject(QuenchingChest, 40.0f);
    Require(chest && chest->IsInPersonnalVisibilityList(player.GetGUID()) && !player.HasItemCount(QuenchedBlade),
        "The actual cast must publish the original private chest with no automatic item");
    MovePlayer(player, *chest);
    for (uint32 elapsed = 0; chest->getLootState() == GO_NOT_READY && elapsed < 20000; elapsed += 500)
        chest->Update(500);
    Require(chest->getLootState() == GO_READY, "The summoned blade must finish its native gameobject update");
    auto const* lock = sLockStore.LookupEntry(chest->GetGOInfo()->GetLockId());
    Require(lock && lock->ID == 43, "The summoned blade must retain its authored lock");
    uint32 opening = 0;
    for (uint8 index = 0; index < MAX_LOCK_CASE; ++index)
        if (lock->Type[index] == LOCK_KEY_SKILL && (lock->Index[index] == LOCKTYPE_OPEN || lock->Index[index] == LOCKTYPE_OPEN_KNEELING))
            opening = lock->Index[index] == LOCKTYPE_OPEN ? 3365 : 6478;
    Require(opening && player.CastSpell(chest, opening, false) == SPELL_CAST_OK, "The native chest must accept the client opening spell");
    Tick(player, sSpellMgr->GetSpellInfo(opening)->CalcCastTime(&player) + 600);
    std::cout << "Blade open spell=" << opening << " distance=" << player.GetDistance(chest)
        << " loot state=" << unsigned(chest->getLootState()) << " spawned=" << chest->isSpawned()
        << " target=" << chest->CanTargetQuestObject(&player) << " registered=" << (map.GetGameObject(chest->GetGUID()) == chest) << std::endl;
    Require(player.GetLootGUID() == chest->GetGUID() && chest->getLootState() == GO_ACTIVATED,
        "The native opening spell must activate this chest");
    Loot& loot = chest->IsPersonal() ? player.personalLoot.at(chest->GetGUID()) : chest->loot;
    WorldPackets::Loot::LootResponse response;
    loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto item = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& slot) { return slot.Loot.ItemID == QuenchedBlade; });
    Require(item != response.Items.end(), "The actual summoned chest must expose the required blade to its owner");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot.GetGUID(), item->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.HasItemCount(QuenchedBlade) && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The native chest loot must complete the original objective");
    player.GetSession()->DoLootRelease(chest->GetGUID());
    Reward(player, david, QuestId);
    std::cout << "PASS 10679 actual focus, personal blade chest, native item loot and reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    bool loginOpen = false, charOpen = false;
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private blade quest databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool did not open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements did not prepare");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool did not open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements did not prepare");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadQuenching();
        CheckQuenching();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}

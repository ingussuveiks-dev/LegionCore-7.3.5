#define NATIVE_CREATURE_QUEST_LOOT_SUPPORT_ONLY
#include "NativeNetherstormMarkaru.cpp"

namespace
{
constexpr uint32 Opening = 3365;
constexpr uint32 ExtractionQuest = 10226, ExtractorItem = 28547, Mark = 34520, Power = 28548, PowerChest = 183933;

struct ExtractionParty : Group
{
    ExtractionParty(Player& player, Player& member) : Owner(player), Member(member)
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(ExtractionQuest, 0);
        sGroupMgr->AddGroup(this);
        for (auto* participant : {&Owner, &Member})
        {
            MemberSlot slot;
            slot.Guid = participant->GetGUID();
            slot.Class = participant->getClass();
            const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
            participant->SetGroup(this, 0);
        }
    }

    ~ExtractionParty()
    {
        Owner.SetGroup(nullptr);
        Member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(this);
    }

    Player& Owner;
    Player& Member;
};

void LoadExtractionFixture(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    std::string const quests = "(10186,10224,10225,10226,30052)";
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        ShadowQuestLootTable(table, "ID IN" + quests);
    ShadowQuestLootTable("quest_objectives", "QuestID IN" + quests);
    ShadowQuestLootTable("quest_visual_effect", "ID=251645");
    ShadowQuestLootTable("creature", "guid IN(21164,24020) OR (map=530 AND zoneId=3523 AND id IN(18865,18881))");
    ShadowQuestLootTable("creature_queststarter", "quest IN" + quests);
    ShadowQuestLootTable("creature_questender", "quest IN" + quests);
    ShadowQuestLootTable("gameobject_template", "entry=183933");
    ShadowQuestLootTable("gameobject_loot_template", "Entry=20046");
    ShadowQuestLootTable("creature_loot_template", "Entry IN(18864,18865,18881,20498,21322)");
    ShadowQuestLootTable("conditions", "(SourceTypeOrReferenceId=17 AND SourceEntry=34520) OR (SourceTypeOrReferenceId=4 AND SourceEntry=28548)");
    ShadowQuestLootTable("smart_scripts", "source_type=0 AND entryorguid IN(18864,18865,18881,20498,21322)");
    ShadowQuestLootTable("spell_script_names", "spell_id=34520");

    if (migration)
    {
        // The retained database snapshot predates the already released Netherstorm escort delegate.
        ShadowQuestLootTable("creature_template", "entry=20802");
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName='npc_protectorate_demolitionist' WHERE entry=20802");
        ApplyQuestLootMigration(migration);
    }
    auto odds = WorldDatabase.Query("SELECT Chance FROM gameobject_loot_template WHERE Item=28548");
    Require(odds && odds->GetRowCount() == 1 && std::abs(odds->Fetch()[0].GetFloat() - (migration ? 100.0f : 99.4931f)) < 0.00005f,
        "The original or restored power loot chance is required");
    auto combat = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid IN(18865,18881) AND action_param1 IN(36640,36577,35310)");
    Require(combat && combat->Fetch()[0].GetUInt32() == 3, "The original three elemental combat events must remain");
    auto legacy = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid IN(18865,18881) AND (event_param1=34520 OR action_param1=34525)");
    Require(legacy && legacy->Fetch()[0].GetUInt32() == (migration ? 0u : 4u), "The repaired fixture must have only the native aura death callback");
    if (!migration)
        WorldDatabase.DirectExecute("UPDATE gameobject_loot_template SET Chance=100 WHERE Item=28548");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    if (migration)
    {
        sObjectMgr->LoadScriptNames();
        sScriptDataStore->LoadSpellScriptNames();
    }
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (migration)
        AddSC_netherstorm();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (migration)
        sScriptDataStore->ValidateSpellScripts();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() > 0, "The original chest loot must load");
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original elemental loot must load");
    sConditionMgr->LoadConditions();
}

bool OpenLoot(LootPlayer& player, GameObject& source)
{
    MovePlayer(player, source);
    for (uint32 i = 0; i < 40 && source.getLootState() == GO_NOT_READY; ++i)
        source.Update(250);
    if (player.CastSpell(&source, Opening, false) != SPELL_CAST_OK)
        return false;
    Tick(player, 6000);
    return player.GetLootGUID() == source.GetGUID();
}

void ReleaseLoot(LootPlayer& player, GameObject const& source)
{
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

bool TakePower(LootPlayer& player, GameObject& source, bool expectStorage = true)
{
    WorldPackets::Loot::LootResponse response;
    source.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
    auto const found = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& entry) { return entry.Loot.ItemID == Power; });
    if (found == response.Items.end())
        return false;
    Require(found->Quantity == 1, "The original chest must contain a single Elemental Power");
    auto const before = player.GetItemCount(Power);
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({source.loot.GetGUID(), found->LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    Require(player.GetItemCount(Power) == before + (expectStorage ? 1u : 0u),
        "Native storage must award one item when there is space and ignore a repeat");
    return true;
}

void FillInventory(LootPlayer& player)
{
    for (unsigned count = 0; count < 200; ++count)
    {
        ItemPosCountVec destinations;
        auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, 25, 1);
        if (result == EQUIP_ERR_INV_FULL)
            return;
        Require(result == EQUIP_ERR_OK && player.StoreNewItem(destinations, 25, true), "Cannot fill the native inventory");
    }
    throw std::runtime_error("The fixture failed to fill the backpack");
}

GameObject* FindPower(LootPlayer& player)
{
    std::list<GameObject*> globes;
    player.GetGameObjectListWithEntryInGrid(globes, PowerChest, 4.0f);
    globes.remove_if([](GameObject const* globe) { return !globe->isSpawned() || globe->getLootState() == GO_JUST_DEACTIVATED; });
    Require(globes.size() <= 1, "One death must never create two collectible objects");
    return globes.empty() ? nullptr : globes.front();
}

void MarkElemental(LootPlayer& player, Creature& enemy)
{
    MovePlayer(player, enemy);
    WaitForItem(player, Mark);
    UseToTransform(player, enemy, ExtractorItem, Mark);
    Require(enemy.HasAura(Mark, player.GetGUID()) && !FindPower(player),
        "The living elemental must receive the actual item aura before the chest exists");
}

void CheckExtraction(bool baseline)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, 19709, 24020);
    LootPlayer player(Session(), map, 10226001, giver.GetPosition());
    LootPlayer member(Session(), map, 10226002, giver.GetPosition());
    LootPlayer visitor(Session(), map, 10226003, giver.GetPosition());
    for (auto* actor : {&player, &member, &visitor})
    {
        InitializePlayer(*actor, RACE_HUMAN);
        actor->SetLevel(68);
        Accept(*actor, giver, ExtractionQuest);
        Require(actor->GetQuestStatus(ExtractionQuest) == QUEST_STATUS_NONE, "Trep must enforce the original preceding quest");
        actor->SetRewardedQuest(10224);
        Accept(*actor, giver, ExtractionQuest);
        Require(actor->GetItemCount(ExtractorItem) == 1, "Trep must issue the real extractor");
    }

    auto& rumbler = PlacedCreature(map, 18881, 21434);
    MarkElemental(player, rumbler);
    ResearchPet pet(player, map);
    pet.setFaction(player.getFaction());
    Defeat(rumbler, player, pet);
    auto* chest = FindPower(player);
    Require(chest && chest->GetSpellId() == 34525, "The marked elemental death must publish the original spell-created power");
    if (baseline)
    {
        Require(OpenLoot(visitor, *chest) && TakePower(visitor, *chest), "The original shared power allowed an unrelated active player to take it");
        ReleaseLoot(visitor, *chest);
        Abandon(visitor, ExtractionQuest);
        Require(visitor.GetItemCount(Power) == 1, "The original Elemental Power survived abandonment");
        std::cout << "COUNTERFACTUAL original Elemental Power was looted by an unrelated player and survived abandonment\n";
        return;
    }

    Require(!chest->ActivateToQuest(&visitor) && !OpenLoot(visitor, *chest) && chest->getLootState() == GO_READY,
        "An unrelated quest holder must neither activate nor consume the power");
    FillInventory(player);
    Require(chest->ActivateToQuest(&player) && OpenLoot(player, *chest), "The extractor's owner can open the same power");
    Require(TakePower(player, *chest, false), "A full backpack must leave the genuine item in its original chest");
    ReleaseLoot(player, *chest);
    auto* filler = player.GetItemByEntry(25);
    Require(filler, "A backpack slot must be available to free after the inventory error");
    player.DestroyItem(filler->GetBagSlot(), filler->GetSlot(), true);
    Require(OpenLoot(player, *chest) && TakePower(player, *chest), "Closing the window must preserve the item for another attempt");
    ReleaseLoot(player, *chest);
    player.DestroyItemCount(25, player.GetItemCount(25), true);
    Abandon(player, ExtractionQuest);
    Require(!player.HasItemCount(Power, 1, true), "Abandonment must remove the partial stack");
    Accept(player, giver, ExtractionQuest);

    auto& cancelled = PlacedCreature(map, 18865, 21201);
    MarkElemental(player, cancelled);
    Abandon(player, ExtractionQuest);
    Accept(player, giver, ExtractionQuest);
    MovePlayer(player, cancelled);
    Defeat(cancelled, player, player);
    Require(!FindPower(player), "A stale mark from an abandoned attempt cannot generate a chest after reacceptance");

    auto& unmarked = PlacedCreature(map, 18865, 21202);
    MovePlayer(player, unmarked);
    Defeat(unmarked, player, player);
    Require(!FindPower(player), "A one-hit kill of an unmarked elemental must not create power");
    auto& dispelled = PlacedCreature(map, 18865, 21203);
    MarkElemental(player, dispelled);
    dispelled.RemoveAurasDueToSpell(Mark);
    Defeat(dispelled, player, player);
    Require(!FindPower(player), "A mark removed while the elemental lives must not generate power at death");

    auto& previous = PlacedCreature(map, 18865, 21208);
    MarkElemental(player, previous);
    Defeat(previous, player, player);
    auto* oldChest = FindPower(player);
    Require(oldChest && OpenLoot(player, *oldChest), "An accepted attempt must have its original open chest before cancellation");
    Abandon(player, ExtractionQuest);
    Accept(player, giver, ExtractionQuest);
    Require(!OpenLoot(player, *oldChest) && player.GetItemCount(Power) == 0,
        "Reacceptance must never reopen the previous attempt's unclaimed power");

    {
        ExtractionParty party(player, member);
        auto& grouped = PlacedCreature(map, 18881, 21435);
        MovePlayer(member, grouped);
        MarkElemental(player, grouped);
        Defeat(grouped, player, member);
        auto* shared = FindPower(player);
        Require(shared && shared->ActivateToQuest(&member) && OpenLoot(player, *shared), "An eligible party finisher must share the native cache");
        ReleaseLoot(player, *shared);
        Require(OpenLoot(member, *shared) && TakePower(member, *shared), "A rightful party member may collect the existing item");
        ReleaseLoot(member, *shared);
        Require(!FindPower(player) && player.GetItemCount(Power) == 0, "The party chest supplies one shared item total");
    }

    uint32 count = 0;
    for (auto const& [entry, spawn] : {std::pair{18865u,21204u}, {18881u,21436u}, {18865u,21205u},
        {18881u,21437u}, {18865u,21206u}})
    {
        auto& enemy = PlacedCreature(map, entry, spawn);
        MarkElemental(player, enemy);
        Defeat(enemy, player, player);
        auto* power = FindPower(player);
        Require(power && OpenLoot(player, *power) && TakePower(player, *power), "Each marked original elemental must award one power");
        ReleaseLoot(player, *power);
        Require(player.GetItemCount(Power) == ++count, "Only genuine item storage credits the objective");
    }
    Require(player.GetQuestStatus(ExtractionQuest) == QUEST_STATUS_COMPLETE, "The fifth stored item must complete the original quest");
    Reward(player, giver, ExtractionQuest);
    Require(!player.HasItemCount(Power, 1, true) && !player.HasItemCount(ExtractorItem, 1, true),
        "Trep's reward must consume the five items and the provided extractor");
    std::cout << "PASS Elemental Power from both elementals, pet and group kills, current attempts, retry and native reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = EXIT_SUCCESS;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private quest databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        LoadGameObjectModelList(argv[2]);
        GameTime::UpdateGameTimers();
        sWorld->setRate(RATE_DROP_ITEM_POOR, 1.0f);
        sWorld->setRate(RATE_DROP_ITEM_NORMAL, 1.0f);
        sWorld->setRate(RATE_DROP_ZONE_LOOT, 1.0f);
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, sConfigMgr->GetFloatDefault("MaxGroupXPDistance", 74.0f));
        auto migration = std::getenv("LEGION_NETHERSTORM_EXTRACTION_MIGRATION");
        LoadExtractionFixture(migration);
        CheckExtraction(migration == nullptr);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    CharacterDatabase.Close(); LoginDatabase.Close(); HotfixDatabase.Close(); WorldDatabase.Close();
    return status;
}

#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_icecrown();
void AddSC_quest_spell_scripts();

namespace
{
constexpr uint32 IcecrownMap = 571, TinctureQuest = 12813, TinctureItem = 40587, TinctureSpell = 52741;

void LoadScalps()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12640,12659,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(12659,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND "
        "guid IN(47502,57657,57658,57664,57665,57666,57667,57668,57671,57672,57674)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=12659");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=12659");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=17 AND SourceEntry=52090");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=28600");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=52090");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0,NextQuestID=0 WHERE ID=12640");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=12640");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_quest_spell_scripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original Headhunter loot must load");
}

void LoadTincture()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12813,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12813,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(67364,64628,66047,66048,66049,66063,66064,66065,66156,66157,66158)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=12813");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=12813");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=17 AND SourceEntry=52741");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(29329,29330,29333,29338)");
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
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (!sConfigMgr->GetBoolDefault("NativeDarkmenderTincture.Original", false))
        AddSC_icecrown();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sConditionMgr->LoadConditions();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Onslaught loot must load");
}

void UseCorpseItem(LootPlayer& player, Creature& target, uint32 itemId, uint32 spellId)
{
    MovePlayer(player, target);
    player.SetOrientation(player.GetAngle(&target));
    WaitForItem(player, spellId);
    Item* item = player.GetItemByEntry(itemId);
    auto info = sSpellMgr->GetSpellInfo(spellId);
    Require(item && item->IsInWorld() && info, "The original corpse item must be usable");
    // Fixture relocation can notify the entire grid at once. Begin each
    // challenge before its melee exchange, with ordinary combat ended.
    player.CombatStopWithPets(true);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
    target.Update(100);
}

void UseTincture(LootPlayer& player, Creature& target)
{
    UseCorpseItem(player, target, TinctureItem, TinctureSpell);
}

void Defeat(LootPlayer& player, Creature& combatant, bool petKill)
{
    MovePlayer(player, combatant);
    if (petKill)
    {
        ResearchPet pet(player, *player.GetMap());
        pet.setFaction(player.getFaction());
        pet.DealDamage(&combatant, std::max(combatant.GetHealth(), combatant.GetHealth(&pet)));
    }
    else
        player.DealDamage(&combatant, std::max(combatant.GetHealth(), combatant.GetHealth(&player)));
    Tick(player, 150);
    Require(!combatant.IsAlive(), "The test must defeat the original placed actor");
}

void CheckScalps()
{
    constexpr uint32 Quest = 12659, Prior = 12640, Knife = 38731, Scalp = 52090, Credit = 28622, Headhunter = 28600;
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& ahunae = PlacedCreature(map, 28484, 47502);
    LootPlayer player(Session(), map, 12659001, ahunae.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    Accept(player, ahunae, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_NONE, "Ahunae must require the preceding quest");
    player.SetRewardedQuest(Prior);
    Accept(player, ahunae, Quest);
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Knife), "Ahunae must issue the actual knife");
    int32 count = 0;
    for (uint32 spawn : {57657,57658,57664,57665,57666,57667,57668,57671,57672,57674})
    {
        Creature& target = PlacedCreature(map, Headhunter, spawn);
        if (!count)
        {
            UseCorpseItem(player, target, Knife, Scalp);
            Require(target.IsAlive() && !target.IsDespawn() && player.GetQuestObjectiveData(Quest, Credit) == 0,
                "The actual knife must do nothing to a living Headhunter");
        }
        Defeat(player, target, count == 0);
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = target.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse response;
        target.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        for (auto const& drop : response.Items)
            take.Loot.push_back({target.loot.GetGUID(), drop.LootListID});
        if (!take.Loot.empty())
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = target.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        UseCorpseItem(player, target, Knife, Scalp);
        Require(player.GetQuestObjectiveData(Quest, Credit) == ++count,
            "Each real looted Headhunter corpse must provide exactly one scalp objective");
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "Ten actual scalps must complete the original quest");
    Reward(player, ahunae, Quest);
    std::cout << "PASS 12659 real Ahunae offer, native knife, living target denial, pet kill, ten corpse interactions and reward\n";
}

void CheckTincture(bool original)
{
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& setaal = PlacedCreature(map, 29396, 67364);
    LootPlayer player(Session(), map, 12813001, setaal.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    Accept(player, setaal, TinctureQuest);
    Require(player.GetQuestStatus(TinctureQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(TinctureItem),
        "Setaal must offer the original Darkmender's Tincture");
    std::array<std::pair<uint32, uint32>, 10> placements{{
        {29329,66047},{29329,66048},{29329,66049},{29330,66063},{29330,66064},
        {29330,66065},{29333,66156},{29333,66157},{29333,66158},{29338,64628}
    }};
    uint32 count = 0;
    for (auto [entry, spawn] : placements)
    {
        auto& scarlet = PlacedCreature(map, entry, spawn);
        if (!count)
        {
            UseTincture(player, scarlet);
            Require(!player.GetQuestObjectiveData(TinctureQuest, 29398) && !scarlet.FindNearestCreature(29400, 10.0f),
                "A living Scarlet must not be raised");
        }
        Defeat(player, scarlet, count == 0);
        UseTincture(player, scarlet);
        std::list<Creature*> raised;
        scarlet.GetCreatureListWithEntryInGrid(raised, 29400, 10.0f);
        auto const published = std::count_if(raised.begin(), raised.end(), [&](Creature* creature)
        {
            auto summon = creature->ToTempSummon();
            return creature->IsAlive() && summon && summon->GetSummonerGUID() == scarlet.GetGUID();
        });
        if (original)
        {
            Require(published == 0 && !player.GetQuestObjectiveData(TinctureQuest, 29398),
                "The original tincture does not publish a risen Scarlet or grant credit");
            std::cout << "EXPECTED_BROKEN 12813 original corpse use has no native raised Scarlet or credit\n";
            return;
        }

        Require(published == 1 && player.GetQuestObjectiveData(TinctureQuest, 29398) == ++count,
            Trinity::StringFormat("An actual resurrection and one credit are required for Scarlet %u", spawn).c_str());
        if (count == 1)
        {
            UseTincture(player, scarlet);
            Require(player.GetQuestObjectiveData(TinctureQuest, 29398) == 1, "The same Scarlet corpse must not grant duplicate credit");
        }
        player.CombatStopWithPets(true);
    }

    Require(player.GetQuestStatus(TinctureQuest) == QUEST_STATUS_COMPLETE, "Ten real transformations must complete the original daily");
    MovePlayer(player, setaal);
    auto money = player.GetMoney();
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = TinctureQuest;
    reward.QuestGiverGUID = setaal.GetGUID();
    reward.ItemChoiceID = 0;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.IsQuestDailyRewarded(TinctureQuest) && player.GetQuestStatus(TinctureQuest) == QUEST_STATUS_REWARDED &&
        player.GetMoney() > money && !player.HasItemCount(TinctureItem), "Setaal must reward and remove the remaining original tincture");
    std::cout << "PASS 12813 ten real resurrections from all four Scarlet actor types, pet death, duplicate block, and daily reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Darkmender fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{IcecrownMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{IcecrownMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        if (sConfigMgr->GetBoolDefault("NativeScalps.Test", false))
        {
            LoadScalps();
            CheckScalps();
        }
        else
        {
            LoadTincture();
            CheckTincture(sConfigMgr->GetBoolDefault("NativeDarkmenderTincture.Original", false));
        }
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

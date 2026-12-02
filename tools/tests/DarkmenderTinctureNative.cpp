#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_icecrown();

namespace
{
constexpr uint32 IcecrownMap = 571, TinctureQuest = 12813, TinctureItem = 40587, TinctureSpell = 52741;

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

void UseTincture(LootPlayer& player, Creature& target)
{
    MovePlayer(player, target);
    player.SetOrientation(player.GetAngle(&target));
    WaitForItem(player, TinctureSpell);
    Item* item = player.GetItemByEntry(TinctureItem);
    auto info = sSpellMgr->GetSpellInfo(TinctureSpell);
    Require(item && item->IsInWorld() && info, "The original tincture must be usable");
    // Fixture relocation can notify the entire grid at once. Begin each
    // challenge before its melee exchange, with ordinary combat ended.
    player.CombatStopWithPets(true);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = TinctureSpell;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
    target.Update(100);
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
    Require(!combatant.IsAlive(), "The test must defeat the original Scarlet actor");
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
        LoadTincture();
        CheckTincture(sConfigMgr->GetBoolDefault("NativeDarkmenderTincture.Original", false));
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

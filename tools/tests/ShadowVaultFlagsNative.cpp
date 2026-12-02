#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_icecrown();

namespace
{
constexpr uint32 IcecrownMap = 571, HonorQuest = 12939, MarkQuest = 12995;
constexpr uint32 ChallengeFlag = 41372, ChallengeSpell = 21855, EbonBanner = 42480, BannerSpell = 23301;

void LoadShadowVault()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12938,12939,12943,12995,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12938,12939,12943,12995,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND (guid IN(66476,64945) OR guid BETWEEN 65549 AND 65567)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND guid=42663");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12939,12995)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12939,12995)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id=16547");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=30037");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId=17 AND SourceEntry IN(21855,23301)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=12938");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=30037");
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID IN(12938,12943)");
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
    sObjectMgr->LoadGameobjects();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_icecrown();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Original Mjordin loot must load");
}

void UseFlag(LootPlayer& player, Creature& target, uint32 itemId, uint32 spellId, bool targeted)
{
    MovePlayer(player, target);
    player.SetOrientation(player.GetAngle(&target));
    WaitForItem(player, spellId);
    Item* item = player.GetItemByEntry(itemId);
    auto info = sSpellMgr->GetSpellInfo(spellId);
    Require(item && item->IsInWorld() && info, "The original Shadow Vault flag must be usable");
    // Fixture relocation can notify the entire grid at once. Begin each
    // challenge before its melee exchange, with ordinary combat ended.
    if (spellId == ChallengeSpell)
        player.CombatStopWithPets(true);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = spellId;
    if (targeted)
    {
        use.Cast.Target.Flags = TARGET_FLAG_UNIT;
        use.Cast.Target.Unit = target.GetGUID();
    }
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
    Require(!combatant.IsAlive(), "The test must defeat the original Mjordin combatant");
}

void CheckShadowVault(bool original)
{
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& lankral = PlacedCreature(map, 30002, 64945);
    auto& sliver = PlacedCreature(map, 29343, 66476);
    auto& combatant = PlacedCreature(map, 30037, 65549);
    LootPlayer player(Session(), map, 12939001, lankral.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    Accept(player, lankral, HonorQuest);
    Require(player.GetQuestStatus(HonorQuest) == QUEST_STATUS_NONE, "Honor Challenge must require the actual predecessor");
    player.SetRewardedQuest(12938);
    Accept(player, lankral, HonorQuest);
    Require(player.GetQuestStatus(HonorQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(ChallengeFlag), "Lankral must offer the original Challenge Flag");
    Accept(player, sliver, MarkQuest);
    Require(player.GetQuestStatus(MarkQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(EbonBanner), "Sliver must offer the original Ebon Blade Banner");
    UseFlag(player, combatant, ChallengeFlag, ChallengeSpell, false);
    Require(combatant.HasAura(ChallengeSpell), "The original area flag must apply the actual challenge aura");
    Defeat(player, combatant, true);
    UseFlag(player, combatant, EbonBanner, BannerSpell, true);
    auto banner = combatant.FindNearestGameObject(192180, 8.0f);
    if (original)
    {
        Require(banner && !player.GetQuestObjectiveData(HonorQuest, 30038) && !player.GetQuestObjectiveData(MarkQuest, 30220),
            "Native original flags must produce the challenge and banner without their missing credit");
        std::cout << "EXPECTED_BROKEN 12939 actual challenged death and 12995 genuine banner both lack quest credit\n";
        return;
    }
    Require(banner && banner->GetSummonerGUID() == combatant.GetGUID() &&
        player.GetQuestObjectiveData(HonorQuest, 30038) == 1 && player.GetQuestObjectiveData(MarkQuest, 30220) == 1,
        "An actual challenged death and a real banner must produce one individual credit");
    UseFlag(player, combatant, EbonBanner, BannerSpell, true);
    Require(player.GetQuestObjectiveData(MarkQuest, 30220) == 1, "The same corpse cannot grant another planted banner");
    auto& unchallenged = PlacedCreature(map, 30037, 65567);
    UseFlag(player, unchallenged, EbonBanner, BannerSpell, true);
    Require(!unchallenged.FindNearestGameObject(192180, 8.0f), "A live Vrykul must reject the original banner");
    Defeat(player, unchallenged, false);
    Require(player.GetQuestObjectiveData(HonorQuest, 30038) == 1, "An unchallenged native death must give no Honor Challenge credit");
    player.CombatStop(true);
    for (uint32 spawn = 65550; spawn <= 65563; ++spawn)
    {
        auto& next = PlacedCreature(map, 30037, spawn);
        if (spawn <= 65554)
        {
            UseFlag(player, next, ChallengeFlag, ChallengeSpell, false);
            if (!next.HasAura(ChallengeSpell))
            {
                std::list<Creature*> others;
                player.GetCreatureListWithEntryInGrid(others, 30037, 35.0f);
                for (Creature* creature : others)
                    if (creature->IsAlive() && creature->HasAura(ChallengeSpell))
                        std::cout << "Other native challenge target " << creature->GetDBTableGUIDLow() << '\n';
                throw std::runtime_error(Trinity::StringFormat(
                    "Challenge aura was not applied at %u: combat=%u location=%u distance=%f",
                    spawn, unsigned(player.isInCombat()),
                    unsigned(sSpellMgr->GetSpellInfo(ChallengeSpell)->CheckLocation(player.GetMapId(), player.GetZoneId(), player.GetAreaId(), &player)),
                    player.GetDistance(&next)));
            }
        }
        Defeat(player, next, false);
        UseFlag(player, next, EbonBanner, BannerSpell, true);
        Require(player.GetQuestObjectiveData(MarkQuest, 30220) == spawn - 65548 && next.FindNearestGameObject(192180, 8.0f),
            "Each new eligible corpse must receive one native banner and credit");
        player.CombatStop(true);
    }
    Require(player.GetQuestStatus(HonorQuest) == QUEST_STATUS_COMPLETE && player.GetQuestStatus(MarkQuest) == QUEST_STATUS_COMPLETE,
        "Six genuine challenges and fifteen original corpse flags must complete both quests");
    Reward(player, lankral, HonorQuest);
    MovePlayer(player, sliver);
    auto money = player.GetMoney();
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = MarkQuest;
    reward.QuestGiverGUID = sliver.GetGUID();
    reward.ItemChoiceID = 0;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.IsQuestDailyRewarded(MarkQuest) && player.GetQuestStatus(MarkQuest) == QUEST_STATUS_REWARDED &&
        player.GetMoney() > money && !player.HasItemCount(EbonBanner), "Sliver must reward the daily and take its original banner");
    Accept(player, sliver, MarkQuest);
    Require(player.GetQuestStatus(MarkQuest) == QUEST_STATUS_REWARDED && !player.HasItemCount(EbonBanner),
        "The rewarded daily must not be offered again on the same day");
    std::cout << "PASS 12939 six original challenges, pet kill and reward, and 12995 fifteen actual banners, duplicate block and reward\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Shadow Vault fixture databases");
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
        LoadShadowVault();
        CheckShadowVault(sConfigMgr->GetBoolDefault("NativeShadowVaultFlags.Original", false));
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

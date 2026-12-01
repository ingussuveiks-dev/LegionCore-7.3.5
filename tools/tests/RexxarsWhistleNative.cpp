#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_blades_edge_mountains();

namespace
{
constexpr uint32 SpiritQuest = 10714, Whistle = 31128, Call = 38173, Spirit = 22023, Credit = 22383;

void LoadSpirit(bool original)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10709,10714,10783,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10709,10714,10783,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 AND guid IN(30371,31351,32254)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(10714,10783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=10714");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=38173");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(22023,22160,22384)) OR (source_type=9 AND entryorguid=2202300)");
    // End the fixture at the Baron Sablemane offer.
    WorldDatabase.DirectExecute("UPDATE quest_template SET RewardNextQuest=0 WHERE ID=10783");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=10709");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET NextQuestID=0 WHERE ID=10783");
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
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    if (!original)
        AddSC_blades_edge_mountains();
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    sScriptDataStore->LoadSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void BlowWhistle(LootPlayer& player, Map& map, Position destination)
{
    WaitForItem(player, Call);
    auto item = player.GetItemByEntry(Whistle);
    Require(item && item->IsInWorld(), "Spirit needs the genuine quest item");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Call;
    use.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
    use.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, destination};
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, sSpellMgr->GetSpellInfo(Call)->CalcCastTime(&player) + 600);
    (map.*Access(BoreanQueueTag{}))();
}

void CheckSpirit(bool original)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& rexxar = PlacedCreature(map, 21984, 30371);
    LootPlayer player(Session(), map, 10714001, rexxar.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(67);
    Accept(player, rexxar, SpiritQuest);
    Require(player.GetQuestStatus(SpiritQuest) == QUEST_STATUS_NONE, "Current Reunions must precede the whistle");
    player.SetRewardedQuest(10709);
    Accept(player, rexxar, SpiritQuest);
    Require(player.GetQuestStatus(SpiritQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Whistle),
        "Rexxar must provide his original whistle");
    BlowWhistle(player, map, player.GetPosition());
    Require(!player.FindNearestCreature(Spirit, 30.0f), "Away from the Bloodmaul pair the whistle cannot send a spy");
    auto& taskmaster = PlacedCreature(map, 22160, 31351);
    auto& soothsayer = PlacedCreature(map, 22384, 32254);
    Require(taskmaster.IsWithinDistInMap(&soothsayer, 15.0f), "The two genuine Bloodmaul actors must be conversing");
    Position start = taskmaster.GetNearPosition(30.0f, float(M_PI));
    map.PlayerRelocation(&player, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation());
    Require(!taskmaster.isInCombat() && !soothsayer.isInCombat(), "The whistle user must approach outside the ogres' aggro radius");
    auto invoke = [&]() -> Creature* {
        BlowWhistle(player, map, taskmaster.GetPosition());
        return player.FindNearestCreature(Spirit, 35.0f);
    };
    auto bird = invoke();
    std::cout << "CASE whistle can-start-combat=" << sSpellMgr->GetSpellInfo(Call)->CanStartCombat() <<
        " player-combat=" << player.isInCombat() << " taskmaster-combat=" << taskmaster.isInCombat() <<
        " soothsayer-combat=" << soothsayer.isInCombat() << " found-spirit=" << (bird != nullptr) << std::endl;
    Require(bird && bird->ToTempSummon() && bird->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The genuine area cast must summon the player's Spirit");
    if (!original)
    {
        Require(bird->HasQuestObjectScope() && !bird->IsQuestObjectExpired() && !taskmaster.isInCombat() && !player.isInCombat(),
            "The original whistle must bind this quest attempt without pulling the ogres into combat");
        auto cancelled = bird->GetQuestObjectScope().lock();
        Abandon(player, SpiritQuest);
        Require(cancelled && cancelled->Cancelled && !player.HasItemCount(Whistle),
            "Abandonment must cancel the real flight and take back the original item");
        Accept(player, rexxar, SpiritQuest);
        map.PlayerRelocation(&player, start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), start.GetOrientation());
        bird = invoke();
        Require(bird && bird->GetQuestObjectScope().lock() && bird->GetQuestObjectScope().lock() != cancelled &&
            !bird->IsQuestObjectExpired() && !player.GetQuestObjectiveData(SpiritQuest, Credit),
            "Only the new quest attempt may start a fresh flight after cancellation");
        auto current = bird->GetGUID();
        bird = invoke();
        Require(bird && bird->GetGUID() == current, "A second whistle must retain the existing owned Spirit");
    }
    uint32 elapsed = 0;
    while (elapsed < 18000 && !player.GetQuestObjectiveData(SpiritQuest, Credit) && bird->IsInWorld() && !bird->IsDespawn())
    {
        Tick(player, 100);
        bird->Update(100);
        elapsed += 100;
    }
    if (original)
    {
        Require(!player.GetQuestObjectiveData(SpiritQuest, Credit) && !bird->HasQuestObjectScope(), "The original bird must fail to return a credit");
        std::cout << "EXPECTED_BROKEN 10714 the original whistle summoned Spirit but the missing action list stopped the quest\n";
        return;
    }
    std::cout << "CASE spirit credit time=" << elapsed << " distance-to-owner=" << bird->GetDistance(&player) << std::endl;
    Require(elapsed >= 5000 && player.GetQuestObjectiveData(SpiritQuest, Credit) == 1 &&
        player.GetQuestStatus(SpiritQuest) == QUEST_STATUS_COMPLETE && player.HasItemCount(Whistle),
        "Spirit must visit the live ogres, listen, and physically return with exactly one credit");
    Reward(player, rexxar, SpiritQuest);
    Require(!player.HasItemCount(Whistle) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(10783), false),
        "Rexxar must take the whistle and admit Baron Sablemane");
    std::cout << "PASS 10714 original ground-target whistle, spy flight, unique credit, reward and next offer\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Spirit fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeRexxarsWhistle.Original", false);
        LoadSpirit(original);
        CheckSpirit(original);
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

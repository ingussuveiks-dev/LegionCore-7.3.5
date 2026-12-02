#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_blades_edge_mountains();

namespace
{
struct CollectorRoute
{
    uint32 Quest, Previous, Next, Item, Spell, Device, Giver, Spawn;
    Races Race;
};

constexpr CollectorRoute CollectorRoutes[] = {
    {10674,10657,10675,30852,37899,21926,21691,29328,RACE_HUMAN},
    {10859,10853,10865,31668,38862,22333,22312,32048,RACE_ORC}
};
constexpr uint32 Credit = 21929;

void LoadRazaani(bool original)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(10657,10674,10675,10853,10859,10865,30052)",
            table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(10657,10674,10675,10853,10859,10865,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 "
        "AND (guid IN(29328,32048) OR (id IN(20635,20771) AND guid IN(26518,26519,26520,26521,26522,26523,26524,26525,"
        "26893,26894,26895,26896,26897,26898,26899,26900,26901,26902,26903,26904,26905,26906,26907,26908,26909)))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(10674,10675,10859,10865)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(10674,10859)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID IN(10657,10853)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatureTemplateAddons();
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
}

Creature* DropCollector(LootPlayer& player, CollectorRoute const& route)
{
    WaitForItem(player, route.Spell);
    auto item = player.GetItemByEntry(route.Item);
    auto info = sSpellMgr->GetSpellInfo(route.Spell);
    Require(item && item->IsInWorld() && info, "The original collector item and use spell must exist");
    auto location = info->CheckLocation(player.GetMapId(), player.GetZoneId(), player.GetAreaId(), &player);
    std::cout << "CASE collector location quest=" << route.Quest << " zone=" << player.GetZoneId() << " area=" <<
        player.GetAreaId() << " result=" << unsigned(location) << std::endl;
    Require(location == SPELL_CAST_OK, "The original collector must remain restricted to its native Razaan area group");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = route.Spell;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
    return player.FindNearestCreature(route.Device, 30.0f);
}

void CheckCollectors(CollectorRoute const& route, bool original)
{
    Map map(MapId, route.Quest, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.Spawn);
    LootPlayer player(Session(), map, route.Quest * 100, giver.GetPosition());
    InitializePlayer(player, route.Race);
    player.SetLevel(68);
    LootPlayer visitor(Session(), map, route.Quest * 100 + 1, giver.GetPosition());
    InitializePlayer(visitor, route.Race);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original faction prerequisite must gate the offer");
    player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(route.Item),
        "The original questgiver must provide the reusable quest item");
    uint32 count = 0;
    for (uint32 spawn : {26518,26519,26520,26521,26522,26523,26524,26525,26893,26894,26895,26896,26897,
        26898,26899,26900,26901,26902,26903,26904,26905,26906,26907,26908,26909})
    {
        if (count == 15)
            break;
        auto& orb = PlacedCreature(map, spawn < 26893 ? 20635 : 20771, spawn);
        if (!orb.IsAlive() || orb.IsDespawn())
            continue; // An adjacent placement may already have been captured.
        Require(orb.HasAura(32566), "The original living purple orb must retain its authored aura");
        Position pos = orb.GetNearPosition(7.0f, 0.0f);
        pos.SetOrientation(orb.GetAngle(&pos) + float(M_PI));
        map.PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
        auto collector = DropCollector(player, route);
        Require(collector && collector->ToTempSummon() && collector->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
            "The genuine item spell must publish its correct owned device");
        float distance = collector->GetDistance(&orb);
        Require(player.GetQuestObjectiveData(route.Quest, Credit) == count, "Planting alone must not award progress");
        if (!original)
        {
            Require(collector->HasQuestObjectScope() && !collector->IsQuestObjectExpired(), "The device must belong to this quest attempt");
            if (route.Device == 21926)
            {
                auto visual = collector->FindNearestGameObject(185011, 5.0f);
                Require(visual && visual->GetQuestObjectScope().lock() == collector->GetQuestObjectScope().lock() &&
                    visual->CanCollideWith(&player) && !visual->CanCollideWith(&visitor),
                    "The private Light Trap must keep its real model and scope collision to the owner");
            }
        }
        std::list<Creature*> nearbyOrbs;
        collector->GetCreatureListWithEntryInGrid(nearbyOrbs, 20635, 25.0f);
        collector->GetCreatureListWithEntryInGrid(nearbyOrbs, 20771, 25.0f);
        for (uint32 elapsed = 0; elapsed < 7500 && player.GetQuestObjectiveData(route.Quest, Credit) == count; elapsed += 100)
        {
            Tick(player, 100);
            collector->Update(100);
            for (auto nearby : nearbyOrbs)
                nearby->Update(100);
            map.MoveAllCreaturesInMoveList();
        }
        std::cout << "CASE orb quest=" << route.Quest << " spawn=" << spawn << " from=" << distance <<
            " to=" << collector->GetDistance(&orb) << " credit=" << player.GetQuestObjectiveData(route.Quest, Credit) << std::endl;
        if (original)
        {
            Require(player.GetQuestObjectiveData(route.Quest, Credit) == 0 && !collector->HasQuestObjectScope(),
                "The original summon must not advance its orphaned collector");
            std::cout << "EXPECTED_BROKEN " << route.Quest << " the native device appears but never collects the real orb\n";
            return;
        }
        Require(player.GetQuestObjectiveData(route.Quest, Credit) == ++count && player.HasItemCount(route.Item),
            "The real captured orb must award one credit and leave the device item reusable");
        collector->Update(1000);
        for (auto nearby : nearbyOrbs)
            nearby->Update(1000);
        map.RemoveAllObjectsInRemoveList();
    }
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "Fifteen real captures must complete the original objective");
    Reward(player, giver, route.Quest);
    Require(!player.HasItemCount(route.Item) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(route.Next), false),
        "Turn-in must take the quest item and open the next route");
    std::cout << "PASS " << route.Quest << " fifteen real item summons and orb arrivals, turn-in and next offer\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Razaani fixture databases");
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
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeRazaaniOrbs.Original", false);
        LoadRazaani(original);
        for (auto const& route : CollectorRoutes)
            CheckCollectors(route, original);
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

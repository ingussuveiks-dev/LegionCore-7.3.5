#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"
#include "GossipData.h"
#include "GossipDef.h"
#include "MapManager.h"
#include "NPCPackets.h"
#include "PhaseMgr.h"
#include "SmartScriptMgr.h"

struct EmeraldDataPathTag { using Type = std::string World::*; friend Type Access(EmeraldDataPathTag); };
template struct FixtureAccess<EmeraldDataPathTag, &World::m_dataPath>;

namespace
{
constexpr uint32 Moonglade = 1, Northrend = 571, Keeper = 11832, Bridenbrad = 30562;
constexpr uint32 Hope = 13074, Boon = 13075, Acorn = 44790, AcornObject = 192676, Dream = 57413;

struct EmeraldTravelSession
{
    explicit EmeraldTravelSession(WorldSession& owner, Map& source) : Session(owner), Destination(*sMapMgr->CreateBaseMap(Northrend))
    {
        Destination.SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[Northrend];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
        auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
        Require(sessions.emplace(Session.GetAccountId(), WorldSessionPtr(&Session, [](WorldSession*) {})).second,
            "The travel fixture must register its own world session");
        Session.SetMap(&source);
    }

    ~EmeraldTravelSession()
    {
        WorldSessionPtr queued;
        while (Destination.addSessQueue.next(queued))
            queued.reset();
        Destination.m_sessions.erase(Session.GetAccountId());
        const_cast<SessionMap&>(sWorld->GetAllSessions()).erase(Session.GetAccountId());
        Session.SetMap(nullptr);
    }

    WorldSession& Session;
    Map& Destination;
};

void LoadEmeraldRoute()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(13072,13073,13074,13075,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID=13072");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(13072,13073,13074,13075,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(1070,131932)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map IN(1,571)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1 AND id=192676");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13074,13075)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(13074,13075)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=11832 AND source_type=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=14198");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=10215");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=10215");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId IN(14,15) AND SourceGroup=10215) OR (SourceTypeOrReferenceId=18 AND SourceGroup=32788)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=32788");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN(57539,57541)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=25756");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    if (WorldDatabase.Query("SELECT 1 FROM gameobject LIMIT 1"))
        sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadNPCSpellClickSpells();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original acorn loot did not load");
    sConditionMgr->LoadConditions();
}

void Visit(LootPlayer& player, uint32 area)
{
    player.UpdateZone(493, area);
    player.GetPhaseMgr().Update();
}

void TalkToKeeper(LootPlayer& player, Creature& keeper)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = keeper.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void SelectKeeperOption(LootPlayer& player, Creature& keeper, uint32 index)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = keeper.GetGUID();
    select.GossipID = 10215;
    select.GossipIndex = index;
    player.GetSession()->HandleGossipSelectOption(select);
    for (uint32 elapsed = 0; elapsed < 2000; elapsed += 10)
        keeper.Unit::Update(10);
    Tick(player, 2000);
    player.GetPhaseMgr().Update();
}

void CheckEmeraldRoute(bool baseline)
{
    Map map(Moonglade, 300, 0, DIFFICULTY_NONE);
    Creature& keeper = PlacedCreature(map, Keeper, 1070);
    LootPlayer player(Session(), map, 74, keeper.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(70);
    Visit(player, 2362);
    TalkToKeeper(player, keeper);
    Require(player.PlayerTalkClass->GetGossipMenu().Empty() && !player.HasAura(Dream), "The Dream gossip must remain locked before acceptance");
    player.SetRewardedQuest(13073);
    Accept(player, keeper, Hope);
    for (uint32 elapsed = 0; elapsed < 3000; elapsed += 10)
        keeper.Unit::Update(10);
    Tick(player, 3000);
    player.GetPhaseMgr().Update();
    Require(player.GetQuestStatus(Hope) == QUEST_STATUS_INCOMPLETE && player.HasAura(Dream) && player.GetPhaseMask() == 2,
        "Keeper Remulos must cast the actual Fitful Dream when accepting the original quest");
    if (baseline)
    {
        Require(!sObjectMgr->GetGOData(480330) && !player.FindNearestGameObject(AcornObject, 150.0f),
            "Expected pre-repair failure: the genuine Dream contains no loot source");
        std::cout << "PASS counterfactual: Fitful Dream is active and contains no Emerald Acorns\n";
        return;
    }
    Visit(player, 493);
    Require(!player.HasAura(Dream) && player.GetPhaseMask() == 1 && keeper.InSamePhase(&player),
        "Leaving the shrine must remove the actual area-limited phase");
    Visit(player, 2362);
    Require(!player.HasAura(Dream), "Walking back must leave control of re-entry with the original gossip");
    TalkToKeeper(player, keeper);
    Require(!player.PlayerTalkClass->GetGossipMenu().Empty(), "Keeper Remulos must offer the retry while the quest is active");
    SelectKeeperOption(player, keeper, 0);
    Require(player.HasAura(Dream) && player.GetPhaseMask() == 2, "The received gossip selection must re-enter the Dream");
    for (uint32 spawn = 480330; spawn <= 480337 && player.GetItemCount(Acorn) < 3; ++spawn)
    {
        auto& acorn = PlacedObject(map, spawn);
        Require(acorn.GetEntry() == AcornObject && acorn.InSamePhase(&player), "The original node must be in the Dream phase");
        map.PlayerRelocation(&player, acorn.GetPositionX(), acorn.GetPositionY(), acorn.GetPositionZ(), acorn.GetOrientation());
        Visit(player, 2362);
        for (uint32 elapsed = 0; acorn.getLootState() == GO_NOT_READY && elapsed < 20000; elapsed += 500)
            acorn.Update(500);
        Require(player.CastSpell(&acorn, 3365, false) == SPELL_CAST_OK, "The genuine acorn must accept its native Opening spell");
        Tick(player, 6000);
        Require(player.GetLootGUID() == acorn.GetGUID() && acorn.getLootState() == GO_ACTIVATED, "The actual acorn chest must open");
        WorldPackets::Loot::LootResponse response;
        acorn.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        if (!response.Items.empty())
        {
            auto const& item = response.Items.front();
            Require(response.Items.size() == 1 && item.Loot.ItemID == Acorn, "The original source yielded the wrong item");
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.emplace_back(acorn.loot.GetGUID(), item.LootListID);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
        player.GetSession()->DoLootRelease(acorn.GetGUID());
    }
    Require(player.GetItemCount(Acorn) == 3 && player.GetQuestStatus(Hope) == QUEST_STATUS_COMPLETE,
        "Three genuine acorns must complete the original collection quest");
    Visit(player, 493);
    Reward(player, keeper, Hope);
    Require(!player.HasItemCount(Acorn), "The first quest must consume the three collected acorns");
    Accept(player, keeper, Boon);
    Item* acorn = player.GetItemByEntry(Acorn);
    Require(acorn && player.GetItemCount(Acorn) == 1 && player.GetQuestStatus(Boon) == QUEST_STATUS_COMPLETE,
        "Keeper Remulos must issue the separate original delivery acorn");
    auto const itemGuid = acorn->GetGUID();
    TalkToKeeper(player, keeper);
    SelectKeeperOption(player, keeper, 1);
    Creature* portal = player.FindNearestCreature(32788, 30.0f);
    Require(portal && portal->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK),
        "Keeper Remulos must provide the original usable portal after the delivery offer");
    LootPlayer visitor(Session(), map, 73, portal->GetPosition());
    InitializePlayer(visitor, RACE_HUMAN);
    visitor.SetLevel(70);
    Require(!portal->HandleSpellClick(&visitor) && !visitor.HasPendingTeleport(), "The portal must reject a visitor without the delivery quest");
    MovePlayer(player, *portal);
    if (sConfigMgr->GetBoolDefault("NativeEmeraldAcorn.PortalBaseline", false))
    {
        Require(!portal->HandleSpellClick(&player) && !player.HasPendingTeleport(),
            "Expected pre-repair failure: the portal rejects COMPLETE after Remulos issues the delivery acorn");
        std::cout << "PASS counterfactual: native return portal rejects the valid completed delivery log\n";
        return;
    }
    auto const* travel = sSpellMgr->GetSpellInfo(57539);
    for (uint32 elapsed = 0; elapsed < 7500 && (player.HasSpellCooldown(travel->Id) || player.GetGlobalCooldownMgr().HasGlobalCooldown(travel)); elapsed += 50)
    {
        Sleep(50);
        GameTime::UpdateGameTimers();
        Tick(player, 50);
    }
    EmeraldTravelSession session(*player.GetSession(), map);
    Require(portal->HandleSpellClick(&player), "The original portal must accept its eligible owner");
    Tick(player, travel->CalcCastTime(&player) + 600);
    Require(player.IsBeingTeleportedFar() && player.GetTeleportDest().GetMapId() == Northrend && !player.IsInWorld(),
        Trinity::StringFormat("The portal must transfer to Northrend (far %u, world %u, destination %u)",
            unsigned(player.IsBeingTeleportedFar()), unsigned(player.IsInWorld()),
            player.GetTeleportDest().GetMapId()).c_str());
    player.GetSession()->HandleWorldPortAck();
    Require(player.IsInWorld() && player.GetMapId() == Northrend && player.GetItemByEntry(Acorn) && player.GetItemByEntry(Acorn)->GetGUID() == itemGuid,
        "The actual worldport ACK must carry the same delivery acorn to Northrend");
    auto& receiver = PlacedCreature(*player.GetMap(), Bridenbrad, 131932);
    Reward(player, receiver, Boon);
    std::cout << "PASS 13074/13075 actual Dream, phased gathering, two rewards, distinct delivery item and native portal acknowledgement\n";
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
        sWorld->*Access(EmeraldDataPathTag{}) = argv[2];
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Emerald Acorn fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool did not open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements did not prepare");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool did not open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements did not prepare");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Moonglade,{}},{Northrend,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Moonglade,{}},{Northrend,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadEmeraldRoute();
        CheckEmeraldRoute(sConfigMgr->GetBoolDefault("NativeEmeraldAcorn.Baseline", false));
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    sMapMgr->UnloadAll();
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}

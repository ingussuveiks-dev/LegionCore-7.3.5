#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ConversationData.h"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "MapManager.h"
#include "MovementPackets.h"
#include "Conversation.h"
#include "CharacterPackets.h"
#include "SmartScriptMgr.h"

namespace
{
constexpr uint32 SourceMap = 1220, MemoryMap = 1515, Quest = 39983;
constexpr uint32 Ebonhorn = 98825, EbonhornSpawn = 340652, Menu = 18912;

void LoadHuln()
{
    LoadBarrensQuests(
#include "NativeHulnArrival.inc"
        , 12, 48079);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=340652 OR (map=1515 AND id IN(97796,97891))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN (39983,40112)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=39983");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId IN(7731,7838)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN (98825,97891)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN (98825,97891)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId IN(14,15) AND SourceGroup=18912) OR (SourceTypeOrReferenceId=23 AND SourceGroup IN(7731,7838))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE area=7838");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=193751");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=18912");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=18912");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=26755");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE instance_template AS SELECT * FROM legion_world.instance_template WHERE map=1515");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_data AS SELECT * FROM legion_world.conversation_data WHERE entry IN (1168,2218)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_creature AS SELECT * FROM legion_world.conversation_creature WHERE entry IN (1168,2218)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conversation_actor AS SELECT * FROM legion_world.conversation_actor WHERE entry IN (1168,2218)");
    if (!sConfigMgr->GetBoolDefault("NativeHulnArrival.Baseline", false))
        WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end=0 WHERE area=7838 AND spell=201964 AND quest_start=39983 AND quest_end=39983 AND quest_start_status=8 AND quest_end_status=67");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadInstanceTemplate();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConversationDataStore->LoadConversationData();
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellTargetPositions();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{SourceMap,{}},{MemoryMap,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{SourceMap,{}},{MemoryMap,{}}});
}

struct HulnTravel
{
    HulnTravel(WorldSession& session, Map& source) : Session(session), Destination(*sMapMgr->CreateBaseMap(MemoryMap))
    {
        Destination.SetMapStop();
        auto*& thread = sMapMgr->_mapThreads[MemoryMap];
        if (thread && thread->joinable())
            thread->join();
        delete thread;
        thread = nullptr;
        auto& sessions = const_cast<SessionMap&>(sWorld->GetAllSessions());
        Require(sessions.emplace(Session.GetAccountId(), WorldSessionPtr(&Session, [](WorldSession*) {})).second,
            "The test world session was not registered");
        Session.SetMap(&source);
    }

    ~HulnTravel()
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

struct FlashbackPet : LootPet
{
    FlashbackPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void CheckHuln()
{
    LoadHuln();
    Map source(SourceMap, 0, 0, DIFFICULTY_NONE);
    source.LoadGrid(4057.21f, 4320.37f);
    auto ebonhorn = source.GetCreature(ObjectGuid::Create<HighGuid::Creature>(SourceMap, Ebonhorn, EbonhornSpawn));
    Require(ebonhorn && ebonhorn->hasQuest(Quest) && ebonhorn->AI(), "Original Ebonhorn is absent");
    LootPlayer player(KeepSession(source, "Huln flashback player"), source, Quest + 1, ebonhorn->GetPosition());
    auto const race = uint8(sConfigMgr->GetIntDefault("NativeHulnArrival.Race", RACE_TAUREN));
    PrepareVisitor(player, race);
    player.SetLevel(100);
    player.SetRewardedQuest(40520);
    player.GetPhaseMgr().NotifyStoresReloaded();
    Advance(player, 400);
    Accept(player, *ebonhorn, Quest);
    Require(player.IsActiveQuest(Quest), "Ebonhorn did not admit the story after its prerequisite");
    player.PrepareGossipMenu(ebonhorn, Menu, true);
    Require(player.PlayerTalkClass->GetGossipMenu().GetItem(0), "Ebonhorn has no flashback choice");
    player.SendPreparedGossip(ebonhorn);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = ebonhorn->GetGUID();
    select.GossipID = Menu;
    select.GossipIndex = 0;
    HulnTravel worldport(*player.GetSession(), source);
    player.GetSession()->HandleGossipSelectOption(select);
    Advance(player, 3500);
    Require(player.HasPendingTeleport() && player.GetTeleportDest().GetMapId() == MemoryMap &&
        player.GetQuestObjectiveData(Quest, Ebonhorn) == 1, "The original gossip did not register the story and request a flashback transfer");
    auto* conversationGuid = sObjectMgr->GetGenerator<HighGuid::Conversation>();
    auto const firstConversation = conversationGuid->GetNextAfterMaxUsed();
    WorldPackets::Movement::WorldPortResponse arrival{WorldPacket(CMSG_WORLD_PORT_RESPONSE)};
    player.GetSession()->HandleWorldPortResponse(arrival);
    WorldPackets::Character::LoadingScreenNotify loaded{WorldPacket(CMSG_LOADING_SCREEN_NOTIFY)};
    loaded.MapID = MemoryMap;
    loaded.Showing = false;
    player.GetSession()->HandleLoadScreenOpcode(loaded);
    Require(player.IsInWorld() && player.GetMapId() == MemoryMap && !player.HasPendingTeleport(), "The client arrival packet did not publish the real flashback map");
    auto& memory = *player.GetMap();
    if (player.GetCurrentZoneID() != 7838 || player.GetAreaId() != 7838)
        player.UpdateZone(7838, 7838);
    player.GetPhaseMgr().NotifyStoresReloaded();
    Advance(player, 600);

    Require(player.HasAura(193750), "The admitted flashback did not apply the original Huln form");
    bool const baseline = sConfigMgr->GetBoolDefault("NativeHulnArrival.Baseline", false);
    uint32 published = 0;
    Conversation* ownIntroduction = nullptr;
    for (auto guid = firstConversation; guid < conversationGuid->GetNextAfterMaxUsed(); ++guid)
        if (auto* conversation = ObjectAccessor::GetConversation(player, ObjectGuid::Create<HighGuid::Conversation>(MemoryMap, 1168, guid));
            conversation && conversation->IsInWorld() && conversation->IsInPersonnalVisibilityList(player.GetGUID()))
        {
            ownIntroduction = conversation;
            ++published;
        }
    Require(published == (baseline ? 0u : 1u), "The original Ebonhorn arrival conversation did not match the quest area and status");
    auto const afterIntroduction = conversationGuid->GetNextAfterMaxUsed();
    player.UpdateAreaDependentAuras(7838);
    Advance(player, 200);
    Require(conversationGuid->GetNextAfterMaxUsed() == afterIntroduction, "Refreshing the area replayed the same present introduction");
    auto rows = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z FROM creature WHERE map=1515 AND id=97796 ORDER BY guid");
    Require(bool(rows), "No original flashback demons found");
    uint32 counted = 0;
    do
    {
        auto fields = rows->Fetch();
        memory.LoadGrid(fields[1].GetFloat(), fields[2].GetFloat());
        auto enemy = memory.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MemoryMap, 97796, fields[0].GetUInt64()));
        if (!enemy || !enemy->IsAlive() || !player.InSamePhase(enemy))
            continue;
        Move(player, enemy->GetPosition());
        if (counted == 24 && race == RACE_HUMAN)
        {
            FlashbackPet pet(player, memory);
            pet.DealDamage(enemy, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }
        else
            player.DealDamage(enemy, 1000000000, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Require(enemy->isDead(false), "An original flashback demon survived the native damage path");
        Advance(player, 100);
        Require(player.GetQuestObjectiveData(Quest, 97796) == ++counted, "One native phase-eligible death did not register exactly once");
        if (counted == 1 && ownIntroduction)
        {
            ownIntroduction->Remove();
            memory.RemoveAllObjectsInRemoveList();
            player.UpdateAreaDependentAuras(7838);
            Advance(player, 200);
            Require(conversationGuid->GetNextAfterMaxUsed() == afterIntroduction, "A completed combat objective replayed an expired arrival conversation");
        }
    } while (counted < 25 && rows->NextRow());
    Require(counted == 25 && player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "The 25 actual kills did not complete the flashback objective");
    memory.LoadGrid(3935.03f, -4996.42f);
    auto unng = memory.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MemoryMap, 97891, 14641414));
    Require(unng && unng->hasInvolvedQuest(Quest) && player.InSamePhase(unng), "Unng Ak, the original flashback quest ender, did not load");
    Move(player, unng->GetPosition());
    Reward(player, *unng, Quest);
    Require(player.GetQuestRewardStatus(Quest) && unng->hasQuest(40112), "Unng Ak did not reward the quest and publish Malorne's Favored");
    Accept(player, *unng, 40112);
    Advance(player, 400);
    Require(player.IsActiveQuest(40112), "Unng Ak did not accept the next flashback quest");
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: the impossible area masks hid the arrival conversation without removing the native combat route\n";
    std::cout << "PASS Huln original Ebonhorn gossip, flashback arrival, 25 actual deaths, Unng Ak's reward and the next quest for race " << unsigned(race) << '\n';
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHuln, false); }
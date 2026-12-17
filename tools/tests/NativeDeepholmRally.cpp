#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "GameTime.h"
#include <chrono>
#include <thread>

void AddSC_deepholm_earthen_ring();

namespace
{
constexpr uint32 MapId = 646, Rallying = 26827, Prerequisite = 26752, Next = 26828, Credit = 44133;
constexpr uint32 WestMenu = 11872, EastMenu = 11873;

Creature* DeepholmActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    if (!spawn || spawn->id != entry || spawn->mapid != MapId)
        return nullptr;
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
}

void Open(LootPlayer& player, Creature& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Select(LootPlayer& player, Creature& actor, uint32 menu, uint32 index = 0)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = menu;
    select.GossipIndex = index;
    player.GetSession()->HandleGossipSelectOption(select);
}

void OpenFromNearby(LootPlayer& player, Creature& actor, uint32 menu)
{
    Move(player, actor.GetPosition());
    Open(player, actor);
    auto const& gossip = player.PlayerTalkClass->GetGossipMenu();
    Require(gossip.GetMenuId() == menu && gossip.GetItem(0) && gossip.GetItem(0)->Sender == actor.GetGUIDLow(),
        "A named recruit did not open its localized option");
}

void Recruit(LootPlayer& player, Creature& actor, uint32 menu, int32 total)
{
    OpenFromNearby(player, actor, menu);
    Select(player, actor, menu);
    Require(player.GetQuestObjectiveData(Rallying, Credit) == total && !actor.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP),
        "A real choice did not grant one tally and consume the current availability");
}

void CheckRally()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26752,26827,26828)");
    LoadBarrensQuests(sql.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN "
        "(154607,154611,156852,156853,156851,156899,14620019,14620020,156849,157104,156159,156883)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(26752,26827,26828)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(26752,26827,26828)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID=16635");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(11872,11873)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(11872,11873)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_deepholm_earthen_ring();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146900000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sAchievementMgr->LoadCriteriaList();
    std::unordered_map<uint32, std::vector<uint32>> maps{{MapId,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    auto map = std::make_unique<Map>(MapId, 322, 0, DIFFICULTY_NONE);
    auto torunscar = DeepholmActor(*map, 43809, 154611);
    auto maruut = DeepholmActor(*map, 43065, 154607);
    Require(torunscar && maruut, "The original acceptance or turn-in actor is missing");
    LootPlayer alliance(KeepSession(*map, "Temple Alliance"), *map, 81, torunscar->GetPosition());
    LootPlayer horde(KeepSession(*map, "Temple Horde"), *map, 82, torunscar->GetPosition());
    LootPlayer visitor(KeepSession(*map, "Temple visitor"), *map, 83, torunscar->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(visitor, RACE_HUMAN);
    for (auto player : {&alliance, &horde, &visitor})
        player->SetLevel(90);
    for (auto player : {&alliance, &horde})
    {
        Accept(*player, *torunscar, Rallying);
        Require(!player->IsActiveQuest(Rallying), "The audience prerequisite was skipped");
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(Prerequisite);
        Accept(*player, *torunscar, Rallying);
        Require(player->IsActiveQuest(Rallying), "Torunscar did not offer the original quest");
    }

    auto yuldris = DeepholmActor(*map, 45034, 156852);
    auto lorvarius = DeepholmActor(*map, 43836, 14620019);
    Require(yuldris, "The already present chamber shaman was lost");
    if (baseline)
    {
        Move(alliance, yuldris->GetPosition());
        Open(alliance, *yuldris);
        Select(alliance, *yuldris, WestMenu);
        Require(!alliance.GetQuestObjectiveData(Rallying, Credit) && !yuldris->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && !lorvarius,
            "The original disconnected menu and absent recruit were not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: both factions accepted; neither the chamber gossip nor original Lorvarius was available\n";
        return;
    }

    auto tharm = DeepholmActor(*map, 44631, 156853);
    auto tawn = DeepholmActor(*map, 44634, 156851);
    auto jalara = DeepholmActor(*map, 44633, 14620020);
    auto mylra = DeepholmActor(*map, 44642, 156849);
    auto mariah = DeepholmActor(*map, 44678, 157104);
    auto yevaa = DeepholmActor(*map, 44676, 156159);
    auto alternateYuldris = DeepholmActor(*map, 45034, 156883);
    auto laterJalara = DeepholmActor(*map, 45038, 156899);
    Require(lorvarius && tharm && tawn && jalara && mylra && mariah && yevaa && alternateYuldris && laterJalara &&
        !laterJalara->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP) && !visitor.canSeeOrDetect(jalara),
        "The original named actors or same-template placement were missing");
    Move(visitor, yuldris->GetPosition());
    Open(visitor, *yuldris);
    Require(visitor.PlayerTalkClass->GetGossipMenu().Empty(), "An ineligible visitor saw a recruitment option");
    Move(alliance, alternateYuldris->GetPosition());
    Open(alliance, *alternateYuldris);
    Require(alliance.PlayerTalkClass->GetGossipMenu().Empty(), "Another placement of the same creature was recruited");
    OpenFromNearby(alliance, *yuldris, WestMenu);
    Select(alliance, *yuldris, EastMenu);
    Select(alliance, *yuldris, WestMenu, 1);
    Require(!alliance.GetQuestObjectiveData(Rallying, Credit), "An invalid menu or index awarded a tally");
    Move(alliance, tharm->GetPosition());
    Select(alliance, *tharm, WestMenu);
    Require(!alliance.GetQuestObjectiveData(Rallying, Credit), "A different shaman consumed an open gossip option");
    OpenFromNearby(horde, *yuldris, WestMenu);
    Recruit(alliance, *yuldris, WestMenu, 1);
    Select(alliance, *yuldris, WestMenu);
    Select(horde, *yuldris, WestMenu);
    Require(alliance.GetQuestObjectiveData(Rallying, Credit) == 1 && !horde.GetQuestObjectiveData(Rallying, Credit),
        "The same availability was taken twice");

    yuldris->Update(2000);
    Require(!yuldris->IsAlive(), "The recruited shaman did not leave");
    Recruit(alliance, *lorvarius, WestMenu, 2);
    Recruit(alliance, *tharm, WestMenu, 3);
    tharm->Update(2000);
    Recruit(alliance, *tawn, WestMenu, 4);
    Recruit(alliance, *jalara, WestMenu, 5);
    Require(alliance.GetQuestStatus(Rallying) == QUEST_STATUS_COMPLETE, "The fifth recruit did not complete the objective");
    Move(alliance, mylra->GetPosition());
    Open(alliance, *mylra);
    Require(alliance.PlayerTalkClass->GetGossipMenu().Empty(), "The completed objective still admitted a recruit");
    Recruit(horde, *mylra, EastMenu, 1);
    Recruit(horde, *mariah, EastMenu, 2);
    Recruit(horde, *yevaa, EastMenu, 3);

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(36);
    auto available = [](Creature const& actor)
    {
        return actor.IsAlive() && actor.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
    };
    while ((!available(*yuldris) || !available(*tharm)) && std::chrono::steady_clock::now() < deadline)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        GameTime::UpdateGameTimers();
        yuldris->Update(200);
        tharm->Update(200);
    }
    Require(available(*yuldris) && available(*tharm), "The recruited shamans did not reopen their gossip after returning");
    Recruit(horde, *yuldris, WestMenu, 4);
    Recruit(horde, *tharm, WestMenu, 5);
    for (auto player : {&alliance, &horde})
    {
        Move(*player, maruut->GetPosition());
        Reward(*player, *maruut, Rallying);
        Accept(*player, *maruut, Next);
        Require(player->GetQuestRewardStatus(Rallying) && player->IsActiveQuest(Next), "The original reward or next quest handoff failed");
    }
    std::cout << "PASS both rooms and factions, NPC availability, actual return, five credits, turn-in and follow-up\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRally, false); }

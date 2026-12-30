#define FINAL_ASSAULT_NATIVE_SUPPORT_ONLY
#include "NativeFinalAssault.cpp"
#undef FINAL_ASSAULT_NATIVE_SUPPORT_ONLY

#include "CreatureAIRegistry.h"
#include "CookingTheBooks.h"
#include "DraenorRingBlessing.h"
#include "ScenePackets.h"

namespace DraenorRingBlessing { void AddSC_draenor_ring_blessing(); }

struct BlessingScenesTag { using Type = std::unordered_map<uint32, uint32> Player::*; friend Type Access(BlessingScenesTag); };
template struct FixtureAccess<BlessingScenesTag, &Player::m_sceneInstanceID>;

namespace
{
using DraenorRingBlessing::Route;
using namespace DraenorRingBlessing;
using namespace DraenorShipwright;

void LoadRingBlessing(bool fixed)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature (PRIMARY KEY(guid)) SELECT * FROM legion_world.creature WHERE guid IN(25394107,25394108,25394251,25394252,25394253,25394254)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter (PRIMARY KEY(id,quest)) SELECT * FROM legion_world.creature_queststarter WHERE quest IN(37839,37840,37841,39003,39004,39697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(37839,37840,39004)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template SELECT * FROM legion_world.quest_template WHERE ID IN(37839,37840,37841,38259,38574,39003,39004,39697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(37839,37840,37841,38259,38574,39003,39004,39697)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(37839,37840,39004)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene (PRIMARY KEY(SceneScriptPackageID,MiscValue)) SELECT * FROM legion_world.spell_scene WHERE MiscValue IN(1003,1004,1006,1007)");
    for (auto const* name : {"creature", "creature_template", "creature_queststarter", "creature_questender", "quest_template",
        "quest_objectives", "conditions", "spell_scene"})
    {
        auto table = WorldDatabase.PQuery("SHOW CREATE TABLE %s", name);
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Ring test writes require private world shadows");
    }
    ApplyMigration(std::getenv("LEGION_FINAL_ASSAULT_UPDATE"));
    ApplyMigration(std::getenv("LEGION_DARKNESS_INCARNATE_UPDATE"));
    if (fixed)
        ApplyMigration(std::getenv("LEGION_RING_BLESSING_UPDATE"));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(37839,37840,37841,38259,38574,39003,39004,39697)");
    LoadBarrensQuests(sql.c_str(), 8);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellScene();
    sConditionMgr->LoadConditions();
    if (fixed)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        DraenorRingBlessing::AddSC_draenor_ring_blessing();
        sScriptMgr->SwapScriptContext(true);
    }
    AIRegistry::Initialize();

    ObjectAccessor::SetGuidSize(HighGuid::Player, 361080);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25394300);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(25394280);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(361090000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> const maps{{MapId, {}}, {AllianceShipyardMap, {}}, {HordeShipyardMap, {}}};
    std::unordered_map<uint32, uint32> const parents{{AllianceShipyardMap, MapId}, {HordeShipyardMap, MapId}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps, parents);
    vmap.setEnableHeightCalc(true);
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps, parents);
}

uint32 RingScene(LootPlayer& player, uint32 scene)
{
    for (auto const& [instance, misc] : player.*Access(BlessingScenesTag{}))
        if (misc == scene)
            return instance;
    return 0;
}

uint32 StartBlessing(LootPlayer& player, Creature const& actor, Route const& route)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == 0 && menu.GetItem(0), "The original ready line must be available on the correct presenter");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = 0;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
    uint32 const scene = RingScene(player, route.RitualScene);
    Require(scene && player.HasAura(route.RitualSpell) && !player.GetQuestObjectiveData(route.Quest, BlessingCredit),
        "The original spell must publish the ritual without premature blessing credit");
    return scene;
}

void ReceiveRitualPacket(LootPlayer& player, uint32 instance, bool cancel = false)
{
    WorldPackets::Scene::SceneInstance packet{WorldPacket(cancel ? CMSG_SCENE_PLAYBACK_CANCELED : CMSG_SCENE_PLAYBACK_COMPLETE)};
    packet.SceneInstanceID = instance;
    if (cancel)
        player.GetSession()->HandleScenePlaybackCanceled(packet);
    else
        player.GetSession()->HandleScenePlaybackComplete(packet);
}

void CheckRingBlessing(Route const& route, bool fixed)
{
    bool const horde = route.Quest == DraenorsBlessing;
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    uint32 const dockSpawn = horde ? FrostwallKhadgarSpawn : LunarfallKhadgarSpawn;
    auto const* placement = sObjectMgr->GetCreatureData(dockSpawn);
    Require(placement, "The original dock Khadgar must be present");
    Position const dockApproach{placement->posX - 2.f, placement->posY, placement->posZ};
    Map mainland(MapId, 348, 0, DIFFICULTY_NONE);
    Map dock(site.DockMap, 348, 0, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(MapId) && !maps.at(site.DockMap), "The native ceremony requires its own test map slots");
    maps.at(MapId) = &mainland;
    maps.at(site.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 DockMap;
        ~Detach() { Maps.at(MapId) = Maps.at(DockMap) = nullptr; }
    } detach{maps, site.DockMap};
    LootPlayer player(KeepSession(mainland, "Ring blessing"), mainland, 361040 + uint32(horde), TrailCamp);
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    player.GetSession()->SetServerControlledPlayer();
    std::cout << "POINT prepared character for " << route.Quest << std::endl;
    GiveVerifiedShipyard(player, site);
    player.SetRewardedQuest(FinalAssault);
    std::cout << "POINT built dock for " << route.Quest << std::endl;
    PortToDock(player, dock, dockApproach);
    std::cout << "POINT arrived at dock for " << route.Quest << std::endl;
    dock.LoadGrid(placement->posX, placement->posY);
    auto* khadgar = dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(site.DockMap, DockKhadgar, dockSpawn));
    auto const* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(khadgar && quest && quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ObjectID == BlessingCredit,
        "The original faction dock offer and blessing objective are required");
    auto const firstPrerequisite = horde ? DraenorLegendaryFleet::MasterVsCommander : CookingTheBooks::Quest;
    auto const secondPrerequisite = horde ? CookingTheBooks::Quest : DraenorLegendaryFleet::MasterVsCommander;
    player.SetRewardedQuest(firstPrerequisite);
    player.PrepareQuestMenu(khadgar->GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(route.Quest), "Khadgar's menu must wait for both prerequisites");
    Accept(player, *khadgar, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), "The ceremony cannot open after only one prerequisite");
    player.SetRewardedQuest(secondPrerequisite);
    if (fixed)
    {
        player.PrepareQuestMenu(khadgar->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(route.Quest) &&
            !player.PlayerTalkClass->GetQuestMenu().HasItem(horde ? LightBeWithYou : DraenorsBlessing),
            "The dock Khadgar must offer only the matching ceremony after both prerequisites");
    }
    Accept(player, *khadgar, route.Quest);
    if (!fixed)
    {
        Require(!khadgar->hasQuest(route.Quest) && !player.IsActiveQuest(route.Quest), "The stock data must reproduce the missing ceremony offer");
        std::cout << "EXPECTED COUNTERFACTUAL missing ring ceremony " << route.Quest << std::endl;
        return;
    }
    Require(player.IsActiveQuest(route.Quest), "Khadgar must offer the ceremony after both real prerequisites");
    player.KilledMonsterCredit(BlessingCredit);
    Require(!player.GetQuestObjectiveData(route.Quest, BlessingCredit), "Bare objective credit must wait for the actual ritual");

    auto const* actorPlacement = sObjectMgr->GetCreatureData(route.SpeakerSpawn);
    auto const* receiverPlacement = sObjectMgr->GetCreatureData(route.ReceiverSpawn);
    Require(actorPlacement && receiverPlacement && actorPlacement->mapid == MapId && receiverPlacement->mapid == MapId,
        "The route must place its real presenter and receiver in the native ceremony area");
    Position const approach{actorPlacement->posX - 2.f, actorPlacement->posY, actorPlacement->posZ};
    mainland.LoadGrid(actorPlacement->posX, actorPlacement->posY);
    mainland.LoadGrid(receiverPlacement->posX, receiverPlacement->posY);
    auto* speaker = mainland.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.Speaker, route.SpeakerSpawn));
    auto* receiver = mainland.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, route.Receiver, route.ReceiverSpawn));
    Require(speaker && receiver && receiver->hasInvolvedQuest(route.Quest), "The native ceremony actors must be available");
    PortToDock(player, mainland, approach);
    player.Update(100);
    Require(player.HasAura(route.CrowdSpell) && RingScene(player, route.CrowdScene), "Arrival must publish the native ceremony crowd");
    player.SetQuestObjectiveData(quest, &quest->GetObjectives().front(), 1);
    player.CompleteQuest(route.Quest);
    Require(!player.CanRewardQuest(quest, false), "Saved completion without the actual ritual cannot authorize a ring");
    player.Update(100);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(route.Quest, BlessingCredit),
        "Returning to the presenter must recover a stale completed quest into a playable attempt");
    auto const canceled = StartBlessing(player, *speaker, route);
    ReceiveRitualPacket(player, canceled, true);
    Require(!RingScene(player, route.RitualScene) && !player.HasAura(Kneel) && !player.GetQuestObjectiveData(route.Quest, BlessingCredit),
        "Cancellation cannot grant credit and must clear the kneeling effect");
    auto const early = StartBlessing(player, *speaker, route);
    player.getQuestStatus(route.Quest)->SavedScriptData -= 29;
    ReceiveRitualPacket(player, early);
    Require(!player.GetQuestObjectiveData(route.Quest, BlessingCredit), "Playback acknowledgement must wait for the full thirty seconds");

    auto const departed = StartBlessing(player, *speaker, route);
    PortToDock(player, dock, dockApproach);
    player.Update(100);
    ReceiveRitualPacket(player, departed);
    Require(!RingScene(player, route.RitualScene) && !player.HasAura(route.RitualSpell) && !player.HasAura(Kneel) &&
        !player.GetQuestObjectiveData(route.Quest, BlessingCredit), "Leaving the ceremony must retire the scene without credit");
    PortToDock(player, mainland, approach);
    player.Update(100);

    auto const abandoned = StartBlessing(player, *speaker, route);
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = player.FindQuestSlot(route.Quest);
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
    player.Update(100);
    Require(!player.IsActiveQuest(route.Quest) && !RingScene(player, route.RitualScene) && !player.HasAura(Kneel),
        "Abandonment must retire the original player's scene and kneeling effect");
    PortToDock(player, dock, dockApproach);
    Accept(player, *khadgar, route.Quest);
    PortToDock(player, mainland, approach);
    player.Update(100);

    auto const actual = StartBlessing(player, *speaker, route);
    Require(actual > abandoned && abandoned > departed && departed > early && early > canceled,
        "Each legitimate retry must receive a fresh scene instance");
    player.getQuestStatus(route.Quest)->SavedScriptData -= 30;
    ReceiveRitualPacket(player, abandoned);
    Require(!player.GetQuestObjectiveData(route.Quest, BlessingCredit), "An old scene packet must not acknowledge the new instance");
    ReceiveRitualPacket(player, actual);
    ReceiveRitualPacket(player, actual);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(route.Quest, BlessingCredit) == 1 &&
        player.HasAura(route.BlessingSpell) && !player.HasAura(route.RitualSpell) && !player.HasAura(Kneel),
        "Only the current finished scene must grant one native blessing and clear the ritual");

    uint32 item = 0;
    auto const* choices = sDB2Manager.GetQuestPackageItems(quest->PackageID);
    Require(choices && choices->size() == 5, "The original five class-filtered quest package items are required");
    for (auto const* choice : *choices)
        if (player.CanSelectQuestPackageItem(choice))
        {
            item = choice->ItemID;
            if (!horde)
                break;
        }
    Require(item, "The test character must have an eligible choice in the native ring package");
    Position const turnIn{receiverPlacement->posX - 2.f, receiverPlacement->posY, receiverPlacement->posZ};
    MoveVisitor(mainland, player, turnIn);
    player.PrepareQuestMenu(receiver->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(route.Quest), "The designated receiver must show the finished blessing quest");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = receiver->GetGUID();
    reward.QuestID = route.Quest;
    reward.ItemChoiceID = item;
    FillCoinBags(player);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(!player.GetQuestRewardStatus(route.Quest) && !player.GetItemCount(item), "Full bags must preserve the eligible ring reward");
    player.DestroyItemCount(25, player.GetItemCount(25), true);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && player.GetItemCount(item) == 1, "The native receiver must grant exactly one chosen ring");
    Creature* finale = receiver;
    if (!horde)
    {
        finale = mainland.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, DockKhadgar, KaraborKhadgarSpawn));
        Require(finale, "The original Khadgar must be available at the Karabor ceremony");
        MoveVisitor(mainland, player, finale->GetNearPosition(2.f, 0.f));
    }
    Accept(player, *finale, DarknessIncarnate);
    Require(player.IsActiveQuest(DarknessIncarnate), "The rewarded ceremony must unlock the original raid follow-up");
    std::cout << "PASS faction ceremony " << route.Quest << ", native scene receipt, retry, full bags, actual ring " << item << " and raid offer" << std::endl;
}

void CheckRingBlessings()
{
    bool const fixed = std::getenv("LEGION_RING_BLESSING_UPDATE");
    LoadRingBlessing(fixed);
    CheckRingBlessing(DraenorRingBlessing::Alliance, fixed);
    CheckRingBlessing(DraenorRingBlessing::Horde, fixed);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRingBlessings, false); }

#define SHIP_SHAPE_NATIVE_SUPPORT_ONLY
#include "NativeShipShape.cpp"
#undef SHIP_SHAPE_NATIVE_SUPPORT_ONLY

#include "DraenorNavalEquipment.h"
#include "LootPackets.h"

namespace
{
using namespace DraenorNavalEquipment;
constexpr uint32 OpenChest = 6478, BlueprintLoot = 61975;

void TalkToSpecialist(LootPlayer& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void SelectEquipmentOption(LootPlayer& player, Creature const& actor, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = actor.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

uint32 FindEquipmentOption(LootPlayer& player)
{
    auto const& items = player.PlayerTalkClass->GetGossipMenu().GetMenuItems();
    auto const it = std::find_if(items.begin(), items.end(), [](auto const& item) { return item.second.Action == MeetCredit; });
    Require(it != items.end() && it->second.Message.find("expert on naval equipment") != std::string::npos,
        "The original specialist question must be offered");
    Require(std::any_of(items.begin(), items.end(),
        [](auto const& item) { return item.second.OptionNpc == GossipOptionNpc::Vendor; }),
        "Gossip must preserve access to the original vendor");
    return it->first;
}

void OpenBlueprint(LootPlayer& player, GameObject& source)
{
    if (source.getLootState() == GO_NOT_READY)
        source.Update(5000);
    Require(source.getLootState() == GO_READY || source.getLootState() == GO_ACTIVATED,
        "The blueprint chest did not complete its native update before interaction");
    Require(player.CastSpell(&source, OpenChest, false) == SPELL_CAST_OK, "Native blueprint opening did not start");
    for (unsigned tick = 0; tick < 40 && player.GetLootGUID() != source.GetGUID(); ++tick)
        player.Unit::Update(100);
    Require(player.GetLootGUID() == source.GetGUID() && source.loot.isOpen, "The gathered blueprint did not open a loot window");
}

void TakeEquipmentBlueprint(LootPlayer& player, GameObject& source)
{
    WorldPackets::Loot::LootResponse response;
    source.loot.BuildLootResponse(response, &player, OWNER_PERMISSION);
    if (response.Items.empty())
        std::cout << "POINT empty blueprint response for " << player.GetGUIDLow() << " at chest "
                  << source.GetGUIDLow() << " state " << source.getLootState() << ", personal " << source.IsPersonal()
                  << ", quest needs item " << player.HasQuestForItem(BlueprintItem)
                  << ", generated quest items " << source.loot.quest_items.size() << std::endl;
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == BlueprintItem,
        "The original chest must contain a single original blueprint");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({source.loot.GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
}

void ReleaseEquipmentBlueprint(LootPlayer& player, GameObject const& source)
{
    WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
    release.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(release);
}

uint16 FillEquipmentBackpack(LootPlayer& player)
{
    uint16 last = 0;
    for (unsigned count = 0; count < 200; ++count)
    {
        ItemPosCountVec position;
        auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, 25, 1);
        if (result == EQUIP_ERR_INV_FULL && last)
            return last;
        Require(result == EQUIP_ERR_OK && !position.empty() && player.StoreNewItem(position, 25, true),
            "The native inventory filler failed");
        last = position.front().pos;
    }
    throw std::runtime_error("The native inventory filler did not exhaust the bags");
}

GameObject* FindEquipmentBlueprint(LootPlayer const& player)
{
    std::list<GameObject*> nearby;
    player.GetGameObjectListWithEntryInGrid(nearby, BlueprintObject, 5.f);
    auto const owned = std::find_if(nearby.begin(), nearby.end(),
        [&player](GameObject const* chest) { return chest->isSpawned() && chest->CanTargetQuestObject(&player); });
    return owned == nearby.end() ? nullptr : *owned;
}

void CheckEquipmentFaction(bool horde, bool fixed)
{
    auto const& site = horde ? HordeShipyard : AllianceShipyard;
    auto const& naval = horde ? HordeNavalTutorial : AllianceNavalTutorial;
    auto const& previous = horde ? HordeReplacementDestroyer : AllianceReplacementDestroyer;
    auto const& tutorial = horde ? Horde : Alliance;
    auto const& foreign = horde ? Alliance : Horde;
    Position const foremanPosition = horde ? Position{5379.05f, 4933.24f, 35.411f} : Position{2135.82f, 381.35f, 16.3503f};
    Position const oldForemanPosition = horde ? Position{5327.27f, 4962.58f, 3.3592f} : Position{2184.72f, 379.35f, 5.9669f};
    Position const specialistPosition = horde ? Position{5331.f, 4955.f, 3.24671f} : Position{2168.f, 329.f, 1.85487f};
    Position const blueprintPosition{tutorial.BlueprintX, tutorial.BlueprintY, tutorial.BlueprintZ};

    Map mainland(DraenorMap, 348, 0, DIFFICULTY_NONE);
    ZoneMap dock(site.DockMap, 348, 0, nullptr, DIFFICULTY_NONE);
    auto& maps = sMapMgr->*Access(DockReturnMapsTag{});
    Require(!maps.at(DraenorMap) && !maps.at(site.DockMap), "Equipment requires isolated map slots");
    maps.at(DraenorMap) = &mainland;
    maps.at(site.DockMap) = &dock;
    struct Detach
    {
        std::vector<Map*>& Maps;
        uint32 Dock;
        ~Detach() { Maps.at(DraenorMap) = Maps.at(Dock) = nullptr; }
    } detach{maps, site.DockMap};

    auto loadActor = [&dock](uint32 entry, uint32 spawn, Position const& position)
    {
        dock.LoadGrid(position.GetPositionX(), position.GetPositionY());
        return dock.GetCreature(ObjectGuid::Create<HighGuid::Creature>(dock.GetId(), entry, spawn));
    };
    auto* foreman = loadActor(naval.Foreman, naval.ForemanSpawn, foremanPosition);
    auto* oldForeman = loadActor(naval.Foreman, naval.StarterSpawn, oldForemanPosition);
    auto* specialist = loadActor(tutorial.Specialist, tutorial.SpecialistSpawn, specialistPosition);
    Require(foreman && oldForeman, "The original foreman placements must exist");

    uint32 const character = 360732 + 2 * uint32(horde);
    LootPlayer player(KeepSession(mainland, "Equipment owner"), mainland, character, TrailCamp);
    LootPlayer peer(KeepSession(mainland, "Second equipment owner"), mainland, character + 1, TrailCamp);
    for (LootPlayer* traveler : {&player, &peer})
    {
        PrepareVisitor(*traveler, horde ? RACE_ORC : RACE_HUMAN);
        traveler->SetLevel(100);
        traveler->GetSession()->SetServerControlledPlayer();
        traveler->GetAchievementMgr()->CheckAllAchievementCriteria(traveler);
        GiveVerifiedShipyard(*traveler, site);
        PortToDock(*traveler, dock, foremanPosition);
        traveler->Update(100);
    }

    player.PrepareQuestMenu(foreman->GetGUID());
    Require(!player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The foreman menu must wait for the replacement quest reward");
    Accept(player, *foreman, tutorial.Quest);
    Require(!player.IsActiveQuest(tutorial.Quest), "The replacement battle must be rewarded before the equipment offer");
    player.SetRewardedQuest(previous.Quest);
    if (fixed)
    {
        player.PrepareQuestMenu(foreman->GetGUID());
        Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest) &&
            !player.PlayerTalkClass->GetQuestMenu().HasItem(foreign.Quest),
            "The upper foreman menu must offer only the matching equipment quest after the replacement reward");
    }
    Accept(player, *foreman, tutorial.Quest);
    if (!fixed)
    {
        Require(!foreman->hasQuest(tutorial.Quest) && !player.IsActiveQuest(tutorial.Quest) && !specialist,
            "The earlier release must have neither the equipment offer nor its specialist placement");
        std::cout << "EXPECTED COUNTERFACTUAL the native foreman has no equipment offer " << tutorial.Quest << std::endl;
        return;
    }

    auto const* quest = sQuestDataStore->GetQuestTemplate(tutorial.Quest);
    auto const* preQuest = sQuestDataStore->GetQuestTemplate(previous.Quest);
    Require(quest && quest->LogTitle == "Equipping Our Fleet" && preQuest && preQuest->NextQuestIdChain == tutorial.Quest &&
        specialist && specialist->hasInvolvedQuest(tutorial.Quest) && (specialist->GetCreatureTemplate()->npcflag & UNIT_NPC_FLAG_VENDOR),
        "The quest must retain its narrative, faction sequence and original specialist vendor");
    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE &&
        !player.GetQuestObjectiveData(tutorial.Quest, MeetCredit) && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(foreign.Quest), false),
        "The only initial quest progress should be the faction acceptance");

    MoveVisitor(dock, peer, oldForemanPosition);
    peer.SetRewardedQuest(previous.Quest);
    peer.PrepareQuestMenu(oldForeman->GetGUID());
    Require(!peer.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The older foreman menu must omit the equipment quest");
    Accept(peer, *oldForeman, tutorial.Quest);
    Require(!peer.IsActiveQuest(tutorial.Quest), "The older foreman spawn cannot open the specialist quest");
    MoveVisitor(dock, peer, foremanPosition);
    Accept(peer, *foreman, tutorial.Quest);
    Require(peer.IsActiveQuest(tutorial.Quest), "Both owners must hold real accepted attempts");

    MoveVisitor(dock, player, blueprintPosition);
    dock.LoadGrid(blueprintPosition.GetPositionX(), blueprintPosition.GetPositionY());
    player.Update(100);
    Require(!FindEquipmentBlueprint(player), "The blueprint cannot publish before meeting the specialist");
    MoveVisitor(dock, player, foremanPosition);
    TalkToSpecialist(player, *specialist);
    Require(!player.GetQuestObjectiveData(tutorial.Quest, MeetCredit), "The distant specialist packet must not count");
    MoveVisitor(dock, player, specialistPosition);
    TalkToSpecialist(player, *specialist);
    uint32 const option = FindEquipmentOption(player);
    Require(!player.GetQuestObjectiveData(tutorial.Quest, MeetCredit), "Greeting must leave the original question unselected");
    MoveVisitor(dock, player, foremanPosition);
    SelectEquipmentOption(player, *specialist, option);
    Require(!player.GetQuestObjectiveData(tutorial.Quest, MeetCredit), "A distant selection must not award the meeting");
    MoveVisitor(dock, player, specialistPosition);
    SelectEquipmentOption(player, *specialist, option);
    SelectEquipmentOption(player, *specialist, option);
    Require(player.GetQuestObjectiveData(tutorial.Quest, MeetCredit) == 1 && !peer.GetQuestObjectiveData(tutorial.Quest, MeetCredit) &&
        !player.CanRewardQuest(quest, false), "Only the speaker should receive one meeting receipt, with pickup outstanding");

    MoveVisitor(dock, player, blueprintPosition);
    MoveVisitor(dock, peer, blueprintPosition);
    auto* source = FindEquipmentBlueprint(player);
    Require(source && source->HasQuestObjectScope() && source->CanTargetQuestObject(&player) && !source->CanTargetQuestObject(&peer),
        "The real blueprint must follow the accepted owner's private attempt");
    peer.SendLoot(source->GetGUID(), LOOT_SKINNING);
    Require(peer.GetLootGUID() != source->GetGUID() && !peer.HasItemCount(BlueprintItem), "A second owner cannot use the first owner's chest");
    auto const expired = source->GetGUID();
    AbandonShipShape(player, tutorial.Quest);
    Require(source->IsQuestObjectExpired(), "Abandonment must invalidate the old chest");

    MoveVisitor(dock, player, foremanPosition);
    Accept(player, *foreman, tutorial.Quest);
    MoveVisitor(dock, peer, specialistPosition);
    TalkToSpecialist(peer, *specialist);
    SelectEquipmentOption(peer, *specialist, FindEquipmentOption(peer));
    MoveVisitor(dock, player, specialistPosition);
    TalkToSpecialist(player, *specialist);
    SelectEquipmentOption(player, *specialist, FindEquipmentOption(player));
    MoveVisitor(dock, player, blueprintPosition);
    MoveVisitor(dock, peer, blueprintPosition);
    source = FindEquipmentBlueprint(player);
    auto* peerSource = FindEquipmentBlueprint(peer);
    Require(source && peerSource && source->GetGUID() != expired && peerSource != source &&
        source->CanTargetQuestObject(&player) && !source->CanTargetQuestObject(&peer) &&
        peerSource->CanTargetQuestObject(&peer) && !peerSource->CanTargetQuestObject(&player),
        "Two attempts need separately visible chests, including after abandonment");

    uint16 const filler = FillEquipmentBackpack(player);
    std::cout << "POINT " << tutorial.Quest << " open with full bags" << std::endl;
    OpenBlueprint(player, *source);
    TakeEquipmentBlueprint(player, *source);
    Require(!player.HasItemCount(BlueprintItem) && !source->loot.isLooted(), "Full bags must leave the genuine pickup outstanding");
    ReleaseEquipmentBlueprint(player, *source);
    auto const firstChest = source->GetGUID();
    player.DestroyItem(uint8(filler >> 8), uint8(filler), true);
    PortToDock(player, mainland, TrailCamp);
    PortToDock(player, dock, blueprintPosition);
    player.Update(100);
    source = FindEquipmentBlueprint(player);
    Require(source && source->GetGUID() == firstChest, "Returning to the dock must preserve the closed unlooted chest");
    std::cout << "POINT " << tutorial.Quest << " reopen after making space" << std::endl;
    OpenBlueprint(player, *source);
    TakeEquipmentBlueprint(player, *source);
    ReleaseEquipmentBlueprint(player, *source);
    Require(player.GetItemCount(BlueprintItem, false) == 1 && player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_COMPLETE,
        "A free slot must admit exactly one original blueprint and complete the quest");

    player.DestroyItemCount(BlueprintItem, 1, true);
    Require(player.GetQuestStatus(tutorial.Quest) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(BlueprintItem),
        "Discarding the item must reopen the native item objective");
    auto const pickedChest = source->GetGUID();
    if (horde)
        player.GetGarrison()->Update(15000);
    else
    {
        PortToDock(player, mainland, TrailCamp);
        PortToDock(player, dock, blueprintPosition);
        player.Update(100);
    }
    dock.RemoveAllObjectsInRemoveList();
    source = FindEquipmentBlueprint(player);
    Require(source && source->GetGUID() != pickedChest && !player.CanRewardQuest(quest, false),
        "A lost blueprint must disable reward and restore a genuine source");
    std::cout << "POINT " << tutorial.Quest << " recover discarded blueprint" << std::endl;
    OpenBlueprint(player, *source);
    TakeEquipmentBlueprint(player, *source);
    ReleaseEquipmentBlueprint(player, *source);

    MoveVisitor(dock, player, foremanPosition);
    TurnInCouncil(player, *foreman, tutorial.Quest);
    Require(!player.GetQuestRewardStatus(tutorial.Quest), "The foreman cannot reward the specialist quest");
    MoveVisitor(dock, player, specialistPosition);
    player.PrepareQuestMenu(specialist->GetGUID());
    Require(player.PlayerTalkClass->GetQuestMenu().HasItem(tutorial.Quest), "The specialist menu must show the finished equipment quest");
    TurnInCouncil(player, *specialist, tutorial.Quest);
    auto const money = player.GetMoney();
    TurnInCouncil(player, *specialist, tutorial.Quest);
    Require(player.GetQuestRewardStatus(tutorial.Quest) && player.GetMoney() == money && !player.HasItemCount(BlueprintItem) &&
        source->IsQuestObjectExpired() && !peerSource->IsQuestObjectExpired(),
        "The actual specialist must consume the blueprint once, leaving the other attempt intact");
    std::cout << "PASS original offer, specialist gossip, private retryable blueprint, full bags and native reward " << tutorial.Quest << std::endl;
}

void CheckEquipment()
{
    auto const* shape = std::getenv("LEGION_SHIP_SHAPE_UPDATE");
    auto const* naval = std::getenv("LEGION_NAVAL_COMMANDER_UPDATE");
    auto const* destroyer = std::getenv("LEGION_DESTROYING_COMPETITION_UPDATE");
    auto const* replacement = std::getenv("LEGION_REPLACEMENT_DESTROYER_UPDATE");
    auto const* equipment = std::getenv("LEGION_EQUIPPING_FLEET_UPDATE");
    Require(shape && naval && destroyer && replacement, "The released naval prerequisites are required");
    LoadShipShape(shape, ShipyardProbeStage::Equipment, naval, destroyer, replacement, equipment);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=61975");
    auto temporary = WorldDatabase.Query("SHOW CREATE TABLE gameobject_loot_template");
    Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "Equipment requires isolated gameobject loot data");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LootIdSet loot;
    Require(LootTemplates_Gameobject.LoadAndCollectLootIds(loot) == 1 && loot.contains(BlueprintLoot),
        "The original blueprint loot row must load unchanged");
    sQuestDataStore->LoadGameObjectForQuests();
    CheckEquipmentFaction(false, equipment != nullptr);
    CheckEquipmentFaction(true, equipment != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckEquipment, false); }

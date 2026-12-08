#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "BlackMarketeering.h"
#include "BlackMarketPackets.h"

namespace
{
constexpr uint32 ManifestQuest = 39278, MarketQuest = 39299, Zhang = 94829;
constexpr uint32 Draenor = 1116, Knuckles = 83888, Dalaran = 1220, Gosu = 103791;
constexpr uint64 KnucklesSpawn = 321946, GosuSpawn = 273044;

void LoadMarket()
{
    LoadBarrensQuests(
#include "NativeBlackMarketeering.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(321946,273044,25393991,25393992)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(39278,39299)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(39278,39299)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    std::unordered_map<uint32, std::vector<uint32>> maps{{Draenor, {}}, {Dalaran, {}}, {1153, {}}, {1159, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& Placed(Map& map, uint64 guid, uint32 entry)
{
    auto* data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->id == entry, "The original market NPC placement is missing");
    map.LoadGrid(data->posX, data->posY);
    auto* creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(creature && creature->IsAlive(), "The market NPC was not published");
    return *creature;
}

void Travel(LootPlayer& player, Map& map, Position const& position)
{
    player.GetMap()->RemovePlayerFromMap(&player, false);
    player.ResetMap();
    player.SetMap(&map);
    player.GetSession()->SetMap(&map);
    player.Relocate(position);
    Require(map.AddPlayerToMap(&player, false), "The market visitor could not enter the test map");
}

void VisitGarrison(Map& draenor, Creature& knuckles, uint8 race)
{
    bool const horde = race == RACE_ORC;
    uint32 const mapId = horde ? 1153 : 1159;
    uint32 const ownerId = horde ? 392991 : 392992;
    Map own(mapId, 0, ownerId, DIFFICULTY_NORMAL);
    uint64 const spawn = horde ? 25393991 : 25393992;
    auto* data = sObjectMgr->GetCreatureData(spawn);
    Require(data && data->id == Zhang, "The original representative template is missing");
    LootPlayer owner(KeepSession(draenor, "Market garrison owner"), draenor, ownerId, knuckles.GetPosition());
    PrepareVisitor(owner, race);
    owner.SetLevel(100);
    Accept(owner, knuckles, MarketQuest);
    Require(owner.GetQuestStatus(MarketQuest) == QUEST_STATUS_NONE, "Knuckles offered Black Marketeering before the manifest");
    Travel(owner, own, Position(data->posX, data->posY, data->posZ, data->orientation));
    std::list<Creature*> representatives;
    owner.GetCreatureListWithEntryInGrid(representatives, Zhang, 5.0f);
    Require(representatives.size() == 1 && representatives.front()->GetDBTableGUIDLow() == spawn &&
        representatives.front()->IsAlive(), "The private garrison did not publish its representative");
    Creature& zhang = *representatives.front();
    Require(own.IsGarrison() && zhang.hasInvolvedQuest(MarketQuest) &&
        zhang.HasFlag(UNIT_FIELD_NPC_FLAGS2, UNIT_NPC_FLAG2_BLACK_MARKET_VIEW) &&
        !zhang.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_BLACK_MARKET),
        "Zhang lost her original reward relation or the client view-only flag");
    Require(std::abs(own.GetHeight(zhang.GetPositionX(), zhang.GetPositionY(), zhang.GetPositionZ() + 2.0f, true, 5.f) -
        zhang.GetPositionZ()) < 0.3f, "Zhang was not on the town hall ground");

    Require(!owner.canSeeOrDetect(&zhang) && !BlackMarketeering::FindAuctioneer(owner, zhang.GetGUID(), true),
        "Zhang was available before the shipment reward");
    Travel(owner, draenor, knuckles.GetPosition());
    owner.SetRewardedQuest(ManifestQuest);
    Accept(owner, knuckles, MarketQuest);
    Require(owner.GetQuestStatus(MarketQuest) == QUEST_STATUS_COMPLETE, "Knuckles did not start the objective-free visit");
    Travel(owner, own, zhang.GetPosition());
    Require(owner.canSeeOrDetect(&zhang) && BlackMarketeering::FindAuctioneer(owner, zhang.GetGUID(), true) == &zhang,
        "The owner could not contact Zhang after delivering the manifest");

    LootPlayer visitor(KeepSession(own, "Visiting market garrison"), own, ownerId + 10, zhang.GetPosition());
    PrepareVisitor(visitor, race);
    visitor.SetLevel(100);
    visitor.SetRewardedQuest(ManifestQuest);
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(MarketQuest), &knuckles);
    Require(visitor.GetQuestStatus(MarketQuest) == QUEST_STATUS_COMPLETE && !visitor.canSeeOrDetect(&zhang) &&
        !BlackMarketeering::FindAuctioneer(visitor, zhang.GetGUID(), true), "A visitor used another player's representative");
    Reward(visitor, zhang, MarketQuest);
    Require(!visitor.GetQuestRewardStatus(MarketQuest), "A visitor could turn in to another player's representative");
    visitor.GetSession()->SetPlayer(nullptr);

    WorldPackets::BlackMarket::BlackMarketOpen open{WorldPacket(CMSG_BLACK_MARKET_OPEN)};
    open.Guid = zhang.GetGUID();
    owner.GetSession()->HandleBlackMarketOpen(open);
    WorldPackets::BlackMarket::BlackMarketRequestItems list{WorldPacket(CMSG_BLACK_MARKET_REQUEST_ITEMS)};
    list.Guid = zhang.GetGUID();
    owner.GetSession()->HandleBlackMarketRequestItems(list);
    Require(!BlackMarketeering::FindAuctioneer(owner, zhang.GetGUID(), false), "The representative admitted a bid");

    uint32 const resources = owner.GetCurrency(824);
    Reward(owner, zhang, MarketQuest);
    Reward(owner, zhang, MarketQuest);
    Require(owner.GetQuestRewardStatus(MarketQuest) && owner.GetCurrency(824) == resources + 50,
        "Zhang did not reward exactly 50 Garrison Resources");
    Travel(owner, draenor, knuckles.GetPosition());
    Travel(owner, own, zhang.GetPosition());
    Require(BlackMarketeering::FindAuctioneer(owner, zhang.GetGUID(), true) == &zhang,
        "The market view disappeared after completing the follow-up and returning");
    owner.GetSession()->SetPlayer(nullptr);
}

void CheckMarket()
{
    LoadMarket();
    Map draenor(Draenor, 39299, 0, DIFFICULTY_NONE);
    Creature& knuckles = Placed(draenor, KnucklesSpawn, Knuckles);
    Require(knuckles.hasQuest(MarketQuest), "Knuckles lost the original follow-up offer");
    if (std::getenv("BLACK_MARKETEERING_BASELINE"))
    {
        Require(!sObjectMgr->GetCreatureData(25393991) && !sObjectMgr->GetCreatureData(25393992),
            "The original data already included the Black Market representatives");
        LootPlayer player(KeepSession(draenor, "Original market offer"), draenor, 392990, knuckles.GetPosition());
        PrepareVisitor(player, RACE_HUMAN);
        player.SetLevel(100);
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(MarketQuest), false),
            "The original data already required the manifest");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL: follow-up lacked the prerequisite and both personal receivers\n";
        return;
    }

    VisitGarrison(draenor, knuckles, RACE_ORC);
    VisitGarrison(draenor, knuckles, RACE_HUMAN);
    Map dalaran(Dalaran, 39299, 0, DIFFICULTY_NONE);
    Creature& gosu = Placed(dalaran, GosuSpawn, Gosu);
    LootPlayer bidder(KeepSession(dalaran, "Ordinary market visitor"), dalaran, 392995, gosu.GetPosition());
    PrepareVisitor(bidder, RACE_HUMAN);
    bidder.SetLevel(100);
    Require(BlackMarketeering::FindAuctioneer(bidder, gosu.GetGUID(), false) == &gosu,
        "Ordinary bidding at the actual Black Market auctioneer was blocked");
    gosu.RemoveFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_BLACK_MARKET);
    gosu.SetFlag(UNIT_FIELD_NPC_FLAGS2, UNIT_NPC_FLAG2_TRADESKILL_NPC);
    Require(!BlackMarketeering::FindAuctioneer(bidder, gosu.GetGUID(), true),
        "An unrelated NPC with the locally reused tradeskill bit could serve the market");
    bidder.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS both owners reached the original follow-up and 50 resources, with private visibility and market viewing only\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckMarket, false);
}

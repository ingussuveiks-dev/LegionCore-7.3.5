#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "QuestPackets.h"
#include "SmartScriptMgr.h"
#include "SpellAuras.h"
#include "SpellPackets.h"

void AddSC_class_hall_artifact_onboarding();
void AddSC_SmartScripts();

namespace
{
constexpr uint32 QuestId = 43687, Dalaran = 1220, MaxwellHall = 90259, Aludane = 96813;
constexpr uint32 Maxwell = 112508, Grimwing = 112511, Shard = 112510, Heart = 112578, ShardItem = 139624, HeartItem = 139566;
constexpr uint32 FlightCredit = 112490, Aid = 112509;
constexpr uint32 DarionChannel = 224099;
Position const Chamber{-1507.f, 1052.f, 260.5f, 3.2f};
constexpr std::array<uint32, 8> StoryActors{Maxwell, Grimwing, Shard, Heart, 112504,112505,112506,112507};

void LoadRoute(bool fixed)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID=43687");
    ShadowWorldTable("quest_template_addon", "ID=43687");
    ShadowWorldTable("quest_objectives", "QuestID=43687");
    ShadowWorldTable("creature_queststarter", "quest=43687");
    ShadowWorldTable("creature_questender", "quest=43687");
    ShadowWorldTable("creature_template", "entry IN(90259,96813,112490,112504,112505,112506,112507,112508,112509,112510,112511,112578,112579)");
    ShadowWorldTable("creature", "guid IN(11317977,272469)");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=19 AND SourceEntry=43687) OR (SourceTypeOrReferenceId=15 AND SourceGroup=18723 AND SourceEntry=8) OR "
        "(SourceTypeOrReferenceId=13 AND SourceEntry IN(224099,224100,224101,224104))");
    ShadowWorldTable("gossip_menu_option", "MenuID IN(18723,21508)");
    ShadowWorldTable("smart_scripts", "source_type=0 AND entryorguid=96813 AND id=12");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry IN(112510,112578)");
    ShadowWorldTable("spell_script_names", "spell_id IN(223962,224109,223976,224108,224099,224100,224101,224104)");
    if (fixed)
    {
        std::string const file = sConfigMgr->GetStringDefault("WalkingInShadows.Migration", "");
        ApplyMigration(file);
        ApplyMigration(file);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "WalkingInShadows.inc"
        , 1);
    auto classMask = WorldDatabase.Query("SELECT AllowableClasses FROM quest_template_addon WHERE ID=43687");
    Require(bool(classMask), "Walking in Shadows quest addon is absent");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId))->AllowableClasses = classMask->Fetch()[0].GetInt32();
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11317978);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!fixed)
        return;
    sQuestDataStore->LoadCreatureQuestRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenuItems();
    sGossipDataStore->LoadGossipMenu();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_class_hall_artifact_onboarding();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{Dalaran,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{Dalaran,{}}});
}

Creature* Placed(Map& map, uint32 entry, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    if (!placement)
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
}

Creature* OwnedActor(LootPlayer& player, uint32 entry)
{
    if (auto* map = player.GetMap())
        for (auto const& guid : *player.GetSummonList(entry))
            if (auto* actor = map->GetCreature(guid); actor && actor->IsInWorld() && !actor->IsDespawn())
                return actor;
    return nullptr;
}

void TickStory(LootPlayer& player, unsigned milliseconds)
{
    for (unsigned elapsed = 0; elapsed < milliseconds; elapsed += 100)
    {
        Advance(player, 100);
        for (auto entry : StoryActors)
            if (auto* actor = OwnedActor(player, entry))
                actor->Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void Move(LootPlayer& player, Map& destination, Position const& position)
{
    if (&destination == player.GetMap())
        player.UpdatePosition(position, true);
    else
    {
        player.GetMap()->RemovePlayerFromMap(&player, false);
        player.SetMap(&destination);
        player.Relocate(position);
        Require(destination.AddPlayerToMap(&player, false), "The native fixture map transfer failed");
    }
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void Choose(LootPlayer& player, Creature& npc, unsigned option)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = npc.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = npc.GetGUID();
    select.GossipID = player.PlayerTalkClass->GetGossipMenu().GetMenuId();
    select.GossipIndex = option;
    std::cout << "DATA gossip entry=" << npc.GetEntry() << " area=" << player.GetAreaId() << " menu=" << select.GossipID
        << " offered=" << bool(player.PlayerTalkClass->GetGossipMenu().GetItem(option)) << " LOS=" << player.IsWithinLOSInMap(&npc)
        << " options=" << player.PlayerTalkClass->GetGossipMenu().GetMenuItemCount() << std::endl;
    player.GetSession()->HandleGossipSelectOption(select);
    TickStory(player, 400);
    std::cout << "DATA after gossip inFlight=" << player.isInFlight() << " pos=" << player.GetPositionX() << "," << player.GetPositionY() << std::endl;
}

void Click(LootPlayer& player, Creature& npc)
{
    WorldPackets::Spells::SpellClick request{WorldPacket(CMSG_SPELL_CLICK)};
    request.SpellClickUnitGuid = npc.GetGUID();
    player.GetSession()->HandleSpellClick(request);
    TickStory(player, 1000);
}

void WaitForFlight(LootPlayer& player, uint32 path)
{
    Require(player.isInFlight() && path < sTaxiPathNodesByPath.size() && sTaxiPathNodesByPath[path].size() > 5,
        "The genuine gossip did not start the authored taxi path");
    auto const& end = sTaxiPathNodesByPath[path].back()->Loc;
    for (auto tick = 0u; tick < 1800 && player.isInFlight(); ++tick)
        TickStory(player, 100);
    Require(!player.isInFlight() && player.GetExactDist(end.X, end.Y, end.Z) < 10.f,
        "The actual taxi spline did not reach its authored destination");
}

void CheckRoute(uint8 race, bool optionalFlight)
{
    Map sanctum(0, 436870 + race, 0, DIFFICULTY_NONE);
    Map isles(Dalaran, 436870 + race, 0, DIFFICULTY_NONE);
    auto* giver = Placed(sanctum, MaxwellHall, 11317977);
    auto* aludane = Placed(isles, Aludane, 272469);
    Require(giver && aludane && giver->hasQuest(QuestId) && giver->hasInvolvedQuest(QuestId), "The existing hall and flightmaster do not expose the quest route");
    LootPlayer player(KeepSession(sanctum, "Walking in Shadows"), sanctum, 436870 + race, giver->GetPosition());
    player.SetClass(CLASS_PALADIN);
    PrepareVisitor(player, race);
    player.SetLevel(110);
    auto* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(!player.CanTakeQuest(quest, false), "A player without the shard can take Walking in Shadows");
    Require(player.AddItem(ShardItem, 1), "Could not load a carried Shard of Darkness");
    player.SetClass(CLASS_WARRIOR);
    Require(!player.CanTakeQuest(quest, false), "The quest is available to a non-Paladin");
    player.SetClass(CLASS_PALADIN);
    std::cout << "DATA source area=" << player.GetAreaId() << " flags=" << giver->GetUInt32Value(UNIT_FIELD_NPC_FLAGS)
        << " admission=" << player.CanTakeQuest(quest, false) << " interaction=" << player.CanInteractWithQuestGiver(giver)
        << " status=" << player.GetQuestStatus(QuestId) << " objectives=" << quest->GetObjectives().size() << std::endl;
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestGiverGUID = giver->GetGUID();
    accept.QuestID = QuestId;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    std::cout << "DATA status after accept=" << player.GetQuestStatus(QuestId) << std::endl;
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Sanctum Tyrosus did not accept the hidden quest");
    Move(player, isles, aludane->GetPosition());
    player.AddUnitState(UNIT_STATE_ROOT);
    Choose(player, *aludane, 8);
    Require(player.GetQuestObjectiveData(QuestId, FlightCredit) == 0, "A failed taxi start granted flight credit");
    player.ClearUnitState(UNIT_STATE_ROOT);
    Choose(player, *aludane, 8);
    WaitForFlight(player, 5911);
    Require(player.GetQuestObjectiveData(QuestId, FlightCredit) == 1, "The original Acherus flight lost its quest objective");
    TickStory(player, 600);
    auto* guide = OwnedActor(player, Maxwell);
    Require(guide && player.HasAura(223974), "The original landing did not publish the private Maxwell and Gaze of the Damned");
    Move(player, isles, guide->GetPosition());
    Choose(player, *guide, 0);
    Require(player.GetQuestObjectiveData(QuestId, Maxwell) == 1, "Speaking to the landing Maxwell did not advance");
    // Keep the controlled player with the guide along the actual path.
    for (auto iteration = 0u; guide->GetExactDist(&Chamber) > 2.5f && iteration < 900; ++iteration)
    {
        TickStory(player, 100);
        if (guide->GetExactDist(&player) > 8.f)
            Move(player, isles, guide->GetPosition());
    }
    Require(guide->GetExactDist(&Chamber) < 2.5f, "Maxwell did not reach the ritual floor via navigation");
    Move(player, isles, guide->GetPosition());
    TickStory(player, 20000);
    auto* shard = OwnedActor(player, Shard);
    Require(shard && !OwnedActor(player, Heart) && player.GetQuestObjectiveData(QuestId, Aid) == 0,
        "The audience did not wait for the real Shard interaction");
    Move(player, isles, shard->GetPosition());
    Require(!player.GetItemCount(HeartItem), "The starting inventory already contains the reward");
    {
        LootPlayer visitor(KeepSession(isles, "Walking in Shadows observer"), isles, 436990 + race, shard->GetPosition());
        visitor.SetClass(CLASS_PALADIN);
        PrepareVisitor(visitor, race);
        visitor.SetLevel(110);
        Require(shard->MustBeVisibleOnlyForSomePlayers() && !shard->IsInPersonnalVisibilityList(visitor.GetGUID()),
            "An unrelated player can see the ritual focus");
        Click(visitor, *shard);
        Require(shard->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && !OwnedActor(visitor, Heart),
            "A foreign player's packet consumed the focus");
    }
    Click(player, *shard);
    if (optionalFlight)
    {
        for (auto tick = 0u; tick < 240 && !shard->HasAura(DarionChannel); ++tick)
            TickStory(player, 100);
        Require(shard->HasAura(DarionChannel), "The matching Darion aura was never applied");
        shard->RemoveAurasDueToSpell(DarionChannel);
        TickStory(player, 11500);
        Require(!OwnedActor(player, Heart) && player.GetQuestObjectiveData(QuestId, Aid) == 0,
            "Interrupting a channel advanced the ritual");
        sScriptMgr->OnPlayerBeforeLogout(&player);
        isles.RemoveAllObjectsInRemoveList();
        Require(!OwnedActor(player, Shard) && !OwnedActor(player, Maxwell) && !player.HasAura(223974) &&
            player.GetQuestObjectiveData(QuestId, Maxwell) == 1,
            "Logout did not clear the original actors while preserving the quest checkpoint");
        Move(player, isles, aludane->GetPosition());
        TickStory(player, 500);
        Require(!OwnedActor(player, Maxwell), "The Acherus actors reappeared in Dalaran");
        Move(player, isles, Chamber);
    }
    TickStory(player, 35000);
    auto* heart = OwnedActor(player, Heart);
    Require(heart && player.GetQuestObjectiveData(QuestId, Aid) == 0, "Native channel expirations did not publish the Heart for pickup");
    Move(player, isles, heart->GetPosition());
    Click(player, *heart);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Aid) == 1,
        "The actual Corrupted Heart interaction did not complete the required objectives");
    Require(!OwnedActor(player, Heart) && !player.GetItemCount(HeartItem),
        "The ritual focus was left clickable or awarded the quest item before turn-in");
    if (optionalFlight)
    {
        Move(player, isles, Position(-1439.f,1167.f,275.3f));
        TickStory(player, 500);
        auto* grimwing = OwnedActor(player, Grimwing);
        Require(grimwing, "The optional return flightmaster was missing");
        Choose(player, *grimwing, 0);
        WaitForFlight(player, 5912);
    }
    Move(player, sanctum, giver->GetPosition());
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = giver->GetGUID();
    reward.QuestID = QuestId;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    TickStory(player, 500);
    Require(player.GetQuestRewardStatus(QuestId) && player.GetItemCount(HeartItem) == 1 && !player.HasAura(223974),
        "Only the original Sanctum turn-in should grant one Heart of Corruption");
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetItemCount(HeartItem) == 1 && !player.CanTakeQuest(quest, false),
        "A duplicate turn-in awarded another Heart of Corruption");
    std::cout << "PASS Walking in Shadows race " << unsigned(race) << " and original quest reward\n";
}

void Check()
{
    bool const fixed = !sConfigMgr->GetStringDefault("WalkingInShadows.Migration", "").empty();
    LoadRoute(fixed);
    if (!fixed)
    {
        auto source = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE quest=43687");
        Require(source && source->Fetch()[0].GetUInt64() == 0, "The missing original quest starter was not reproduced");
        std::cout << "BASELINE Walking in Shadows had a receiver but no Acherus quest actor\n";
        return;
    }
    CheckRoute(RACE_HUMAN, true);
    CheckRoute(RACE_BLOODELF, false);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, Check, false); }

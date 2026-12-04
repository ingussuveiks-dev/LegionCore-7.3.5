#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

void AddSC_wod_frostfire_ridge();

namespace
{
constexpr uint32 Locate = 36352, FirstPendant = 36314, Pendant = 115489, Credit = 85323;
constexpr uint32 NoPressure = 36378, Diamonds = 36380, CraftCredit = 85322;

void LoadOrolak()
{
    LoadBarrensQuests(
#include "NativeOrolakLapidary.inc"
        , 4);
    auto addon = WorldDatabase.Query(
        "SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,RewardMailTemplateID,RewardMailDelay,"
        "RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMinRepValue,RequiredMaxRepFaction,RequiredMaxRepValue,"
        "ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=36352");
    Require(bool(addon), "Missing Sazsel's original pendant provision");
    auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Locate));
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(344942,336468,345447)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36352,36378,36380)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36352,36378,36380)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_frostfire_ridge();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 345448);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1116,{}},{1152,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1116,{}},{1152,{}}});
}

Creature* FindOrolakActor(Map& map, uint32 entry, uint64 guid)
{
    auto placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "An original lapidary quest actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(actor && actor->IsAlive(), "The original lapidary quest actor failed to load");
    return actor;
}

void TalkTo(LootPlayer& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void CheckOrolak(uint32 phase, uint64 spawn, uint32 guid, bool baseline)
{
    Map frostfire(1116, 401, 0, DIFFICULTY_NONE);
    InstanceMap garrison(1152, 401, 0, DIFFICULTY_NORMAL, nullptr);
    auto giver = FindOrolakActor(garrison, 84967, 344942);
    auto orolak = FindOrolakActor(frostfire, 85106, spawn);
    LootPlayer player(KeepSession(garrison, "Lapidary native probe"), garrison, guid, giver->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(90);
    Accept(player, *giver, Locate);
    Require(player.GetQuestStatus(Locate) == QUEST_STATUS_NONE, "Sazsel skipped the native pendant prerequisite");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(FirstPendant);
    Accept(player, *giver, Locate);
    Require(player.GetQuestStatus(Locate) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Pendant, 1, false),
        "Sazsel did not offer the original quest with its original pendant");

    garrison.RemovePlayerFromMap(&player, false);
    player.ResetMap();
    player.SetMap(&frostfire);
    player.GetSession()->SetMap(&frostfire);
    player.Relocate(orolak->GetNearPosition(30.f, 0.0f));
    Require(frostfire.AddPlayerToMap(&player, false), "The lapidary test player could not enter Frostfire");
    player.SetPhaseId({phase}, false);
    TalkTo(player, *orolak);
    Require(!player.GetQuestObjectiveData(Locate, Credit), "Distant gossip earned quest credit");
    Move(player, orolak->GetPosition());
    if (!baseline)
    {
        player.DestroyItemCount(Pendant, 1, true);
        TalkTo(player, *orolak);
        Require(!player.GetQuestObjectiveData(Locate, Credit), "Orolak accepted a visit without the carried pendant");
        ItemPosCountVec position;
        Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, Pendant, 1) == EQUIP_ERR_OK, "Cannot restore the isolated supplied pendant");
        Require(player.StoreNewItem(position, Pendant, true), "Cannot restore the isolated supplied pendant");
    }

    TalkTo(player, *orolak);
    if (baseline)
    {
        Require(!player.GetQuestObjectiveData(Locate, Credit), "The original Orolak already recognizes the pendant");
        return;
    }

    if (player.GetQuestObjectiveData(Locate, Credit) != 1)
        std::cerr << "Orolak phase=" << phase << " script=" << sObjectMgr->GetScriptName(orolak->GetScriptId()) << " live=" << player.IsAlive()
            << " samePhase=" << player.InSamePhase(orolak) << " LOS=" << player.IsWithinLOSInMap(orolak)
            << " team=" << player.GetTeam() << " item=" << player.GetItemCount(Pendant)
            << " status=" << player.GetQuestStatus(Locate) << " distance=" << player.GetExactDist(orolak)
            << " visible=" << player.canSeeOrDetect(orolak)
            << " interact=" << (player.GetNPCIfCanInteractWith(orolak->GetGUID(), UNIT_NPC_FLAG_NONE) != nullptr) << '\n';
    Require(player.GetQuestObjectiveData(Locate, Credit) == 1 && player.GetQuestStatus(Locate) == QUEST_STATUS_COMPLETE,
        "Actual Orolak gossip did not register the owner");
    TalkTo(player, *orolak);
    Require(player.GetQuestObjectiveData(Locate, Credit) == 1, "Repeated gossip credited Orolak twice");
    Reward(player, *orolak, Locate);
    Require(player.GetQuestRewardStatus(Locate), "Orolak did not reward the actual handoff");
    Accept(player, *orolak, NoPressure);
    Require(player.GetQuestStatus(NoPressure) == QUEST_STATUS_INCOMPLETE, "Orolak lost the original next quest offer");
}

void CheckCraft(uint32 phase, uint64 spawn, uint32 guid, bool baseline)
{
    Map map(1116, 402, 0, DIFFICULTY_NONE);
    auto orolak = FindOrolakActor(map, 85106, spawn);
    LootPlayer player(KeepSession(map, "Orolak craft observer"), map, guid, orolak->GetPosition());
    LootPlayer second(KeepSession(map, "Second Orolak observer"), map, guid + 10, orolak->GetPosition());
    for (LootPlayer* visitor : {&player, &second})
    {
        PrepareVisitor(*visitor, RACE_ORC);
        visitor->SetLevel(90);
        visitor->SetPhaseId({phase}, false);
        Accept(*visitor, *orolak, Diamonds);
        Require(visitor->GetQuestStatus(Diamonds) == QUEST_STATUS_NONE, "Orolak skipped the diamond delivery");
        const_cast<RewardedQuestSet&>(visitor->getRewardedQuests()).insert(NoPressure);
    }

    uint32 const emote = orolak->GetUInt32Value(UNIT_FIELD_EMOTE_STATE);
    Accept(player, *orolak, Diamonds);
    Require(player.GetQuestStatus(Diamonds) == QUEST_STATUS_INCOMPLETE, "Orolak did not offer the last quest");
    Require(!player.GetQuestObjectiveData(Diamonds, CraftCredit), "Acceptance skipped the craft");
    orolak->AI()->UpdateAI(3000);
    if (baseline)
    {
        orolak->AI()->UpdateAI(5000);
        Require(!player.GetQuestObjectiveData(Diamonds, CraftCredit) && orolak->GetUInt32Value(UNIT_FIELD_EMOTE_STATE) == emote,
            "The original version already handled the craft");
        return;
    }

    Require(orolak->GetUInt32Value(UNIT_FIELD_EMOTE_STATE) == EMOTE_STATE_WORK, "Orolak never started the visible work");
    TalkTo(player, *orolak);
    Accept(second, *orolak, Diamonds);
    Move(player, orolak->GetNearPosition(30.f, 0.0f));
    orolak->AI()->UpdateAI(3000);
    Require(!player.GetQuestObjectiveData(Diamonds, CraftCredit) && !second.GetQuestObjectiveData(Diamonds, CraftCredit),
        "A departure or half-finished craft advanced the quest");
    orolak->AI()->UpdateAI(3000);
    Require(second.GetQuestStatus(Diamonds) == QUEST_STATUS_COMPLETE && second.GetQuestObjectiveData(Diamonds, CraftCredit) == 1 &&
        !player.GetQuestObjectiveData(Diamonds, CraftCredit), "The observer did not get independent native craft credit");
    Require(orolak->GetUInt32Value(UNIT_FIELD_EMOTE_STATE) == emote, "The original Orolak emote did not return");

    Move(player, orolak->GetPosition());
    TalkTo(player, *orolak);
    orolak->AI()->UpdateAI(3000);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(Diamonds);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Accept(player, *orolak, Diamonds);
    orolak->AI()->UpdateAI(3000);
    Require(!player.GetQuestObjectiveData(Diamonds, CraftCredit), "A new quest inherited the abandoned craft");
    orolak->AI()->UpdateAI(3000);
    Require(player.GetQuestStatus(Diamonds) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(Diamonds, CraftCredit) == 1,
        "The new attempt did not finish its native craft");
    TalkTo(player, *orolak);
    Reward(player, *orolak, Diamonds);
    Require(player.GetQuestRewardStatus(Diamonds) && player.HasItemCount(111814, 1, false) &&
        player.HasItemCount(115359, 1, false) && player.HasItemCount(115503, 1, false), "The original craft rewards are missing");
}

void RunLapidary()
{
    LoadOrolak();
    bool const baseline = sConfigMgr->GetBoolDefault("NativeOrolakLapidary.Baseline", false);
    bool const craftBaseline = sConfigMgr->GetBoolDefault("NativeOrolakLapidary.CraftBaseline", false);
    if (craftBaseline)
    {
        CheckCraft(3362, 336468, 763, true);
        CheckCraft(3334, 345447, 764, true);
        std::cout << "EXPECTED COUNTERFACTUAL: Orolak did not craft or award the finish spell in either phase\n";
        return;
    }
    CheckOrolak(3362, 336468, 761, baseline);
    CheckOrolak(3334, 345447, 762, baseline);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Orolak did not recognize Sazsel's pendant in either phase\n" :
        "PASS native Orolak handoff in both phases, genuine carried pendant, distance, reward and next offer\n");
    if (!baseline)
    {
        CheckCraft(3362, 336468, 763, false);
        CheckCraft(3334, 345447, 764, false);
        std::cout << "PASS native craft credit and all three rewards, both phases, interruption, two observers and abandonment\n";
    }
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, RunLapidary);
}

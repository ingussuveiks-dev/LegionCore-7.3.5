#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "SmartScriptMgr.h"

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Choosing = 30138, Hatching = 30142, EggMenu = 58225;
constexpr std::array<uint32, 3> Egg{78962, 78960, 78961};
constexpr std::array<uint32, 3> Journey{30139, 30140, 30141};
constexpr std::array<uint32, 3> SceneEgg{58320, 58321, 58322};
constexpr std::array<uint32, 3> SceneHatchling{58324, 58325, 58326};

void LoadEggs(bool original)
{
    LoadBarrensQuests(
#include "NativeCloudSerpentEgg.inc"
        , 8);
    auto edges = WorldDatabase.Query("SELECT ID,NextQuestID,ExclusiveGroup FROM quest_template_addon WHERE ID BETWEEN 30135 AND 30142");
    Require(edges && edges->GetRowCount() == 8, "Missing the original cloud serpent quest graph");
    do
    {
        auto row = edges->Fetch();
        uint32 const id = row[0].GetUInt32();
        Quest* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->ExclusiveGroup = row[2].GetInt32();
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
        if (uint32 const next = row[1].GetUInt32())
            const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(next))->prevQuests.push_back(id);
    } while (edges->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(226897,226428)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 30135 AND 30142");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 30135 AND 30142");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=58225");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=58315");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(58225,58228)) OR (source_type=9 AND entryorguid IN(5822500,5822501,5822502))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=15 AND SourceGroup=58225) OR (SourceTypeOrReferenceId=22 AND SourceEntry=58225) OR "
        "(SourceTypeOrReferenceId=19 AND SourceEntry BETWEEN 30135 AND 30142) OR SourceTypeOrReferenceId=-301380");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    if (!original)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_jade_forest();
        sScriptMgr->SwapScriptContext(true);
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 226898);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{870,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{870,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry, "The original serpent instructor is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(870, entry, guid));
    Require(actor && actor->IsAlive(), "The original serpent instructor did not load");
    return actor;
}

void TalkTo(LootPlayer& player, Creature const& actor)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = actor.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void ChooseReplacement(LootPlayer& player, Creature const& tong, uint8 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = tong.GetGUID();
    select.GossipID = EggMenu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
    Tick(player, 200);
}

void FinishChoosing(LootPlayer& player, Creature const& tong, uint32 egg)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = Choosing;
    reward.QuestGiverGUID = tong.GetGUID();
    reward.ItemChoiceID = egg;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void WatchHatching(LootPlayer& player, Creature& skythorn, Map& map, uint8 color, bool baseline)
{
    Accept(player, skythorn, Hatching);
    if (baseline)
    {
        Require(player.GetQuestStatus(Hatching) == QUEST_STATUS_COMPLETE && !Owned(player, SceneEgg[color]),
            "The original acceptance did not reproduce instant credit without a hatch");
        return;
    }

    auto trainer = Owned(player, 58315);
    auto egg = Owned(player, SceneEgg[color]);
    Require(trainer && egg && player.GetQuestStatus(Hatching) == QUEST_STATUS_INCOMPLETE &&
        trainer->HasQuestObjectScope() && trainer->GetQuestObjectScope().lock() == egg->GetQuestObjectScope().lock(),
        "Accepted hatching did not create its original private trainer and selected egg");
    auto const first = trainer->GetGUID();
    LootPlayer visitor(KeepSession(map, "Unrelated serpent observer"), map, 791 + color, skythorn.GetPosition());
    PrepareVisitor(visitor, RACE_ORC);
    visitor.SetLevel(90);
    Require(!visitor.canSeeOrDetect(egg) && !visitor.canSeeOrDetect(trainer), "Another owner can see the private egg or trainer");
    TalkTo(player, skythorn);
    Require(Owned(player, 58315)->GetGUID() == first, "A repeated interaction restarted the running hatch");
    trainer->AI()->UpdateAI(14000);
    Require(!player.GetQuestObjectiveData(Hatching, 58315) && !Owned(player, SceneHatchling[color]),
        "The egg hatched before its final dialogue");
    Move(player, skythorn.GetNearPosition(50.f, 0.0f));
    trainer->AI()->UpdateAI(6000);
    map.RemoveAllObjectsInRemoveList();
    Require(!map.GetCreature(first) && !Owned(player, SceneEgg[color]) &&
        !player.GetQuestObjectiveData(Hatching, 58315), "Leaving the hatching retained the scene or gave credit");
    Move(player, skythorn.GetPosition());
    TalkTo(player, skythorn);
    trainer = Owned(player, 58315);
    Require(trainer && trainer->GetGUID() != first && Owned(player, SceneEgg[color]), "Returning did not start a fresh private hatch");
    if (color == 0)
    {
        ObjectGuid const abandoned = trainer->GetGUID();
        WorldPackets::Quest::QuestLogRemoveQuest packet{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        packet.Entry = player.FindQuestSlot(Hatching);
        player.GetSession()->HandleQuestLogRemoveQuest(packet);
        Require(trainer->IsQuestObjectExpired(), "Abandonment retained the accepted hatch scope");
        trainer->Update(10);
        map.RemoveAllObjectsInRemoveList();
        Require(!map.GetCreature(abandoned), "The abandoned hatch trainer survived cleanup");
        Accept(player, skythorn, Hatching);
        trainer = Owned(player, 58315);
        Require(trainer && trainer->GetGUID() != abandoned, "The new hatch adopted an abandoned trainer");
    }
    trainer->AI()->UpdateAI(18000);
    Require(!player.GetQuestObjectiveData(Hatching, 58315), "The opening animation skipped actual hatchling publication");
    trainer->AI()->UpdateAI(2000);
    auto hatch = Owned(player, SceneHatchling[color]);
    if (!hatch || player.GetQuestObjectiveData(Hatching, 58315) != 1)
        std::cerr << "Hatch colour=" << unsigned(color) << " actor=" << (hatch != nullptr)
            << " status=" << player.GetQuestStatus(Hatching) << " credit=" << player.GetQuestObjectiveData(Hatching, 58315)
            << " trainer expired=" << trainer->IsQuestObjectExpired() << '\n';
    Require(hatch && hatch->GetQuestObjectScope().lock() == trainer->GetQuestObjectScope().lock() &&
        player.GetQuestObjectiveData(Hatching, 58315) == 1 && player.GetQuestStatus(Hatching) == QUEST_STATUS_COMPLETE,
        "The real colour hatchling did not award the native objective");
    Require(!visitor.canSeeOrDetect(hatch) && !visitor.GetQuestObjectiveData(Hatching, 58315), "Another owner received hatch visibility or credit");
    Reward(player, skythorn, Hatching);
    Require(player.GetQuestRewardStatus(Hatching), "Skythorn did not reward the actual hatch");
}

void CheckEggRoute(Map& map, Creature& tong, Creature& skythorn, uint8 color, bool baseline, bool hatchingBaseline)
{
    LootPlayer player(KeepSession(map, "Cloud serpent egg native probe"), map, 781 + color, tong.GetPosition());
    PrepareVisitor(player, color == 0 ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(90);
    auto& rewarded = const_cast<RewardedQuestSet&>(player.getRewardedQuests());
    rewarded.insert(30137);
    Accept(player, tong, Choosing);
    if (baseline)
    {
        Require(player.GetQuestStatus(Choosing) != QUEST_STATUS_NONE, "The original quest did not reproduce the missing prerequisite");
        return;
    }

    Require(player.GetQuestStatus(Choosing) == QUEST_STATUS_NONE, "One assignment unlocked Choosing the One");
    TalkTo(player, tong);
    ChooseReplacement(player, tong, color);
    Require(!player.HasItemCount(Egg[color], 1, true), "Tong replaced an egg before the original reward");
    rewarded.insert(30135);
    rewarded.insert(30136);
    Accept(player, tong, Choosing);
    Require(player.GetQuestStatus(Choosing) == QUEST_STATUS_COMPLETE, "Tong did not offer the original three-color choice after all the assignments");
    FinishChoosing(player, tong, Egg[color]);
    Require(player.GetQuestRewardStatus(Choosing) && player.HasItemCount(Egg[color], 1, false), "Tong did not award the actual selected egg");
    for (uint8 other = 0; other < Egg.size(); ++other)
        if (other != color)
        {
            Require(!player.HasItemCount(Egg[other], 1, true), "The reward issued a color the player did not choose");
            Accept(player, tong, Journey[other]);
            Require(player.GetQuestStatus(Journey[other]) == QUEST_STATUS_NONE, "The wrong egg unlocked another journey");
        }

    if (color == 0)
    {
        player.DestroyItemCount(Egg[color], 1, true);
        TalkTo(player, tong);
        for (uint8 option = 0; option < Egg.size(); ++option)
            Require(player.PlayerTalkClass->GetGossipMenu().GetItem(option), "A player without a journey could not state the lost color");
        ChooseReplacement(player, tong, color);
        Require(player.HasItemCount(Egg[color], 1, false), "Tong did not replace the stated color before a journey");
    }

    Accept(player, tong, Journey[color]);
    Require(player.GetQuestStatus(Journey[color]) == QUEST_STATUS_COMPLETE, "The original egg did not open its journey");
    player.DestroyItemCount(Egg[color], 1, true);
    TalkTo(player, tong);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() == EggMenu && menu.GetItem(color), "The original quest color did not have a replacement option");
    for (uint8 other = 0; other < Egg.size(); ++other)
        if (other != color)
            Require(!menu.GetItem(other), "A different color is offered after accepting the journey");

    if (color == 0)
    {
        std::vector<uint8> filled;
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (!player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                ItemPosCountVec position;
                position.emplace_back((INVENTORY_SLOT_BAG_0 << 8) | slot, 1);
                Require(player.StoreNewItem(position, 2589, true), "Cannot fill the isolated inventory");
                filled.push_back(slot);
            }
        ChooseReplacement(player, tong, color);
        Require(!player.HasItemCount(Egg[color], 1, true) && player.GetQuestStatus(Journey[color]) == QUEST_STATUS_INCOMPLETE,
            "A full inventory accepted the egg or skipped the journey objective");
        for (uint8 slot : filled)
            player.DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
        TalkTo(player, tong);
    }

    ChooseReplacement(player, tong, color);
    Require(player.HasItemCount(Egg[color], 1, false) && player.GetQuestStatus(Journey[color]) == QUEST_STATUS_COMPLETE &&
        tong.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER), "The native replacement was missing or disabled Tong");
    TalkTo(player, tong);
    ChooseReplacement(player, tong, color);
    Require(player.GetItemCount(Egg[color], true) == 1, "The same egg could be duplicated");
    Move(player, skythorn.GetPosition());
    Reward(player, skythorn, Journey[color]);
    Require(player.GetQuestRewardStatus(Journey[color]) && !player.HasItemCount(Egg[color], 1, true),
        "Skythorn did not accept the original journey and consume the egg");
    Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Hatching), false), "The selected color did not unlock the original hatching quest");
    WatchHatching(player, skythorn, map, color, hatchingBaseline);
    Move(player, tong.GetPosition());
    TalkTo(player, tong);
    ChooseReplacement(player, tong, color);
    Require(!player.HasItemCount(Egg[color], 1, true), "A completed delivery granted another egg");
}

void RunEggs()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.Baseline", false);
    bool const hatchingBaseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.HatchingBaseline", false);
    LoadEggs(baseline || hatchingBaseline);
    Map map(870, 403, 0, DIFFICULTY_NONE);
    auto tong = FindActor(map, 58225, 226897);
    auto skythorn = FindActor(map, 58228, 226428);
    for (uint8 color = 0; color < (baseline ? 1 : Egg.size()); ++color)
        CheckEggRoute(map, *tong, *skythorn, color, baseline, hatchingBaseline);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Egg Collection by itself opened Choosing the One\n" :
        "PASS native serpent egg reward and same-color replacements, three branches, all prerequisites and Skythorn handoff\n");
    if (!baseline)
        std::cout << (hatchingBaseline ? "EXPECTED COUNTERFACTUAL: accepting the hatch gave immediate credit without any original actor\n" :
            "PASS actual native egg and hatchling actors, all colours, separate visibility, interruption, retry and reward\n");
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, RunEggs);
}

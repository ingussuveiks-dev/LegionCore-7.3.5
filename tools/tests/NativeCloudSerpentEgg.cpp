#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "MoveSpline.h"
#include "ScenePackets.h"
#include "SmartScriptMgr.h"
#include <fstream>

void AddSC_the_jade_forest();

struct SerpentSceneInstancesTag
{
    using Type = std::unordered_map<uint32, uint32> Player::*;
    friend Type Access(SerpentSceneInstancesTag);
};
template struct FixtureAccess<SerpentSceneInstancesTag, &Player::m_sceneInstanceID>;

namespace
{
constexpr uint32 Choosing = 30138, Hatching = 30142, EggMenu = 58225;
constexpr uint32 Growing = 30143, YoungPooped = 31704, AdultPooped = 31716, WindbladeMenu = 58420;
constexpr uint32 GrowthScene = 218, GrowthInstructor = 58572;
constexpr std::array<uint32, 3> Egg{78962, 78960, 78961};
constexpr std::array<uint32, 3> Journey{30139, 30140, 30141};
constexpr std::array<uint32, 3> SceneEgg{58320, 58321, 58322};
constexpr std::array<uint32, 3> SceneHatchling{58324, 58325, 58326};
constexpr std::array<uint32, 3> PenHatchling{65669, 65670, 65671};
constexpr std::array<uint32, 3> PenAdult{65672, 65673, 65674};

void LoadEggs(bool original, bool pen, bool growth = false, bool field = false)
{
    LoadBarrensQuests(
#include "NativeCloudSerpentEgg.inc"
        , 12);
    auto edges = WorldDatabase.Query("SELECT ID,NextQuestID,ExclusiveGroup,RequiredMinRepFaction,RequiredMinRepValue,SpecialFlags "
        "FROM quest_template_addon WHERE ID BETWEEN 30135 AND 30143 OR ID IN(30156,31704,31716)");
    Require(edges && edges->GetRowCount() == 12, "Missing the original cloud serpent quest graph");
    do
    {
        auto row = edges->Fetch();
        uint32 const id = row[0].GetUInt32();
        Quest* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        quest->ExclusiveGroup = row[2].GetInt32();
        quest->RequiredMinRepFaction = row[3].GetUInt16();
        quest->RequiredMinRepValue = row[4].GetInt32();
        quest->SetSpecialFlag(row[5].GetUInt8());
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, id);
        if (uint32 const next = row[1].GetUInt32())
            if (Quest* nextQuest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(next)))
                nextQuest->prevQuests.push_back(id);
    } while (edges->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE "
        "guid IN(226897,226428,226405,226427,226795,226798,261578) OR guid BETWEEN 400820 AND 400824");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest BETWEEN 30135 AND 30143 OR quest IN(30156,31704,31716)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest BETWEEN 30135 AND 30143 OR quest IN(30156,31704,31716)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(58225,58420)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=58315");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(58225,58228,58420)) OR (source_type=9 AND entryorguid IN(5822500,5822501,5822502))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=15 AND SourceGroup IN(58225,58420)) OR (SourceTypeOrReferenceId=22 AND SourceEntry=58225) OR "
        "(SourceTypeOrReferenceId=19 AND SourceEntry BETWEEN 30135 AND 30142) OR SourceTypeOrReferenceId=-301380");
    if (field)
        WorldDatabase.DirectExecute("DELETE FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=58420 AND SourceEntry=1");
    if (pen)
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
            "WHERE Entry IN(65711,67084) AND Item IN(89052,89053)");
    if (growth)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene AS SELECT * FROM legion_world.spell_scene WHERE MiscValue=218");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_scene_event AS SELECT * FROM legion_world.spell_scene_event WHERE MiscValue=218");
    }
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
    if (growth)
        sSpellMgr->LoadSpellScene();
    if (pen)
    {
        sSpellMgr->LoadSpellBonusess();
        sSpellMgr->LoadSpellProcEvents();
        sSpellMgr->LoadSpellProcs();
        sSpellMgr->LoadSpellPrcoCheck();
        Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 4, "The original Siftworm loot rows did not load");
        HashMapHolder<Pet>::SetSize(10000);
    }

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400825);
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

Creature* FindPenSerpent(Map& map, uint32 entry)
{
    uint64 const guid = entry == 65674 ? 261578 : 400820 + (entry - 65669);
    auto serpent = FindActor(map, entry, guid);
    float const floor = map.GetHeight(serpent->GetPositionX(), serpent->GetPositionY(), serpent->GetPositionZ() + 3.f, true, 6.f);
    if (std::abs(floor - serpent->GetPositionZ()) >= .35f)
        std::cerr << "Serpent pen terrain height " << floor << '\n';
    Require(serpent->GetAreaId() == 5931 && std::abs(floor - serpent->GetPositionZ()) < .35f,
        "The pen serpent is off the Arboretum terrain");
    return serpent;
}

void CollectFieldLoot(LootPlayer& player, Map& map, uint32 item, uint32 entry, uint32 required)
{
    static uint32 wormGuid = 30000;
    for (uint32 kill = 0; kill < 150 && player.GetItemCount(item) < required; ++kill)
    {
        Actor worm(&map, entry, ++wormGuid, player.GetNearPosition(1.f, 0.f));
        Require(map.AddToMap(static_cast<Creature*>(&worm)), "The native field mob could not be published");
        worm.LowerPlayerDamageReq(uint32(worm.GetMaxHealth()));
        worm.SetLootRecipient(&player);
        if (kill % 2)
        {
            LootPet pet(player, map);
            pet.Kill(&worm, false);
        }
        else
            player.Kill(&worm, false);

        Require(worm.getDeathState() == CORPSE, "The field mob lacked its native corpse");
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = worm.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        WorldPackets::Loot::LootResponse response;
        worm.loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        if (!response.Items.empty())
        {
            Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == item,
                "The field mob dropped an item outside the requested quest state");
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({worm.loot.GetGUID(), response.Items.front().LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = worm.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        player.RemoveLoot(worm.GetGUID());
    }
    Require(player.GetItemCount(item) >= required, "Native field combat and looting could not supply the quest items");
}

uint32 ActiveGrowthScene(Player const& player)
{
    for (auto const& [instance, scene] : player.*Access(SerpentSceneInstancesTag{}))
        if (scene == GrowthScene)
            return instance;
    return 0;
}

void SelectGrowth(LootPlayer& player, Creature const& windblade)
{
    TalkTo(player, windblade);
    Require(player.PlayerTalkClass->GetGossipMenu().GetMenuId() == WindbladeMenu &&
        player.PlayerTalkClass->GetGossipMenu().GetItem(0), "Windblade did not offer her original growth dialogue");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = windblade.GetGUID();
    select.GossipID = WindbladeMenu;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void ConfirmGrowth(LootPlayer& player, LootPlayer& visitor, Creature& windblade, Map& map, uint8 color)
{
    uint32 instance = ActiveGrowthScene(player);
    auto trainer = Owned(player, GrowthInstructor);
    auto serpent = Owned(player, 58526 + color);
    Require(instance && trainer && serpent && player.GetQuestStatus(Growing) == QUEST_STATUS_INCOMPLETE &&
        trainer->HasQuestObjectScope() && trainer->GetQuestObjectScope().lock() == serpent->GetQuestObjectScope().lock(),
        "The original scene and matching private actors were not published before quest credit");
    Move(visitor, windblade.GetPosition());
    Require(!visitor.canSeeOrDetect(trainer) && !visitor.canSeeOrDetect(serpent), "Another owner saw private flight actors");
    SelectGrowth(player, windblade);
    Require(ActiveGrowthScene(player) == instance && Owned(player, GrowthInstructor) == trainer,
        "Repeating the dialogue restarted the scene");

    WorldPackets::Scene::SceneTriggerEvent forged{WorldPacket(CMSG_SCENE_TRIGGER_EVENT)};
    forged.SceneInstanceID = instance;
    forged.Event = "complete";
    player.GetSession()->HandleSceneTriggerEvent(forged);
    Require(!player.GetQuestObjectiveData(Growing, GrowthInstructor), "A string event forged scene completion");

    WorldPackets::Scene::SceneInstance terminal{WorldPacket(CMSG_SCENE_PLAYBACK_COMPLETE)};
    terminal.SceneInstanceID = instance;
    if (color == 0)
    {
        Move(player, windblade.GetNearPosition(50.f, 0.f));
        trainer->AI()->UpdateAI(100);
        map.RemoveAllObjectsInRemoveList();
        player.GetSession()->HandleScenePlaybackComplete(terminal);
        Require(!ActiveGrowthScene(player) && !Owned(player, 58526) && !player.GetQuestObjectiveData(Growing, GrowthInstructor),
            "Leaving the ridge let a stale scene grant credit");
        Move(player, windblade.GetPosition());
        SelectGrowth(player, windblade);
        uint32 const retry = ActiveGrowthScene(player);
        Require(retry && retry != instance, "Returning could not start a fresh Windblade scene");
        player.GetSession()->HandleScenePlaybackComplete(terminal);
        Require(ActiveGrowthScene(player) == retry && player.GetQuestStatus(Growing) == QUEST_STATUS_INCOMPLETE,
            "A previous instance completed the new scene");
        terminal.SceneInstanceID = retry;
        trainer = Owned(player, GrowthInstructor);
        serpent = Owned(player, 58526);
    }

    Require(trainer && serpent && serpent->movespline->Finalized(), "The matching adult skipped the opening dialogue");
    trainer->AI()->UpdateAI(2000);
    Require(!serpent->movespline->Finalized() && !player.GetQuestObjectiveData(Growing, GrowthInstructor),
        "The original flight did not start or gave early credit");
    if (color == 1)
        player.GetSession()->HandleScenePlaybackCanceled(terminal);
    else
        player.GetSession()->HandleScenePlaybackComplete(terminal);
    player.GetSession()->HandleScenePlaybackComplete(terminal);
    map.RemoveAllObjectsInRemoveList();
    Require(!ActiveGrowthScene(player) && !Owned(player, GrowthInstructor) && !Owned(player, 58526 + color) &&
        player.GetQuestObjectiveData(Growing, GrowthInstructor) == 1, "The native terminal receipt did not credit and clean up once");
}

void CheckPen(LootPlayer& player, Map& map, uint8 color, bool growth)
{
    auto young = FindPenSerpent(map, PenHatchling[color]);
    auto adult = FindPenSerpent(map, PenAdult[color]);
    auto other = FindPenSerpent(map, PenHatchling[(color + 1) % PenHatchling.size()]);
    auto wrongAdult = FindPenSerpent(map, PenAdult[(color + 1) % PenAdult.size()]);
    auto anli = FindActor(map, 58564, 226427);
    auto windblade = FindActor(map, 58420, 226405);
    Move(player, young->GetPosition());
    Require(player.GetNPCIfCanInteractWith(young->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == young &&
        !player.canSeeOrDetect(adult) && !player.canSeeOrDetect(other) &&
        !player.GetNPCIfCanInteractWith(other->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER), "A hatch exposed an incorrect colour or age");
    LootPlayer visitor(KeepSession(map, "Unrelated serpent pen visitor"), map, 794 + color, young->GetPosition());
    PrepareVisitor(visitor, RACE_ORC);
    visitor.SetLevel(90);
    Require(!visitor.canSeeOrDetect(young) && !visitor.canSeeOrDetect(adult), "A visitor saw a serpent without a hatch");
    Accept(visitor, *adult, AdultPooped);
    Require(visitor.GetQuestStatus(AdultPooped) == QUEST_STATUS_NONE, "An unrelated visitor accepted the adult serpent quest");
    Accept(player, *other, YoungPooped);
    Require(player.GetQuestStatus(YoungPooped) == QUEST_STATUS_NONE, "A foreign same-stage actor accepted a hidden NPC packet");
    Accept(player, *young, YoungPooped);
    Require(player.GetQuestStatus(YoungPooped) == QUEST_STATUS_INCOMPLETE &&
        player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(30156), false) && young->hasQuest(30156),
        "The selected hatchling did not provide its original dailies");
    CollectFieldLoot(player, map, 89052, 65711, 5);
    Require(player.GetQuestStatus(YoungPooped) == QUEST_STATUS_COMPLETE, "Five tiny bags did not complete the young serpent quest");
    Reward(player, *other, YoungPooped);
    Require(player.GetItemCount(89052) == 5, "A foreign pen actor took native quest items");

    auto faction = sFactionStore.LookupEntry(1271);
    Move(player, anli->GetPosition());
    player.GetReputationMgr().SetReputation(faction, 20999);
    Accept(player, *anli, Growing);
    Require(player.GetQuestStatus(Growing) == QUEST_STATUS_NONE, "A single point below Revered unlocked growth");
    player.GetReputationMgr().SetReputation(faction, 21000);
    Move(visitor, anli->GetPosition());
    visitor.GetReputationMgr().SetReputation(faction, 21000);
    Accept(visitor, *anli, Growing);
    Require(visitor.GetQuestStatus(Growing) == QUEST_STATUS_NONE, "Revered alone unlocked growth without a hatch");
    Accept(player, *anli, Growing);
    Require(player.GetQuestStatus(Growing) == QUEST_STATUS_INCOMPLETE, "Hatch plus Revered did not unlock the original quest");
    Move(player, windblade->GetPosition());
    SelectGrowth(player, *windblade);
    if (growth)
        ConfirmGrowth(player, visitor, *windblade, map, color);
    else
        Require(!ActiveGrowthScene(player) && player.GetQuestObjectiveData(Growing, GrowthInstructor) == 1,
            "The original fixture did not reproduce immediate dialogue credit without the scene");
    Require(player.GetQuestStatus(Growing) == QUEST_STATUS_COMPLETE, "The real growth dialogue did not complete the milestone");
    Reward(player, *windblade, Growing);
    Require(player.GetQuestRewardStatus(Growing), "Windblade did not reward the growth quest");

    Move(player, adult->GetPosition());
    Require(player.GetNPCIfCanInteractWith(adult->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == adult &&
        !player.canSeeOrDetect(young) && !player.canSeeOrDetect(wrongAdult) && adult->hasQuest(30156),
        "The pen serpent did not grow in the same colour or lost Feeding Time");
    Reward(player, *young, YoungPooped);
    Require(player.GetItemCount(89052) == 5, "The hidden prior stage could take the daily items");
    Reward(player, *adult, YoungPooped);
    Require(player.GetQuestStatus(YoungPooped) == QUEST_STATUS_REWARDED && !player.HasItemCount(89052, 1),
        "The adult serpent did not accept the already-complete young daily");
    Accept(player, *adult, AdultPooped);
    Require(player.GetQuestStatus(AdultPooped) == QUEST_STATUS_INCOMPLETE, "The adult serpent did not offer its original daily");
    CollectFieldLoot(player, map, 89053, 67084, 5);
    Require(player.GetQuestStatus(AdultPooped) == QUEST_STATUS_COMPLETE, "Five big bags did not complete the adult serpent quest");
    Reward(player, *adult, AdultPooped);
    Require(player.GetQuestStatus(AdultPooped) == QUEST_STATUS_REWARDED && !player.HasItemCount(89053, 1) &&
        !player.SatisfyQuestDay(sQuestDataStore->GetQuestTemplate(AdultPooped), false), "The adult daily bypassed native item consumption or daily lock");
}

void CheckLegacyPen(Map& map, bool baseline)
{
    auto adult = FindActor(map, 65674, 261578);
    auto anli = FindActor(map, 58564, 226427);
    LootPlayer player(KeepSession(map, "Legacy serpent pen probe"), map, 808, adult->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    if (baseline)
    {
        Accept(player, *adult, AdultPooped);
        Move(player, anli->GetPosition());
        Accept(player, *anli, Growing);
        Require(player.GetQuestStatus(AdultPooped) == QUEST_STATUS_INCOMPLETE &&
            player.GetQuestStatus(Growing) == QUEST_STATUS_INCOMPLETE, "The original admission did not reproduce both premature offers");
        return;
    }

    // Load the ordinary incomplete status a pre-fix character could already have saved.
    player.AddQuest(sQuestDataStore->GetQuestTemplate(AdultPooped), adult);
    Require(!player.GetQuestRewardStatus(Hatching) && player.canSeeOrDetect(adult), "An already accepted legacy daily lost its receiver");
    CollectFieldLoot(player, map, 89053, 65711, 5);
    Reward(player, *adult, AdultPooped);
    Require(!player.canSeeOrDetect(adult) && !player.GetQuestRewardStatus(Hatching) &&
        player.GetQuestStatus(AdultPooped) == QUEST_STATUS_REWARDED && !player.HasItemCount(89053, 1),
        "Legacy daily completion left an exposed pen or awarded a hatch");
}

void CheckEggRoute(Map& map, Creature& tong, Creature& skythorn, uint8 color, bool baseline, bool hatchingBaseline, bool pen, bool growth)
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
    if (pen)
        CheckPen(player, map, color, growth);
}

void CheckAdultFieldSources(bool baseline)
{
    constexpr uint32 Pile = 214863, Bag = 89053, FirstSpawn = 19616260, LastSpawn = 19616279;
    LoadEggs(false, false, false, true);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE pooped_gameobject LIKE legion_world.gameobject");
    WorldDatabase.DirectExecute("INSERT INTO pooped_gameobject SELECT * FROM legion_world.gameobject WHERE id=214863 AND guid NOT BETWEEN 19616260 AND 19616279");
    WorldDatabase.DirectExecute("ALTER TABLE pooped_gameobject RENAME TO gameobject");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=43370");
    if (!baseline)
    {
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "The adult serpent field migration is missing");
        std::string sql;
        for (std::string line; std::getline(input, line);)
            if (line.rfind("--", 0) != 0)
                sql += line + '\n';
        for (unsigned pass = 0; pass < 2; ++pass)
        {
            std::istringstream commands(sql);
            for (std::string command; std::getline(commands, command, ';');)
                if (command.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(command.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original adult pile loot was not loaded");
    auto spawnCount = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE id=214863 AND map=870 AND areaId=5931");
    Require(bool(spawnCount) && spawnCount->Fetch()[0].GetUInt64() == (baseline ? 0 : 20), "Unexpected adult field source count after migration replay");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: the pre-repair world has no full-size Arboretum piles\n";
        return;
    }

    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTriggered();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, LastSpawn + 1);
    sObjectMgr->LoadGameobjects();
    Map map(870, 403, 0, DIFFICULTY_NONE);
    auto adult = FindPenSerpent(map, PenAdult.front());
    LootPlayer player(KeepSession(map, "Adult field source probe"), map, 787, adult->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    player.SetRewardedQuest(Hatching);
    player.SetRewardedQuest(Growing);
    player.SetRewardedQuest(Journey.front());
    player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(1271), 21000);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    Accept(player, *adult, AdultPooped);
    Require(player.GetQuestStatus(AdultPooped) == QUEST_STATUS_INCOMPLETE, "The appropriate adult did not offer the original daily");

    LootPlayer visitor(KeepSession(map, "Visitor without adult daily"), map, 788, adult->GetPosition());
    PrepareVisitor(visitor, RACE_HUMAN);
    visitor.SetLevel(90);
    for (uint32 guid = FirstSpawn; guid <= LastSpawn; ++guid)
    {
        auto data = sObjectMgr->GetGOData(guid);
        Require(data && data->id == Pile && data->spawntimesecs == 300, "The adult field spawn did not load");
        if (guid >= FirstSpawn + 5)
            continue;
        map.LoadGrid(data->posX, data->posY);
        auto pile = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(870, Pile, guid));
        Require(pile && pile->GetGOInfo()->GetLockId() == 1852, "The adult pile does not have its original lock");
        Move(player, pile->GetPosition());
        Move(visitor, pile->GetPosition());
        for (unsigned elapsed = 0; pile->getLootState() == GO_NOT_READY && elapsed < 20000; elapsed += 500)
            pile->Update(500);
        Require(pile->ActivateToQuest(&player) && !pile->ActivateToQuest(&visitor), "The quest-only pile is available to the wrong player");
        Require(player.CastSpell(pile, 3365, false) == SPELL_CAST_OK, "The original opening spell did not start");
        Tick(player, 6000);
        Require(player.GetLootGUID() == pile->GetGUID(), "Opening did not create an actual loot session");
        WorldPackets::Loot::LootResponse response;
        pile->loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Bag && response.Items.front().Quantity == 1,
            "The original pile did not provide exactly one large bag");
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.emplace_back(pile->loot.GetGUID(), response.Items.front().LootListID);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        Require(player.GetItemCount(Bag) == guid - FirstSpawn + 1, "A repeated loot packet changed the count");
        player.GetSession()->DoLootRelease(pile->GetGUID());
    }
    Require(player.GetQuestStatus(AdultPooped) == QUEST_STATUS_COMPLETE, "Five bags did not complete the original daily");
    Move(player, adult->GetPosition());
    Reward(player, *adult, AdultPooped);
    Require(player.GetQuestStatus(AdultPooped) == QUEST_STATUS_REWARDED && !player.HasItemCount(Bag, 1),
        "The original adult did not consume the bags at reward");
    std::cout << "PASS 20 restored field objects, visitor quest lock, five native opening and loot packets, duplicate rejection and daily reward\n";
}

void RunEggs()
{
    if (!sConfigMgr->GetStringDefault("NativeChoTea.Migration", "").empty())
    {
        CheckAdultFieldSources(sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false));
        return;
    }
    bool const baseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.Baseline", false);
    bool const hatchingBaseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.HatchingBaseline", false);
    bool const pen = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.Pen", false);
    bool const penBaseline = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.PenBaseline", false);
    bool const growth = sConfigMgr->GetBoolDefault("NativeCloudSerpentEgg.GrowthScene", false);
    LoadEggs(baseline || hatchingBaseline || penBaseline, pen, growth);
    Map map(870, 403, 0, DIFFICULTY_NONE);
    if (penBaseline)
    {
        CheckLegacyPen(map, true);
        std::cout << "EXPECTED COUNTERFACTUAL: unhatched low-reputation players could accept the adult daily and the growth quest\n";
        return;
    }
    auto tong = FindActor(map, 58225, 226897);
    auto skythorn = FindActor(map, 58228, 226428);
    for (uint8 color = 0; color < (baseline ? 1 : Egg.size()); ++color)
        CheckEggRoute(map, *tong, *skythorn, color, baseline, hatchingBaseline, pen, growth);
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Egg Collection by itself opened Choosing the One\n" :
        "PASS native serpent egg reward and same-color replacements, three branches, all prerequisites and Skythorn handoff\n");
    if (!baseline)
        std::cout << (hatchingBaseline ? "EXPECTED COUNTERFACTUAL: accepting the hatch gave immediate credit without any original actor\n" :
            "PASS actual native egg and hatchling actors, all colours, separate visibility, interruption, retry and reward\n");
    if (pen)
    {
        CheckLegacyPen(map, false);
        std::cout << "PASS pen across all three colours, wrong-actor packet denial, Revered growth, loot and both daily rewards, and saved legacy recovery\n";
    }
    if (growth)
        std::cout << "PASS Windblade scene 218 with three private adult actors, native end/skip and stale receipt rejection\n";
}
}

#ifndef CLOUD_SERPENT_EGG_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, RunEggs);
}
#endif

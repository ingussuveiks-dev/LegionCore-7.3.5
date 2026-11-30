#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include <chrono>
#include <thread>

namespace
{
struct ItemRoute
{
    uint32 Quest;
    uint32 Item;
    uint32 Spell;
    uint32 Giver;
    uint32 GiverSpawn;
    uint32 Target;
    uint32 TargetSpawn;
    uint32 Credit;
    uint32 Required;
    uint32 Following;
    Races Race;
};

constexpr ItemRoute ItemRoutes[] =
{
    {26066, 56794, 78315, 42023, 143399, 11915, 142681, 42024, 6, 26068, RACE_ORC},
    {25847, 56069, 77526, 11858, 143416, 11910, 143201, 41351, 12, 25848, RACE_NIGHTELF}
};

void LoadItemRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeStonetalonItemTargets.inc"
    );
    Require(rows && rows->GetRowCount() == 5, "The two item quests, prerequisite and continuations must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(26069);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    for (auto const& route : ItemRoutes)
    {
        auto quest = indexed[route.Quest];
        Require(quest && quest->SourceItemId == route.Item, "The quest must provide the actual item");
        if (route.Quest == 26066)
            quest->prevQuests.push_back(26067);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", route.Quest);
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", route.Quest);
        Require(addon && objective && objective->GetRowCount() == 1, "The authentic prerequisite and objective are required");
        Require(objective->Fetch()[4].GetUInt32() == route.Credit && objective->Fetch()[5].GetUInt32() == route.Required,
            "The original credit and objective quantity are required");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        quest->LoadQuestObjective(objective->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1 AND zoneId=406 "
        "AND (guid IN(143416,143399) OR id IN(11910,11911,11913,11915,11917,11918))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(25847,25848,26066,26068)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(25847,26066)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE "
        "(source_type=0 AND entryorguid IN(11858,11910,11911,11913,11915,11917,11918,42023,42024)) OR "
        "(source_type=9 AND entryorguid IN(1191500,1191501,1191700,1191701,1191800,1191801))");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSmartScriptMgr->LoadSmartAIFromDB();
    for (uint32 id : {1191501u, 1191700u, 1191801u})
    {
        std::cout << "CASE subdual list=" << id;
        for (auto const& row : sSmartScriptMgr->GetScript(id, SMART_SCRIPT_TYPE_TIMED_ACTIONLIST))
            std::cout << ' ' << row.event_id << '/' << row.GetEventType() << '/' << row.GetActionType();
        std::cout << std::endl;
    }
}

SpellCastResult CheckItemTarget(LootPlayer& player, ItemRoute const& route, Unit& target)
{
    auto item = player.GetItemByEntry(route.Item);
    auto info = sSpellMgr->GetSpellInfo(route.Spell);
    Require(item && info && info->HasEffect(SPELL_EFFECT_DUMMY), "The genuine carried Stonetalon item and native spell must load");
    TriggerCastData castData;
    castData.castItem = item;
    Spell spell(&player, info, castData);
    WorldPackets::Spells::SpellCastRequest request;
    request.Target.Flags = TARGET_FLAG_UNIT;
    request.Target.Unit = target.GetGUID();
    spell.m_targets = SpellCastTargets(&player, request);
    return spell.CheckCast(true);
}

void SendItem(LootPlayer& player, ItemRoute const& route, Creature& target)
{
    auto item = player.GetItemByEntry(route.Item);
    Require(item, "The actual quest item must remain in the player's bag during the quest");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = route.Spell;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, route.Spell, target.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = target.GetGUID();
    GameTime::UpdateGameTimers();
    player.GetSession()->HandleUseItemOpcode(packet);
    for (uint32 sample = 0; sample < 30; ++sample)
    {
        Tick(player, 100);
        target.Update(100);
    }
}

void CheckProgression(LootPlayer& player, LootPlayer& bystander, Creature& giver, ItemRoute const& route, bool tapBaseline)
{
    bool const whip = route.Quest == 26066;
    auto rows = WorldDatabase.Query(whip ?
        "SELECT guid,id,position_x,position_y,position_z,orientation FROM creature WHERE id IN(11915,11917,11918) ORDER BY guid" :
        "SELECT guid,id,position_x,position_y,position_z,orientation FROM creature WHERE id IN(11910,11911,11913) ORDER BY guid");
    Require(rows && rows->GetRowCount() >= route.Required, "The original placed targets must provide a full attempt");
    uint32 completed = 0;
    GuidUnorderedSet subordinates;
    do
    {
        auto row = rows->Fetch();
        Position spot{row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat(), row[5].GetFloat()};
        SupplyMove(player, spot);
        auto target = player.GetMap()->GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, row[1].GetUInt32(), row[0].GetUInt32()));
        Require(target && target->IsAlive(), "The normal placed target did not enter the grid");
        target->SetLootRecipient(&bystander);
        Require(target->GetLootRecipient() == &bystander, "The unrelated player's existing loot tap did not resolve");
        SendItem(player, route, *target);
        bool actionCompleted = false;
        if (whip)
        {
            size_t const before = subordinates.size();
            std::list<Creature*> found;
            player.GetCreatureListWithEntryInGrid(found, route.Credit, 20.0f);
            for (Creature* subordinate : found)
                if (auto summon = subordinate->ToTempSummon(); summon && summon->GetSummonerGUID() == player.GetGUID())
                    subordinates.insert(subordinate->GetGUID());
            Require(subordinates.size() <= before + 1, "One whip cast produced more than one subdued companion");
            actionCompleted = subordinates.size() == before + 1;
        }
        else
            actionCompleted = target->GetVirtualItemId(0) == (target->GetEntry() == 11913 ? 18873u : 18867u);

        auto credit = player.GetQuestObjectiveData(route.Quest, route.Credit);
        auto otherCredit = bystander.GetQuestObjectiveData(route.Quest, route.Credit);
        if (tapBaseline && actionCompleted)
        {
            Require(credit == 0 && otherCredit == 1, "The stock loot-recipient counterfactual did not reproduce");
            std::cout << "EXPECTED_BROKEN quest=" << route.Quest << " the actual item user lost credit to an unrelated loot tap\n";
            return;
        }
        completed += actionCompleted;
        if (credit != completed || otherCredit)
            std::cout << "CASE target=" << target->GetEntry() << " owner=" << credit << " other=" << otherCredit
                << " expected=" << completed << " completed native action=" << actionCompleted << std::endl;
        Require(credit == completed && !otherCredit, "Quest credit did not match the actual action and its eligible item user");
        if (completed < route.Required)
            std::this_thread::sleep_for(std::chrono::milliseconds(whip ? 1100 : 3100));
    } while (completed < route.Required && rows->NextRow());
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE && completed == route.Required,
        "The full sequence of native item uses did not complete the quest");

    SupplyMove(player, giver);
    ObjectGuid otherCompanion;
    if (whip)
    {
        Require(bystander.CastSpell(&bystander, 78327, false) == SPELL_CAST_OK, "An unrelated native companion could not be created");
        Tick(bystander, 300);
        Require(bystander.GetSummonList(42024)->size() == 1, "The unrelated player needs a separate genuine companion");
        otherCompanion = bystander.GetSummonList(42024)->front();
    }
    GuidUnorderedSet returning;
    for (auto guid : subordinates)
        if (Creature* subordinate = player.GetMap()->GetCreature(guid); subordinate && subordinate->IsInWorld())
        {
            player.GetMap()->CreatureRelocation(subordinate, giver.GetPositionX(), giver.GetPositionY(), giver.GetPositionZ(), giver.GetOrientation());
            returning.insert(guid);
        }
    if (whip)
    {
        player.GetMap()->MoveAllCreaturesInMoveList();
        for (auto guid : returning)
        {
            auto subordinate = player.GetMap()->GetCreature(guid);
            Require(subordinate && giver.IsWithinDistInMap(subordinate, 60.0f), "The released companion must reach Devo's cleanup radius");
        }
    }
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = route.Quest;
    reward.QuestGiverGUID = giver.GetGUID();
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(route.Quest) && !player.HasItemCount(route.Item, 1) &&
        player.GetNextQuest(giver.GetGUID(), sQuestDataStore->GetQuestTemplate(route.Quest)) == sQuestDataStore->GetQuestTemplate(route.Following),
        "The original reward, temporary item removal or next quest failed");
    if (whip)
    {
        Require(!returning.empty(), "The owned companions must be present for cleanup at Devo");
        auto updateReturn = [](Creature& companion)
        {
            for (uint32 elapsed = 0; elapsed < 12000 && !companion.IsDespawn(); elapsed += 100)
                companion.Update(100);
        };
        for (auto guid : returning)
            if (Creature* subordinate = player.GetMap()->GetCreature(guid))
            {
                updateReturn(*subordinate);
                Require(subordinate->IsDespawn(), "Devo did not despawn a returned companion of the rewarded player");
            }
        auto untouched = player.GetMap()->GetCreature(otherCompanion);
        Require(untouched, "The unrelated companion disappeared at the other player's turn-in");
        updateReturn(*untouched);
        Require(!untouched->IsDespawn(), "Devo cleaned up a companion belonging to an unrelated player");
    }
    std::cout << "PASS quest=" << route.Quest << " full native count=" << completed << " and real turn-in\n";
}

void CheckRoute(ItemRoute const& route, bool baseline, bool tapBaseline)
{
    auto position = [](uint32 spawn)
    {
        auto data = sObjectMgr->GetCreatureData(spawn);
        Require(data, "A real placed Stonetalon actor is missing");
        return Position{data->posX, data->posY, data->posZ, data->orientation};
    };
    auto start = position(route.GiverSpawn);
    auto spot = position(route.TargetSpawn);
    Map map(1, 300, 0, DIFFICULTY_NONE);
    LootPlayer player(SupplySession(), map, route.Quest, start);
    player.SetRace(route.Race);
    player.setFactionForRace(route.Race);
    player.SetLevel(28);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.Giver, route.GiverSpawn));
    Require(giver && giver->hasQuest(route.Quest), "The real questgiver does not offer the quest");
    if (route.Quest == 26066)
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(26067);
    GiveSupply(player, route.Item, 1);
    SupplyMove(player, spot);
    auto target = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, route.Target, route.TargetSpawn));
    Require(target, "The original spell target is not in the map");
    auto stale = CheckItemTarget(player, route, *target);
    SupplyMove(player, start);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = route.Quest;
    accept.QuestGiverGUID = giver->GetGUID();
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The real Stonetalon quest acceptance failed");
    SupplyMove(player, spot);
    Actor unrelated(&map, 299, route.Quest + 1, spot);
    Require(map.AddToMap(static_cast<Creature*>(&unrelated)), "Unrelated-target control could not enter the map");
    unrelated.setFaction(target->getFaction());
    auto wrong = CheckItemTarget(player, route, unrelated);
    auto correct = CheckItemTarget(player, route, *target);
    std::cout << "CASE quest=" << route.Quest << " without quest=" << unsigned(stale) << " unrelated=" << unsigned(wrong)
        << " correct=" << unsigned(correct) << std::endl;
    Require(correct == SPELL_CAST_OK, "The proper target and accepted quest must permit the item cast");
    if (baseline)
        Require(stale == SPELL_CAST_OK && wrong == SPELL_CAST_OK, "The stock admission counterfactual did not reproduce");
    else
    {
        Require(stale == SPELL_FAILED_BAD_TARGETS && wrong == SPELL_FAILED_BAD_TARGETS, "The spell let an unauthorized target or quest state through");
        AbandonSupply(player, route.Quest);
        Require(!player.HasItemCount(route.Item, 1), "The temporary item stayed after abandonment");
        SupplyMove(player, *giver);
        player.GetSession()->HandleQuestGiverAcceptQuest(accept);
        LootPlayer bystander(SupplySession(), map, route.Quest + 2000, start);
        bystander.SetRace(route.Race);
        bystander.setFactionForRace(route.Race);
        bystander.SetLevel(28);
        bystander.InitDisplayIds();
        bystander.GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            bystander.SetFloatValue(field, 1.0f);
        if (route.Quest == 26066)
            const_cast<RewardedQuestSet&>(bystander.getRewardedQuests()).insert(26067);
        bystander.GetSession()->HandleQuestGiverAcceptQuest(accept);
        Require(bystander.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The unrelated player needs an independent accepted quest");
        CheckProgression(player, bystander, *giver, route, tapBaseline);
    }
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The test needs the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadItemRoutes();
        bool baseline = sConfigMgr->GetBoolDefault("NativeStonetalonItemTargets.Baseline", false);
        bool tapBaseline = sConfigMgr->GetBoolDefault("NativeStonetalonItemTargets.TapBaseline", false);
        for (auto const& route : ItemRoutes)
            CheckRoute(route, baseline, tapBaseline);
        if (baseline)
            std::cout << "EXPECTED_BROKEN released item casts admit stale quests and unrelated targets\n";
        else if (!tapBaseline)
            std::cout << "PASS admission, progression, item-user credit and actual turn-in for both Stonetalon spells\n";
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

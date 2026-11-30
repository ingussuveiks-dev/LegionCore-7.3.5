#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "SpellPackets.h"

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
    Races Race;
};

constexpr ItemRoute ItemRoutes[] =
{
    {25847, 56069, 77526, 11858, 143416, 11910, 143201, RACE_NIGHTELF},
    {26066, 56794, 78315, 42023, 143399, 11915, 142681, RACE_ORC}
};

void LoadItemRoutes()
{
    auto rows = WorldDatabase.Query(
#include "NativeStonetalonItemTargets.inc"
    );
    Require(rows && rows->GetRowCount() == std::size(ItemRoutes) + 1, "The two original item quests and the kobold prerequisite must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(26069);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    for (auto const& route : ItemRoutes)
    {
        auto quest = new Quest(rows->Fetch());
        Require(quest->Id == route.Quest && quest->SourceItemId == route.Item, "The quest must provide the actual item");
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
        if (route.Quest == 26066)
            quest->prevQuests.push_back(26067);
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", route.Quest);
        auto objective = WorldDatabase.PQuery("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
            "FROM quest_objectives WHERE QuestID=%u", route.Quest);
        Require(addon && objective && objective->GetRowCount() == 1, "The authentic prerequisite and objective are required");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        quest->LoadQuestObjective(objective->Fetch());
        quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
        rows->NextRow();
    }
    auto previous = new Quest(rows->Fetch());
    Require(previous->Id == 26067, "The original kobold prerequisite is missing");
    indexed[previous->Id] = previous;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(previous->Id, previous);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=1 AND zoneId=406 "
        "AND guid IN(143201,142681,143416,143399)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(25847,26066)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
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

void CheckRoute(ItemRoute const& route, bool baseline)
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
        for (auto const& route : ItemRoutes)
            CheckRoute(route, baseline);
        std::cout << (baseline ? "EXPECTED_BROKEN released item casts admit stale quests and unrelated targets\n" :
            "PASS quest, actual carried item and target admission for both Stonetalon spells\n");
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

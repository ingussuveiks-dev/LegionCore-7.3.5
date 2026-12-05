#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 Legion = 1220, NatureCall = 38384, OrdinaryLore = 38381, DruidLore = 44106;
constexpr uint32 FollowUps[] = {38225, 38235};
constexpr uint32 Aranelle = 94179, Elothir = 91066;
constexpr uint64 AranelleSpawn = 285080, ElothirSpawn = 287181;

void LoadLore(bool baseline)
{
    LoadBarrensQuests(
#include "NativeArchdruidOfLore.inc"
        , 5);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon "
        "WHERE ID IN(38225,38235,38381,38384,44106)");
    Require(addons && addons->GetRowCount() == 5, "The original lore quest eligibility records are missing");
    do
    {
        Field* fields = addons->Fetch();
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, quest->GetQuestId());
    } while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(285080,287181)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38225,38235,38381,44106)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(38225,38235,38381,44106)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(38225,38235,38381,44106)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts AS SELECT * FROM legion_world.quest_start_scripts WHERE id=44106");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sScriptDataStore->LoadQuestStartScripts();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Legion,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Legion,{}}});
}

void CheckLore()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeArchdruidOfLore.Baseline", false);
    LoadLore(baseline);
    Map map(Legion, 4410600, 0, DIFFICULTY_NONE);
    map.LoadGrid(2262.59f, 6609.82f);
    map.LoadGrid(2386.07f, 6914.49f);
    auto aranelle = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, Aranelle, AranelleSpawn));
    auto elothir = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Legion, Elothir, ElothirSpawn));
    Require(aranelle && elothir && aranelle->hasQuest(OrdinaryLore) && elothir->hasInvolvedQuest(OrdinaryLore) &&
        elothir->hasInvolvedQuest(DruidLore), "The original quest actors did not load");
    auto druidLore = sQuestDataStore->GetQuestTemplate(DruidLore);
    auto ordinaryLore = sQuestDataStore->GetQuestTemplate(OrdinaryLore);
    Require(aranelle->hasQuest(DruidLore) != baseline, "Aranelle's original Druid offer relation did not match the data under test");
    if (baseline)
    {
        std::cout << "EXPECTED COUNTERFACTUAL: Aranelle did not offer the original Druid introduction\n";
        return;
    }

    for (uint8 race : {RACE_NIGHTELF, RACE_TAUREN, RACE_HUMAN, RACE_UNDEAD_PLAYER})
    {
        bool const druid = race == RACE_NIGHTELF || race == RACE_TAUREN;
        uint32 const offered = druid ? DruidLore : OrdinaryLore;
        LootPlayer player(KeepSession(map, "Archdruid of Lore visitor"), map, 4410600 + race, aranelle->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, druid ? CLASS_DRUID : CLASS_WARRIOR);
        PrepareVisitor(player, race);
        player.SetLevel(100);
        Require(!player.CanTakeQuest(druidLore, false) && !player.CanTakeQuest(ordinaryLore, false),
            "The introductions were offered before Nature's Call");
        player.SetRewardedQuest(NatureCall);
        Require(player.CanTakeQuest(druidLore, false) == druid && player.CanTakeQuest(ordinaryLore, false) != druid,
            "The player did not see exactly the introduction for their class");
        Accept(player, *aranelle, offered);
        Advance(player, 400);
        Require(player.GetQuestStatus(offered) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(offered),
            "The initial event did not mark the original travel quest ready for turn-in");
        for (auto next : FollowUps)
            Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(next), false),
                "A follow-up became available before Elothir's reward");
        Move(player, elothir->GetPosition());
        Reward(player, *elothir, offered);
        Require(player.GetQuestRewardStatus(offered), "Elothir did not reward the matching introduction");
        for (auto next : FollowUps)
        {
            Require(elothir->hasQuest(next) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(next), false),
                "A matching rewarded introduction did not unlock the original follow-ups");
            Accept(player, *elothir, next);
            Require(player.IsActiveQuest(next), "Elothir did not accept the unlocked follow-up");
        }
        std::cout << "PASS Archdruid of Lore quest " << offered << " and both follow-ups, race " << unsigned(race) << '\n';
    }
    LootPlayer veteran(KeepSession(map, "Druid from the earlier quest route"), map, 4410690, aranelle->GetPosition());
    veteran.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
    PrepareVisitor(veteran, RACE_NIGHTELF);
    veteran.SetLevel(100);
    veteran.SetRewardedQuest(NatureCall);
    // Reproduce a Druid's still-active ordinary introduction from an older build.
    veteran.AddQuestAndCheckCompletion(ordinaryLore, aranelle);
    Require(veteran.GetQuestStatus(OrdinaryLore) == QUEST_STATUS_COMPLETE,
        "The earlier quest log state was not reproduced");
    Move(veteran, elothir->GetPosition());
    Reward(veteran, *elothir, OrdinaryLore);
    Require(veteran.GetQuestRewardStatus(OrdinaryLore), "An older active Druid could not turn in the ordinary introduction");
    Require(!veteran.CanTakeQuest(druidLore, false), "An older reward from the ordinary route offered the Druid variant a second time");
    for (auto next : FollowUps)
        Require(veteran.CanTakeQuest(sQuestDataStore->GetQuestTemplate(next), false), "The older reward no longer unlocked the next quests");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLore, false); }
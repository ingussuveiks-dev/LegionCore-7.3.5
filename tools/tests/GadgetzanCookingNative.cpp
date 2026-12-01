#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 Cooking = 185;
constexpr uint32 ClamletteQuest = 13825;
constexpr uint32 ClamletteReward = 64081;

void LoadCooking()
{
    LoadBarrensQuests(
#include "NativeGadgetzanCooking.inc"
        , 3);
    for (uint32 id : {6611,6612,13825})
    {
        auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        auto addon = WorldDatabase.PQuery("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
            "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
            "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=%u", id);
        Require(bool(addon), "Original cooking skill and follow-up data are missing");
        quest->LoadQuestTemplateAddon(addon->Fetch());
        if (quest->NextQuestID > 0)
            if (auto successor = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(uint32(quest->NextQuestID))))
                successor->prevQuests.push_back(int32(id));
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(264325,82192,108634)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(6611,6612,13825)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(6611,6612,13825)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    Require(sObjectMgr->LoadTrinityStrings(), "The native city channel texts could not be loaded");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    HashMapHolder<Creature>::SetSize(264326);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
}

Creature* CookingActor(Map& map, uint32 entry, uint64 guid)
{
    auto placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "The original cook is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto cook = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
    Require(cook && cook->isQuestGiver(), "The original cook cannot interact as a questgiver");
    return cook;
}

void CheckCookingRoute(uint8 race, uint32 questId, uint32 instructor, uint64 instructorSpawn, uint32 recipe)
{
    Map eastern(0, 300, 0, DIFFICULTY_NONE);
    Map kalimdor(1, 300, 0, DIFFICULTY_NONE);
    auto& startMap = race == RACE_HUMAN ? eastern : kalimdor;
    auto giver = CookingActor(startMap, instructor, instructorSpawn);
    auto dirge = CookingActor(kalimdor, 40589, 108634);
    LootPlayer player(KeepSession(startMap, "Gadgetzan cooking quest"), startMap, 661100 + race, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(35);
    player.SetSkill(Cooking, 3, 224, 225);
    Accept(player, *giver, questId);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_NONE, "A profession breadcrumb bypassed cooking 225");
    player.SetSkill(Cooking, 3, 225, 225);
    Accept(player, *giver, questId);
    Require(player.GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && !player.HasSpell(recipe), "The faction cook did not give the native route at 225");
    if (&startMap != &kalimdor)
    {
        startMap.RemovePlayerFromMap(&player, false);
        player.SetMap(&kalimdor);
        player.Relocate(dirge->GetPosition());
        Require(kalimdor.AddPlayerToMap(&player, false), "Could not reach Gadgetzan on the original map");
    }
    else
        Move(player, dirge->GetPosition());
    Accept(player, *dirge, ClamletteQuest);
    Require(player.GetQuestStatus(ClamletteQuest) == QUEST_STATUS_NONE, "Dirge gave the recipe before the native breadcrumb was turned in");
    Reward(player, *dirge, questId);
    Require(player.GetQuestRewardStatus(questId), "The original Dirge could not receive the faction's breadcrumb");
    Accept(player, *dirge, ClamletteQuest);
    Require(player.GetQuestStatus(ClamletteQuest) == QUEST_STATUS_COMPLETE, "The genuine breadcrumb did not open the recipe follow-up");
    Reward(player, *dirge, ClamletteQuest);
    Advance(player, 1000);
    Require(player.GetQuestRewardStatus(ClamletteQuest) && player.HasSpell(recipe), "The original follow-up did not teach the real recipe");
    std::cout << "PASS Gadgetzan cooking quest=" << questId << " original trainer, 225 skill, Dirge turn-in and recipe=" << recipe << '\n';
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, []
    {
        LoadCooking();
        auto reward = sSpellMgr->GetSpellInfo(ClamletteReward);
        Require(reward && reward->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original reward is not a recipe lesson");
        CheckCookingRoute(RACE_HUMAN, 6612, 5159, 82192, reward->GetEffect(EFFECT_0)->TriggerSpell);
        CheckCookingRoute(RACE_ORC, 6611, 3399, 264325, reward->GetEffect(EFFECT_0)->TriggerSpell);
    });
}

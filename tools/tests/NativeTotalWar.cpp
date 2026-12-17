#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 Story = 27747, Daily = 28872, AleKeg = 206195, Credit = 46551, Smash = 86855;

void Click(LootPlayer& player, GameObject& keg)
{
    player.SetMovedUnit(&player);
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = keg.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckTotalWar()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(27747,28872)");
    LoadBarrensQuests(sql.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=153102");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=0 AND id=206195");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(27747,28872)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(27747,28872)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 154000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 14620200);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    auto map = std::make_unique<Map>(0, 320, 0, DIFFICULTY_NONE);
    auto source = sObjectMgr->GetCreatureData(153102);
    Require(source && source->id == 46318, "Harkkan must retain his original spawn");
    map->LoadGrid(source->posX, source->posY);
    auto giver = map->GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 46318, 153102));
    Require(giver, "Harkkan did not publish");

    auto getKeg = [&](uint64 guid) -> GameObject&
    {
        auto spawn = sObjectMgr->GetGOData(guid);
        Require(spawn && spawn->id == AleKeg, "Ale keg spawn not loaded");
        map->LoadGrid(spawn->posX, spawn->posY);
        auto keg = map->GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, AleKeg, guid));
        Require(keg && keg->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER && keg->GetGOInfo()->spellCaster.spell == Smash,
            "The native spellcaster object must keep the original action");
        return *keg;
    };

    LootPlayer story(KeepSession(*map, "Total War story"), *map, 49, giver->GetPosition());
    LootPlayer daily(KeepSession(*map, "Total War daily"), *map, 50, giver->GetPosition());
    LootPlayer outsider(KeepSession(*map, "Total War visitor"), *map, 51, giver->GetPosition());
    for (auto player : {&story, &daily, &outsider})
    {
        PrepareVisitor(*player, RACE_ORC);
        player->SetLevel(85);
    }
    Accept(story, *giver, Story);
    Require(story.GetQuestStatus(Story) == QUEST_STATUS_INCOMPLETE, "Harkkan did not offer the original quest");

    auto& first = getKeg(106691);
    Move(story, first.GetPosition());
    first.Update(10000);
    Require(first.getLootState() == GO_READY, "The original keg did not finish its normal initialization");
    if (baseline)
    {
        Click(story, first);
        Require(story.GetCurrentSpell(CURRENT_GENERIC_SPELL), "The original keg must start its two-second effect");
        Tick(story, 2150);
        Require(!story.GetCurrentSpell(CURRENT_GENERIC_SPELL) && story.GetQuestObjectiveData(Story, Credit) == 0,
            "The missing objective credit did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL: the original cast completes without counting the keg\n";
        return;
    }

    Accept(daily, *giver, Daily);
    Require(daily.GetQuestStatus(Daily) == QUEST_STATUS_INCOMPLETE, "Harkkan did not offer the daily variant");
    Move(outsider, first.GetPosition());
    Click(outsider, first);
    Require(!outsider.GetCurrentSpell(CURRENT_GENERIC_SPELL) && first.getLootState() == GO_READY,
        "A player without the quest consumed the keg");
    Require(story.CastSpell(&story, Smash, true) != SPELL_CAST_OK, "A cast without an actual keg was admitted");
    Move(story, giver->GetPosition());
    Click(story, first);
    Require(!story.GetCurrentSpell(CURRENT_GENERIC_SPELL), "Distant interaction was admitted");
    Move(story, first.GetPosition());
    Click(story, first);
    Require(story.GetCurrentSpell(CURRENT_GENERIC_SPELL), "Native keg cast did not start");
    Tick(story, 500);
    story.InterruptNonMeleeSpells(false, Smash);
    Tick(story, 2150);
    Require(story.GetQuestObjectiveData(Story, Credit) == 0 && first.getLootState() == GO_READY,
        "An interrupted cast consumed the keg or counted it");

    Click(story, first);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = story.FindQuestSlot(Story);
    story.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Tick(story, 2150);
    Require(story.GetQuestStatus(Story) == QUEST_STATUS_NONE && first.getLootState() == GO_READY,
        "Leaving the quest during the cast consumed its objective");
    Move(story, giver->GetPosition());
    Accept(story, *giver, Story);
    Move(story, first.GetPosition());

    Move(daily, first.GetPosition());
    Click(story, first);
    Click(daily, first);
    Tick(story, 2150);
    Tick(daily, 2150);
    Require(story.GetQuestObjectiveData(Story, Credit) == 1 && daily.GetQuestObjectiveData(Daily, Credit) == 0,
        "Two casts consumed the same keg or credited the wrong character");
    first.Update(10000);
    Require(!first.isSpawned(), "The consumed keg was not scheduled to respawn");
    Click(story, first);
    Tick(story, 2150);
    Require(story.GetQuestObjectiveData(Story, Credit) == 1, "A despawned keg counted twice");

    for (auto route : {std::make_pair(&story, Story), std::make_pair(&daily, Daily)})
    {
        int32 done = route.first->GetQuestObjectiveData(route.second, Credit);
        for (auto guid : {106692u,106693u,106694u,14620020u,14620021u,14620022u,14620023u,14620024u,14620025u,14620026u,
            14620027u,14620028u,14620029u,14620030u,14620031u,14620032u,14620033u,14620034u,14620035u,14620036u,14620037u})
        {
            if (done == 10)
                break;
            auto& keg = getKeg(guid);
            if (!keg.isSpawned())
                continue;
            Move(*route.first, keg.GetPosition());
            keg.Update(10000);
            Click(*route.first, keg);
            Require(route.first->GetCurrentSpell(CURRENT_GENERIC_SPELL), "An available historical keg could not be used");
            Tick(*route.first, 2150);
            Require(route.first->GetQuestObjectiveData(route.second, Credit) == ++done, "Keg did not count exactly once");
            keg.Update(10000);
        }
        Require(route.first->GetQuestStatus(route.second) == QUEST_STATUS_COMPLETE, "Ten kegs did not complete the quest");
        Move(*route.first, giver->GetPosition());
        Reward(*route.first, *giver, route.second);
        if (route.second == Story)
            Require(story.GetQuestRewardStatus(Story), "Harkkan did not reward the story quest");
        else
        {
            Require(daily.GetDailyQuestStatus(Daily) == QUEST_STATUS_REWARDED, "Harkkan did not reward the daily quest");
            Accept(daily, *giver, Daily);
            Require(daily.GetQuestStatus(Daily) == QUEST_STATUS_REWARDED, "The rewarded daily was accepted before reset");
        }
        std::cout << "PASS ten genuine keg uses and turn-in " << route.second << '\n';
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTotalWar, false); }

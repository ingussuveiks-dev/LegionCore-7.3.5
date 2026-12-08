#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "AchievementMgr.h"
#include "NPCPackets.h"
#include "QuestPackets.h"

namespace
{
constexpr uint32 GorgrondMap = 1116, QuestId = 33544, Previous = 33543, Ripfist = 84176, Devourer = 79416;
constexpr uint32 RipfistSpawn = 343552, BetaItem = 111478;
constexpr std::array<uint32, 8> Kills{{ 301881, 301883, 301887, 301888, 301891, 301892, 301896, 301898 }};

void Claim(LootPlayer& player)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{ WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD) };
    reward.QuestGiverGUID = player.GetGUID();
    reward.QuestID = QuestId;
    reward.ItemChoiceID = 0;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
}

void CheckGorgrond()
{
    bool const counterfactual = sConfigMgr->GetBoolDefault("GorenGorenGone.Counterfactual", false);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template", "ID IN(33543,33544)");
    ShadowWorldTable("quest_objectives", "QuestID IN(33543,33544)");
    ShadowWorldTable("quest_template_addon", "ID IN(33543,33544)");
    ShadowWorldTable("creature", "id IN(84176,79416) AND map=1116");
    ShadowWorldTable("creature_queststarter", "quest IN(33543,33544)");
    ShadowWorldTable("creature_questender", "quest IN(33543,33544)");
    ShadowWorldTable("creature_loot_template", "Entry=79416 OR Item=111478");
    if (counterfactual)
        WorldDatabase.DirectExecute("UPDATE quest_template SET Flags=Flags & ~65536 WHERE ID=33544");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    for (auto const* sql : { "SET SESSION TRANSACTION READ WRITE", "CREATE TEMPORARY TABLE gorgrond_character_seed LIKE characters",
        "CREATE TEMPORARY TABLE characters LIKE gorgrond_character_seed" })
    {
        CharacterDatabase.DirectExecute(sql);
        CharacterDatabase.Execute(sql);
    }

    LoadBarrensQuests(
#include "NativeGorenGorenGone.inc"
        , 2);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sAchievementMgr->LoadCriteriaList();
    sAchievementMgr->LoadAchievementCriteriaData();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    LootIdSet loaded;
    Require(LootTemplates_Creature.LoadAndCollectLootIds(loaded) > 0, "The original creature loot did not load");

    auto const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
    Require(quest && quest->GetObjectives().size() == 1 && quest->GetObjectives()[0].ObjectID == Devourer &&
        quest->GetObjectives()[0].Amount == Kills.size(), "The released eight-kill objective changed");
    auto const* starterItem = sObjectMgr->GetItemTemplate(BetaItem);
    Require(starterItem && starterItem->GetStartQuestID() == QuestId, "The historical beta item link changed");
    auto loot = WorldDatabase.Query("SELECT COUNT(*) FROM creature_loot_template WHERE Item=111478");
    Require(loot && loot->Fetch()[0].GetUInt32() == 0, "The retired starter unexpectedly has creature loot");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{GorgrondMap, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{GorgrondMap, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 360000);
    Map map(GorgrondMap, 300, 0, DIFFICULTY_NONE);
    auto* ripfist = new Creature();
    Require(ripfist->LoadCreatureFromDB(RipfistSpawn, &map) && ripfist->GetEntry() == Ripfist,
        "Ripfist's actual questgiver could not be loaded");
    LootPlayer player(KeepSession(map, "Ripfist route"), map, 3354401, ripfist->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(110);
    Require(!player.CanTakeQuest(quest, false), "The quest offered before The Laughing Skull");
    player.SetRewardedQuest(Previous);
    Require(player.CanTakeQuest(quest, false), "Ripfist did not admit his released predecessor");
    player.SetPhaseId(ripfist->GetPhases(), false);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{ WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST) };
    accept.QuestGiverGUID = ripfist->GetGUID();
    accept.QuestID = QuestId;
    player.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.HasItemCount(BetaItem, 1),
        "The original questgiver did not start the quest independently of the beta item");
    Claim(player);
    Require(!player.GetQuestRewardStatus(QuestId), "The quest rewarded before the required kills");

    uint32 count = 0;
    for (auto const guid : Kills)
    {
        auto* spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn && spawn->id == Devourer, "The original Acidtooth Devourer spawn data changed");
        map.LoadGrid(spawn->posX, spawn->posY);
        auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(GorgrondMap, Devourer, guid));
        Require(actor && actor->IsAlive(), "The original Acidtooth Devourer grid spawn did not load");
        player.SetPhaseId(actor->GetPhases(), false);
        player.Relocate(actor->GetPosition());
        actor->SetLootRecipient(&player);
        actor->LowerPlayerDamageReq(uint32(actor->GetMaxHealth()));
        player.Kill(actor, false);
        Advance(player, 150);
        Require(player.GetQuestObjectiveData(QuestId, Devourer) == ++count, "Native combat did not record one kill");
        map.RemoveFromMap(actor, true);
    }
    Advance(player, 1200);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The eighth native kill did not complete the objective");
    Require(!player.IsWithinDistInMap(ripfist, INTERACTION_DISTANCE), "Remote turn-in fixture is still near Ripfist");
    Claim(player);
    if (counterfactual)
    {
        Require(!player.GetQuestRewardStatus(QuestId), "The original absent UI-alert turn-in did not reproduce");
        std::cout << "BASELINE removing the existing flag blocked the remote quest reward\n";
    }
    else
    {
        Require(player.GetQuestRewardStatus(QuestId), "The remote quest reward packet was refused after eight kills");
        uint64 const money = player.GetMoney();
        Claim(player);
        Require(player.GetMoney() == money, "Repeating the remote reward packet granted a second reward");
        std::cout << "PASS Ripfist offer, eight real deaths and exactly one UI-alert reward\n";
    }
    map.RemoveFromMap(ripfist, true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGorgrond, false); }

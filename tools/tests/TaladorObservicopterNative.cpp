#define LEGION_MINING_DEPOSITS_SUPPORT_ONLY
#include "LegionMiningWorldQuestsNative.cpp"
#include "QuestPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 Draenor = 1116, Intro = 36801, ObsoleteIntro = 34684;
constexpr uint32 First = 34087, Second = 34096, Battle = 34088;
constexpr uint32 MageTower = 34711, Armory = 34981, EarlyTower = 34875, EarlyArmory = 35045;
constexpr uint32 Sloan = 86442, Maraad = 75803, Thaelin = 75874;
constexpr uint32 FirstCamera = 77335, SecondCamera = 77413;
constexpr uint32 FirstCredit = 88849, SecondCredit = 88847;

void LoadTalador(bool fixed)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowWorldTable("quest_template_addon", "ID IN(36801,34684,34087,34088,34089,34090,34094,34095,34096,34959,34711,34981,34875,35045)");
    ShadowWorldTable("creature_queststarter", "quest IN(36801,34684,34087,34088,34089,34090,34096)");
    ShadowWorldTable("creature_questender", "quest IN(36801,34684,34087,34088,34089,34090,34096)");
    ShadowWorldTable("creature_template", "entry IN(77335,77413,86442,75803,75874)");
    ShadowWorldTable("creature", "guid IN(378799,378796,377220,378803,375414,377221)");
    ShadowWorldTable("creature_addon", "guid IN(378799,378796,377220,378803,375414,377221)");
    ShadowWorldTable("phase_definitions", "zoneId=6662 AND entry IN(31,37)");
    ShadowWorldTable("conditions", "(SourceTypeOrReferenceId=19 AND SourceEntry IN(36801,34087,34089,34090,34096)) OR "
        "(SourceTypeOrReferenceId=18 AND SourceGroup IN(77335,77413)) OR "
        "(SourceTypeOrReferenceId=23 AND SourceGroup=6662 AND SourceEntry IN(31,37))");
    ShadowWorldTable("npc_spellclick_spells", "npc_entry IN(77335,77413)");
    ShadowWorldTable("spell_scene", "MiscValue IN(476,506,508)");
    if (fixed)
    {
        std::string const file = sConfigMgr->GetStringDefault("TaladorObservicopter.Migration", "");
        Require(!file.empty(), "Specify a private migration file");
        ApplyMigration(file);
        ApplyMigration(file);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadBarrensQuests(
#include "TaladorObservicopter.inc"
        , 14);
    auto next = WorldDatabase.Query("SELECT ID,NextQuestID FROM quest_template_addon WHERE NextQuestID<>0");
    while (next)
    {
        Field* row = next->Fetch();
        int32 const target = row[1].GetInt32();
        if (auto* definition = sQuestDataStore->GetQuestTemplate(abs(target)))
        {
            int32 const source = row[0].GetInt32();
            const_cast<Quest*>(definition)->prevQuests.push_back(target < 0 ? -source : source);
        }
        if (!next->NextRow())
            break;
    }
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 378804);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureAddons();
    sObjectMgr->LoadPhaseDefinitions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadNPCSpellClickSpells();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellScene();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Draenor,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Draenor,{}}});
}

Creature* Actor(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    if (!placement)
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Draenor, entry, spawn));
}

void Visit(LootPlayer& player, Creature const& npc)
{
    player.UpdatePosition(npc.GetPosition(), true);
    player.GetPhaseMgr().NotifyStoresReloaded();
    Advance(player, 400);
}

void Accept(LootPlayer& player, Creature& npc, uint32 quest)
{
    WorldPackets::Quest::QuestGiverAcceptQuest request{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    request.QuestGiverGUID = npc.GetGUID();
    request.QuestID = quest;
    player.GetSession()->HandleQuestGiverAcceptQuest(request);
    Advance(player, 400);
}

void Reward(LootPlayer& player, Creature& npc, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward request{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    request.QuestGiverGUID = npc.GetGUID();
    request.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(request);
    Advance(player, 200);
}

void Click(LootPlayer& player, Creature& npc)
{
    WorldPackets::Spells::SpellClick request{WorldPacket(CMSG_SPELL_CLICK)};
    request.SpellClickUnitGuid = npc.GetGUID();
    player.GetSession()->HandleSpellClick(request);
    Advance(player, 1000);
    npc.Update(1000);
}

void CheckTalador()
{
    bool const fixed = !sConfigMgr->GetStringDefault("TaladorObservicopter.Migration", "").empty();
    LoadTalador(fixed);
    Map map(Draenor, 36801, 0, DIFFICULTY_NONE);
    auto* sloan = Actor(map, Sloan, 378799);
    auto* maraad = Actor(map, Maraad, 378796);
    auto* thaelin = Actor(map, Thaelin, 377220);
    auto* firstCamera = Actor(map, FirstCamera, 378803);
    auto* secondCamera = Actor(map, SecondCamera, 377221);
    Require(sloan && maraad && thaelin && firstCamera && secondCamera, "The original Talador actors did not load");
    Require(bool(Actor(map, SecondCamera, 375414)) != fixed, "The co-located second Observicopter duplicate has the wrong visibility");
    Require(sloan->hasQuest(Intro) && !sloan->hasQuest(ObsoleteIntro) && maraad->hasInvolvedQuest(Intro) &&
        maraad->hasQuest(First) && thaelin->hasQuest(Second), "Talador actor relations are incomplete");
    for (auto outpost : {MageTower, Armory})
    {
        LootPlayer player(KeepSession(map, "Talador outpost visitor"), map, 368010 + outpost - MageTower, sloan->GetPosition());
        PrepareVisitor(player, RACE_HUMAN);
        player.SetLevel(94);
        Visit(player, *sloan);
        auto* intro = sQuestDataStore->GetQuestTemplate(Intro);
        auto* first = sQuestDataStore->GetQuestTemplate(First);
        Require(!player.CanTakeQuest(intro, false) && !player.CanTakeQuest(first, false), "The chapter became available before either outpost");
        player.SetRewardedQuest(outpost == MageTower ? EarlyTower : EarlyArmory);
        bool const early = player.CanTakeQuest(intro, false);
        player.SetRewardedQuest(outpost);
        bool const later = player.CanTakeQuest(intro, false);
        std::cout << "DATA Talador with prior " << outpost << " early=" << early << " later=" << later << std::endl;
        if (!fixed)
            Require(early && later, "The early-outpost offer did not reproduce");
        else
            Require(!early && later, "The released outpost branch did not unlock the original offer");
        Accept(player, *sloan, Intro);
        Require(player.GetQuestStatus(Intro) == QUEST_STATUS_COMPLETE, "Sloan did not start One Step Ahead");
        Visit(player, *maraad);
        Reward(player, *maraad, Intro);
        Require(player.GetQuestRewardStatus(Intro) && player.CanTakeQuest(first, false), "Maraad did not unlock Through the Looking Glass");
        for (auto sibling : {34089u,34090u})
            Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(sibling), false) != fixed,
                "The follow-up side quests have the wrong availability before the first scene");
        Accept(player, *maraad, First);
        Visit(player, *firstCamera);
        Require(player.InSamePhase(firstCamera) && player.GetQuestStatus(First) == QUEST_STATUS_INCOMPLETE &&
            !player.InSamePhase(secondCamera), "The first Observicopter is not exclusively available for the first quest");
        Click(player, *firstCamera);
        Require(player.HasSceneStatus(506, SCENE_LAUNCH) && player.GetQuestObjectiveData(First, FirstCredit) == 1 &&
            player.GetQuestStatus(First) == QUEST_STATUS_COMPLETE, "The first native Observicopter spell did not launch its scene and credit");
        Visit(player, *maraad);
        Reward(player, *maraad, First);
        Require(player.GetQuestRewardStatus(First) && player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Battle), false),
            "The original scene quest turn-in did not unlock combat at Mor'gran Logworks");
        for (auto sibling : {34089u,34090u})
            Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(sibling), false),
                "The first scene did not unlock the original side quests");
        auto* second = sQuestDataStore->GetQuestTemplate(Second);
        Require(!player.CanTakeQuest(second, false), "The second scene opened before its equipment quest");
        player.SetRewardedQuest(34094);
        Require(player.CanTakeQuest(second, false) != fixed, "The second scene is available before both combat branches finish");
        player.SetRewardedQuest(34095);
        Require(player.CanTakeQuest(second, false) != fixed, "The second scene is available before Dreadpiston");
        player.SetRewardedQuest(34959);
        Visit(player, *thaelin);
        Accept(player, *thaelin, Second);
        Visit(player, *secondCamera);
        Require(player.InSamePhase(secondCamera) && !player.InSamePhase(firstCamera) &&
            player.GetQuestStatus(Second) == QUEST_STATUS_INCOMPLETE, "The second scene actor is not in its original quest phase");
        if (fixed)
        {
            Position tooFar = secondCamera->GetPosition();
            tooFar.RelocateOffset(Position(20.f, 0.f, 0.f));
            player.UpdatePosition(tooFar, true);
            Click(player, *secondCamera);
            Require(player.GetQuestObjectiveData(Second, SecondCredit) == 0 && !player.HasSceneStatus(476, SCENE_LAUNCH),
                "Out-of-range observation started the second scene");
            Visit(player, *secondCamera);
            Click(player, *firstCamera);
            Require(player.GetQuestObjectiveData(Second, SecondCredit) == 0, "The first telescope affected the second objective");
        }
        Click(player, *secondCamera);
        Require(player.HasSceneStatus(476, SCENE_LAUNCH) && player.GetQuestObjectiveData(Second, SecondCredit) == 1 &&
            player.GetQuestStatus(Second) == QUEST_STATUS_COMPLETE, "The second native Observicopter spell did not launch its scene and credit");
        Visit(player, *thaelin);
        Reward(player, *thaelin, Second);
        Require(player.GetQuestRewardStatus(Second), "Thaelin did not accept the second scene turn-in");
        std::cout << (fixed ? "PASS" : "BASELINE") << " Talador route from outpost " << outpost << " through both native Observicopter scenes\n";
    }
    if (fixed)
    {
        LootPlayer veteran(KeepSession(map, "Talador prior starter"), map, 368019, sloan->GetPosition());
        PrepareVisitor(veteran, RACE_HUMAN);
        veteran.SetLevel(94);
        veteran.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(Intro), sloan);
        Visit(veteran, *maraad);
        Reward(veteran, *maraad, Intro);
        Require(veteran.GetQuestRewardStatus(Intro), "An already accepted One Step Ahead lost its handoff");
        veteran.RemoveRewardedQuest(Intro);
        veteran.SetRewardedQuest(ObsoleteIntro);
        Require(veteran.CanTakeQuest(sQuestDataStore->GetQuestTemplate(First), false), "Older Talador receipts cannot continue");
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTalador, false); }

#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "IllidariStand.h"

void AddSC_faronaar_chain();

namespace
{
using namespace IllidariStand;
constexpr uint32 Arrival = 41220, OrdinaryIntro = 38834;
constexpr uint32 ChoseKayn = 40374, ChoseAltruis = 40375;
constexpr uint32 Khadgar = 93337, KhadgarSpawn = 338231;
constexpr uint32 FollowUps[] = {37653, 37658};

void LoadStand(bool baseline)
{
    LoadBarrensQuests(
#include "NativeIllidariStand.inc"
        , 7);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon "
        "WHERE ID IN(37653,37658,38834,40374,40375,41220,44137)");
    Require(addons && addons->GetRowCount() == 7, "The Illidari Stand quest dependencies did not load");
    do
    {
        Field* fields = addons->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        quest->LoadQuestTemplateAddon(fields);
        if (quest->ExclusiveGroup)
            sQuestDataStore->mExclusiveQuestGroups.emplace(quest->ExclusiveGroup, quest->GetQuestId());
    } while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(271100,271101,338231,11039840) OR (id=90317 AND map=1220)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38834,44137,37653,37658)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(38834,44137)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(38834,44137,37653,37658)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts AS SELECT * FROM legion_world.quest_start_scripts WHERE id IN(38834,44137)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, AltruisSpawn + 1);
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_faronaar_chain();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sScriptDataStore->LoadQuestStartScripts();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{IllidariStand::Map,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{IllidariStand::Map,{}}});
}

void CheckStand()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeIllidariStand.Baseline", false);
    LoadStand(baseline);
    ::Map map(IllidariStand::Map, 4413700, 0, DIFFICULTY_NONE);
    map.LoadGrid(-79.1267f, 6859.22f);
    map.LoadGrid(-103.434f, 6961.33f);
    auto* khadgar = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(IllidariStand::Map, Khadgar, KhadgarSpawn));
    auto* kayn = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(IllidariStand::Map, Kayn, KaynSpawn));
    auto* altruis = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(IllidariStand::Map, Altruis, AltruisSpawn));
    Require(khadgar && kayn && khadgar->hasQuest(OrdinaryIntro) && kayn->hasInvolvedQuest(OrdinaryIntro), "The original Khadgar or Kayn placement is missing");
    if (baseline)
    {
        Require(!altruis && !khadgar->hasQuest(AltruisIntro), "The original gap in the Altruis route was not reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Khadgar has no alternative offer and Altruis is missing at Illidari Stand\n";
        return;
    }
    Require(altruis && altruis->hasInvolvedQuest(AltruisIntro) && khadgar->hasQuest(AltruisIntro), "The Altruis offer or turn-in did not publish");
    Require(kayn->GetScriptName() == "npc_illidari_stand_leader" && altruis->GetScriptName() == "npc_illidari_stand_leader",
        "The leader script was not loaded at the actual world-data script IDs");

    struct Route { uint8 race; uint8 playerClass; uint32 choice; uint32 quest; };
    constexpr Route routes[] = {
        {RACE_NIGHTELF, CLASS_DEMON_HUNTER, ChoseAltruis, AltruisIntro},
        {RACE_BLOODELF, CLASS_DEMON_HUNTER, ChoseAltruis, AltruisIntro},
        {RACE_NIGHTELF, CLASS_DEMON_HUNTER, ChoseKayn, OrdinaryIntro},
        {RACE_BLOODELF, CLASS_DEMON_HUNTER, 0, OrdinaryIntro},
        {RACE_HUMAN, CLASS_WARRIOR, 0, OrdinaryIntro}
    };
    uint32 actor = 4413710;
    for (auto const& route : routes)
    {
        LootPlayer player(KeepSession(map, "Illidari Stand visitor"), map, ++actor, khadgar->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, route.playerClass);
        PrepareVisitor(player, route.race);
        player.SetLevel(100);
        if (route.choice)
            player.SetRewardedQuest(route.choice);
        auto const canTake = [&](uint32 id) { return player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(id), false); };
        Require(!canTake(OrdinaryIntro) && !canTake(AltruisIntro), "Khadgar offered an introduction before Down to Azsuna");
        player.SetRewardedQuest(Arrival);
        player.SetPhaseId({4270}, false);
        auto const alternate = route.quest == AltruisIntro ? OrdinaryIntro : AltruisIntro;
        Require(khadgar->InSamePhase(&player) && canTake(route.quest) && !canTake(alternate), "Khadgar did not admit exactly the expected route");
        Accept(player, *khadgar, route.quest);
        Advance(player, 400);
        Require(player.GetQuestStatus(route.quest) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(route.quest),
            "The accepted introduction did not reach its native turn-in state");
        for (auto next : FollowUps)
            Require(!canTake(next), "An Illidari follow-up became available before the introduction reward");

        Creature& leader = route.quest == AltruisIntro ? *altruis : *kayn;
        Creature& other = route.quest == AltruisIntro ? *kayn : *altruis;
        Move(player, leader.GetPosition());
        bool const seesLeader = player.canSeeOrDetect(&leader), seesOther = player.canSeeOrDetect(&other);
        bool const canUseLeader = player.GetNPCIfCanInteractWith(leader.GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == &leader;
        bool const canUseOther = player.GetNPCIfCanInteractWith(other.GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) != nullptr;
        std::cout << "Leader " << leader.GetEntry() << " race " << unsigned(route.race) << " visibility " << seesLeader << '/' << seesOther
                  << " interaction " << canUseLeader << '/' << canUseOther << '\n';
        Require(seesLeader && !seesOther && canUseLeader && !canUseOther, "The wrong leader was visible or interactable");
        Reward(player, leader, route.quest);
        Require(player.GetQuestRewardStatus(route.quest) && !canTake(alternate), "The native reward failed or opened the duplicate introduction");
        for (auto next : FollowUps)
            Require(canTake(next), "The native reward did not unlock the original Illidari follow-up");
        std::cout << "PASS Illidari Stand quest " << route.quest << ", race " << unsigned(route.race) << '\n';
    }

    LootPlayer veteran(KeepSession(map, "Illidari Stand earlier quest log"), map, ++actor, khadgar->GetPosition());
    veteran.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEMON_HUNTER);
    PrepareVisitor(veteran, RACE_BLOODELF);
    veteran.SetLevel(100);
    veteran.SetRewardedQuest(Arrival);
    veteran.SetRewardedQuest(ChoseAltruis);
    auto const* ordinary = sQuestDataStore->GetQuestTemplate(OrdinaryIntro);
    veteran.AddQuestAndCheckCompletion(ordinary, khadgar); // Accepted in an earlier build.
    Advance(veteran, 400);
    Move(veteran, kayn->GetPosition());
    Require(veteran.GetQuestStatus(OrdinaryIntro) == QUEST_STATUS_COMPLETE && veteran.canSeeOrDetect(kayn),
        "An earlier accepted introduction lost its original receiver");
    Reward(veteran, *kayn, OrdinaryIntro);
    Require(veteran.GetQuestRewardStatus(OrdinaryIntro) && !veteran.CanTakeQuest(sQuestDataStore->GetQuestTemplate(AltruisIntro), false),
        "The earlier introduction failed to reward or offered the alternate a second time");
    std::cout << "PASS older Altruis character's accepted 38834 can still be rewarded at Kayn\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckStand, false); }

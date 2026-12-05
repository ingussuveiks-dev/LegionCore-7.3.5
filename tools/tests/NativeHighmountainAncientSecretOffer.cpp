#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DisableMgr.h"
#include "ScriptsData.h"

namespace
{
constexpr uint32 MapId = 1220, Mayla = 99153, MaylaSpawn = 340700;
constexpr uint32 AlphaQuest = 40312, AncientSecret = 39577, TitanicShowdown = 39578, Backdoor = 39579;

void CheckOffer()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeHighmountainAncientSecretOffer.Baseline", false);
    DisableMgr::LoadDisables();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=340700");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(39577,39578,39579,40312)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(39577,39578,39579,40312)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_start_scripts AS SELECT * FROM legion_world.quest_start_scripts WHERE id IN(39577,39578,39579,40312)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, MaylaSpawn + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sScriptDataStore->LoadQuestStartScripts();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});

    Map map(MapId, 4031200, 0, DIFFICULTY_NONE);
    map.LoadGrid(3652.25f, 4340.96f);
    auto* mayla = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Mayla, MaylaSpawn));
    Require(mayla && mayla->hasQuest(AncientSecret) && mayla->hasInvolvedQuest(AlphaQuest),
        "Mayla lost the released offer or the legacy turn-in relation");
    auto const* alpha = sQuestDataStore->GetQuestTemplate(AlphaQuest);
    auto const* ancient = sQuestDataStore->GetQuestTemplate(AncientSecret);
    auto const* backdoor = sQuestDataStore->GetQuestTemplate(Backdoor);
    Require(alpha && ancient && backdoor && alpha->GetObjectives().size() == 3 && ancient->NextQuestIdChain == Backdoor,
        "Quest records, legacy objectives or the original follow-up changed");
    Require(sQuestStartScripts.count(Backdoor) && sQuestStartScripts.at(Backdoor).size() == 1,
        "The existing Backdoor start event changed");

    if (baseline)
    {
        Require(mayla->hasQuest(AlphaQuest) && alpha->StartScript == AlphaQuest &&
            sQuestStartScripts.count(AlphaQuest) && sQuestStartScripts.at(AlphaQuest).size() == 4,
            "The old Mayla offer or its four completion commands could not be reproduced");
        std::cout << "EXPECTED COUNTERFACTUAL: Mayla offers the alpha quest with four completion commands\n";
        return;
    }

    Require(!mayla->hasQuest(AlphaQuest) && !alpha->StartScript && !sQuestStartScripts.count(AlphaQuest),
        "Mayla still offers the alpha quest or loads its completion commands");
    uint32 actor = 4031210;
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        LootPlayer player(KeepSession(map, "Highmountain live story"), map, ++actor, mayla->GetPosition());
        PrepareVisitor(player, race);
        player.SetLevel(100);
        player.SetPhaseId({6080}, false);
        Require(player.GetNPCIfCanInteractWith(mayla->GetGUID(), UNIT_NPC_FLAG_QUESTGIVER) == mayla,
            "The story actor is out of the test player's phase or range");
        Require(!player.CanTakeQuest(ancient, false), "An Ancient Secret lost its previous quest gate");
        player.SetRewardedQuest(TitanicShowdown);
        Accept(player, *mayla, AlphaQuest);
        Require(player.GetQuestStatus(AlphaQuest) == QUEST_STATUS_NONE, "A direct accept packet admitted the alpha quest");
        Require(!player.CanTakeQuest(backdoor, false), "The Backdoor became available before An Ancient Secret");
        Accept(player, *mayla, AncientSecret);
        Require(player.GetQuestStatus(AncientSecret) == QUEST_STATUS_INCOMPLETE,
            "Mayla did not admit An Ancient Secret through the ordinary accept packet");
        player.KillCreditGO(251031, ObjectGuid::Empty);
        player.KilledMonsterCredit(108199);
        player.KilledMonsterCredit(96270);
        Require(player.GetQuestStatus(AncientSecret) == QUEST_STATUS_COMPLETE, "The three existing objective credits did not complete An Ancient Secret");
        Reward(player, *mayla, AncientSecret);
        Require(player.GetQuestRewardStatus(AncientSecret) &&
            (player.GetQuestStatus(Backdoor) != QUEST_STATUS_NONE || player.CanTakeQuest(backdoor, false)),
            "The ordinary An Ancient Secret reward did not unlock The Backdoor");
        std::cout << "PASS live Highmountain offer and follow-up for race " << unsigned(race) << '\n';
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckOffer, false); }

#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
struct EggRoute
{
    uint32 Quest;
    uint32 Entry;
    uint32 Lock;
    uint32 Opening;
    uint32 Giver;
    uint64 GiverGuid;
    uint32 Prerequisite;
    uint32 Required;
    std::vector<uint64> Eggs;
};

void LoadEggs()
{
    LoadBarrensQuests(
#include "NativeDustwallowEggs.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(92037,92039)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id IN(20359,205267)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25051,27415)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(25051,27415)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    HashMapHolder<GameObject>::SetSize(100000);
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

GameObject* Egg(Map& map, EggRoute const& route, uint64 guid)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->mapid == 1 && spawn->id == route.Entry, "An original egg spawn is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto egg = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, route.Entry, guid));
    Require(egg && egg->GetGoType() == GAMEOBJECT_TYPE_GOOBER && egg->GetGOInfo()->GetLockId() == route.Lock &&
        egg->GetGOInfo()->goober.questID == route.Quest, "An original egg lost its native lock or quest");
    for (uint8 tick = 0; tick < 30 && egg->getLootState() == GO_NOT_READY; ++tick)
        egg->Update(1000);
    Require(egg->getLootState() == GO_READY, "The original egg never became ready through its world update");
    return egg;
}

void UseEgg(Player& player, GameObject const& egg)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = egg.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void CheckEggRoute(EggRoute const& route)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto giver = Spawn(map, route.Giver, route.GiverGuid);
    LootPlayer player(KeepSession(map, "Dustwallow egg native probe"), map, route.Quest, giver->GetPosition());
    PrepareVisitor(player, RACE_ORC);
    player.SetLevel(route.Prerequisite ? 37 : 34);
    if (route.Prerequisite)
    {
        Accept(player, *giver, route.Quest);
        Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The original preceding quest was bypassed");
        const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(route.Prerequisite);
    }
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The original Dustwallow egg quest was not accepted");
    auto first = Egg(map, route, route.Eggs.front());
    UseEgg(player, *first);
    Advance(player, 5000);
    std::cout << "Egg quest " << route.Quest << " remote count=" << player.GetQuestObjectiveData(route.Quest, route.Entry) << '\n';
    Require(!player.GetQuestObjectiveData(route.Quest, route.Entry) && first->getLootState() == GO_READY,
        "A distant use packet destroyed an original quest egg");

    auto openingInfo = sSpellMgr->GetSpellInfo(route.Opening);
    Require(openingInfo && openingInfo->HasEffect(SPELL_EFFECT_OPEN_LOCK), "The native egg opening spell is missing");
    Move(player, first->GetPosition());
    if (openingInfo->CalcCastTime() > 0)
    {
        UseEgg(player, *first);
        player.InterruptNonMeleeSpells(false);
        Advance(player, 6000);
        Require(!player.GetQuestObjectiveData(route.Quest, route.Entry) && first->getLootState() == GO_READY,
            "An interrupted native opening still destroyed the egg");
    }
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(route.Quest);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    UseEgg(player, *first);
    Advance(player, 6000);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE && first->getLootState() == GO_READY,
        "A player who abandoned the quest still destroyed the original egg");
    Move(player, giver->GetPosition());
    Accept(player, *giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE, "The abandoned egg quest could not be accepted again");
    uint32 done = 0;
    for (auto guid : route.Eggs)
    {
        auto egg = Egg(map, route, guid);
        Move(player, egg->GetPosition());
        if (!done)
            UseEgg(player, *egg);
        else
            Require(player.CastSpell(egg, route.Opening, false) == SPELL_CAST_OK, "The original local opening cast failed");
        Advance(player, 6000);
        Require(player.GetQuestObjectiveData(route.Quest, route.Entry) == ++done, "A completed native lock hit failed to destroy exactly one egg");
        if (done == 1)
        {
            UseEgg(player, *egg);
            Advance(player, 6000);
            Require(player.GetQuestObjectiveData(route.Quest, route.Entry) == 1, "A consumed egg awarded credit twice");
        }
    }
    Require(done == route.Required && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE, "The real egg count did not complete the quest");
    Move(player, giver->GetPosition());
    Reward(player, *giver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The original questgiver did not receive the completed egg quest");
    std::cout << "PASS " << route.Quest << " native distinct eggs, range, repeat and original quest reward\n";
}

void CheckEggs()
{
    LoadEggs();
    CheckEggRoute({25051,205267,1691,3365,4926,92039,0,8,{75823,75824,75825,75826,75827,75828,75829,75830}});
    CheckEggRoute({27415,20359,99,8386,4501,92037,27417,5,{33414,33442,33443,33444,33449}});
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckEggs);
}

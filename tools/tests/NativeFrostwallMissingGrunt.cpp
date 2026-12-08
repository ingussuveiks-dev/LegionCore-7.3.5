#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectAI.h"
#include "MapInstanced.h"

void AddSC_frostwall_missing_grunt();

namespace
{
constexpr uint32 GruntQuest = 36261, SmokeQuest = 36242, ZogEntry = 79740, DulzakEntry = 84787, BladeEntry = 233956;

struct Post
{
    uint32 map, owner;
    uint64 zog, grunt, blade;
    bool canStart;
};

constexpr std::array<Post, 3> Posts{{
    {1153, 362611, 261244, 25394013, 25394015, true},
    {1330, 362612, 347859, 25394014, 25394016, true},
    {1152, 362613, 344876, 146851770, 25394017, false}
}};

void LoadMissingGrunt()
{
    LoadBarrensQuests(
#include "NativeFrostwallMissingGrunt.inc"
        , 2);
    auto* gruntQuest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(GruntQuest));
    Require(gruntQuest->GetObjectives().size() == 1 && gruntQuest->GetObjectives().front().Type == QUEST_OBJECTIVE_TALKTO,
        "Missing Grunt lost its original talk objective");
    gruntQuest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_SPEAKTO);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(261244,347859,344876,25394013,25394014,146851770)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36261,36242)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(36261,36242)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=233956 OR guid=106829");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=36242");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=36261");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(36261,36242)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    if (!std::getenv("FROSTWALL_GRUNT_BASELINE"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_frostwall_missing_grunt();
        sScriptMgr->SwapScriptContext(true);
        sConditionMgr->LoadConditions();
    }
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    if (!std::getenv("FROSTWALL_GRUNT_BASELINE"))
        sQuestDataStore->LoadGameobjectInvolvedRelations();

    std::unordered_map<uint32, std::vector<uint32>> maps{{1152, {}}, {1153, {}}, {1330, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Position CreaturePosition(uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement, "Missing creature placement");
    return Position(placement->posX, placement->posY, placement->posZ, placement->orientation);
}

Creature& FindFrostwallCreature(LootPlayer& player, uint32 entry, uint64 guid)
{
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, 10.f);
    Require(actors.size() == 1 && actors.front()->GetDBTableGUIDLow() == guid, "Missing native Frostwall actor");
    return *actors.front();
}

void CheckFrostwallPost(Post const& post)
{
    MapInstanced parent(post.map, 0);
    InstanceMap map(post.map, 0, post.owner, DIFFICULTY_NORMAL, &parent);
    auto const town = CreaturePosition(post.zog);
    LootPlayer owner(KeepSession(map, "Frostwall owner"), map, post.owner, town);
    PrepareVisitor(owner, RACE_ORC);
    owner.SetLevel(100);
    auto& zog = FindFrostwallCreature(owner, ZogEntry, post.zog);
    Accept(owner, zog, GruntQuest);
    if (std::getenv("FROSTWALL_GRUNT_BASELINE"))
    {
        Require(owner.GetQuestStatus(GruntQuest) == QUEST_STATUS_INCOMPLETE && !sObjectMgr->GetCreatureData(post.grunt) &&
            !sObjectMgr->GetGOData(post.blade), "The missing corpse and handoff did not reproduce");
        owner.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL: Zog offers Missing Grunt without Dul'zak or the Bloody Blade handoff\n";
        return;
    }
    Quest const* original = sQuestDataStore->GetQuestTemplate(GruntQuest);
    if (!post.canStart)
    {
        Require(owner.GetQuestStatus(GruntQuest) == QUEST_STATUS_NONE, "Rank one offered a new chapter");
        owner.AddQuestAndCheckCompletion(original, &zog);
    }
    Require(owner.GetQuestStatus(GruntQuest) == QUEST_STATUS_INCOMPLETE, "Missing Grunt skipped discovery or was unavailable");

    auto const* placement = sObjectMgr->GetGOData(post.blade);
    Require(placement && placement->id == BladeEntry, "Missing Bloody Blade placement");
    Position bladePosition(placement->posX, placement->posY, placement->posZ, placement->orientation);
    Move(owner, bladePosition);
    std::list<GameObject*> blades;
    owner.GetGameObjectListWithEntryInGrid(blades, BladeEntry, 4.f);
    Require(blades.size() == 1 && blades.front()->GetDBTableGUIDLow() == post.blade, "Missing actual instance blade");
    auto& blade = *blades.front();
    Require(!owner.canSeeOrDetect(&blade), "The blade appeared before discovering Dul'zak");
    Reward(owner, blade, GruntQuest);
    Require(!owner.GetQuestRewardStatus(GruntQuest), "Premature turn-in rewarded Missing Grunt");

    LootPlayer visitor(KeepSession(map, "Frostwall visitor"), map, post.owner + 20, town);
    PrepareVisitor(visitor, RACE_ORC);
    visitor.SetLevel(100);
    Accept(visitor, zog, GruntQuest);
    Require(visitor.GetQuestStatus(GruntQuest) == QUEST_STATUS_NONE, "A visitor accepted another owner's campaign");
    visitor.AddQuestAndCheckCompletion(original, &zog);

    auto const body = CreaturePosition(post.grunt);
    Move(owner, body);
    Move(visitor, body);
    auto& dulzak = FindFrostwallCreature(owner, DulzakEntry, post.grunt);
    Require(dulzak.getStandState() == UNIT_STAND_STATE_DEAD && owner.canSeeOrDetect(&dulzak) &&
        !visitor.canSeeOrDetect(&dulzak), "The quest corpse was standing or incorrectly visible");
    dulzak.AI()->MoveInLineOfSight_Safe(&visitor);
    Require(visitor.GetQuestStatus(GruntQuest) == QUEST_STATUS_INCOMPLETE, "The visitor got credit from the owner's corpse");

    dulzak.AI()->MoveInLineOfSight_Safe(&owner);
    dulzak.AI()->MoveInLineOfSight_Safe(&owner);
    Require(owner.GetQuestStatus(GruntQuest) == QUEST_STATUS_COMPLETE && owner.GetQuestObjectiveData(GruntQuest, DulzakEntry) == 1,
        "Original discovery did not count exactly once");
    std::list<Creature*> assassins;
    owner.GetCreatureListWithEntryInGrid(assassins, 84272, 12.f);
    Require(assassins.size() == 2, "Discovery did not start one ambush of two assassins");
    for (auto* assassin : assassins)
        Require(assassin->getVictim() == &owner && assassin->CanTargetQuestObject(&owner) && !assassin->CanTargetQuestObject(&visitor),
            "The ambush was uncontrolled or accessible to a visitor");

    Move(owner, bladePosition);
    Move(visitor, bladePosition);
    visitor.TalkedToCreature(DulzakEntry, dulzak.GetGUID());
    Require(visitor.GetQuestStatus(GruntQuest) == QUEST_STATUS_COMPLETE && !visitor.canSeeOrDetect(&blade),
        "The visitor safety check did not start with the correct quest status");
    Reward(visitor, blade, GruntQuest);
    Require(!visitor.GetQuestRewardStatus(GruntQuest), "A visitor used an invisible quest receiver");
    Require(owner.canSeeOrDetect(&blade), "The original blade did not become visible after discovery");
    if (post.map == 1330)
        Reward(owner, owner, GruntQuest);
    else
        Reward(owner, blade, GruntQuest);
    Reward(owner, blade, GruntQuest);
    Require(owner.GetQuestRewardStatus(GruntQuest) && owner.GetQuestStatus(SmokeQuest) == QUEST_STATUS_INCOMPLETE,
        "The native blade did not reward Missing Grunt and start Where There Is Smoke");
    Require(!owner.canSeeOrDetect(&blade), "The handed-off blade remained active");
    owner.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
}

void CheckMissingGrunt()
{
    LoadMissingGrunt();
    for (auto const& post : Posts)
    {
        CheckFrostwallPost(post);
        if (std::getenv("FROSTWALL_GRUNT_BASELINE"))
            return;
    }
    std::cout << "PASS Frostwall corpse discovery, two private assassins and native Bloody Blade quest handoff\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckMissingGrunt, false);
}

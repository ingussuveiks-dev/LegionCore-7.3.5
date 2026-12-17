#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "ConditionMgr.h"
#include "FollowingTheYoungHome.h"
#include "ItemEnchantmentMgr.h"
#include "ScriptsData.h"
#include <fstream>

void AddSC_following_the_young_home();

namespace
{
using namespace FollowingTheYoungHome;
constexpr uint32 Lirastrasza = 47902;
constexpr uint32 LirastraszaSpawn = 153775;
constexpr uint32 Baleflame = 47905;
constexpr uint32 BaleflameSpawn = 14620956;
constexpr uint32 BaleflameCamp = 153191;
constexpr uint32 CaveMarker = 14620955;
constexpr uint32 FirstEgg = 14621300;
constexpr uint32 EggCount = 55;
Position const Mouth{-5099.36f,-5369.66f,44.7642f};
std::string UpdateFile;

class ObsidianVisitor : public LootPlayer
{
public:
    using LootPlayer::LootPlayer;
    ~ObsidianVisitor()
    {
        CancelQuestObjects(QuestId);
        GetMap()->RemoveAllObjectsInRemoveList();
    }
};

void LoadLocalInputs()
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(28173,28176,28247)");
    LoadBarrensQuests(sql.c_str(), 3);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=0 AND (guid IN(153775,153191) OR guid BETWEEN 14620950 AND 14620956)");
    WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY (guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=0 AND guid BETWEEN 14621300 AND 14621354");
    WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY (guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=89008");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY (spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=89008");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28173,28176,28247)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(28173,28176,28247)");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Following the Young Home database update");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The test did not consume the full staged update");
    auto placement = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE map=0 AND id IN(206846,206847,206848)");
    Require(placement && placement->Fetch()[0].GetUInt32() == EggCount, "The 55 original egg traps were not restored");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14621000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, FirstEgg + EggCount + 1);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sAchievementMgr->LoadCriteriaList();
    sScriptDataStore->LoadSpellScriptNames();
    sConditionMgr->LoadConditions();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_following_the_young_home();
    sScriptMgr->SwapScriptContext(true);
}

void UseFlame(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(FlameItem);
    Require(item && player.CanUseItem(item) == EQUIP_ERR_OK, "Lirastrasza's actual Flame was not usable");
    player.RemoveSpellCooldown(Flame);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Flame));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Flame;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 200);
}

Creature* Actor(Map& map, uint32 entry, uint32 guid)
{
    auto* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "The native actor placement did not load");
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
}

void CheckRoute(Map& map, uint8 race, uint64 playerLow, uint32 eggLow)
{
    auto* giver = Actor(map, Lirastrasza, LirastraszaSpawn);
    auto* camp = Actor(map, Baleflame, BaleflameCamp);
    auto* cave = Actor(map, Infiltration, CaveMarker);
    auto* receiver = Actor(map, Baleflame, BaleflameSpawn);
    auto* eggSpawn = sObjectMgr->GetGOData(eggLow);
    Require(giver && camp && cave && receiver && eggSpawn, "The forest and cave must contain their original quest actors");
    Require(!camp->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER) && receiver->HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER),
        "Only the cave Baleflame should offer the quest handoff");
    map.LoadGrid(eggSpawn->posX, eggSpawn->posY);
    auto* egg = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, eggSpawn->id, eggLow));
    if (egg)
    {
        egg->Update(5000);
        std::cout << "SITE egg " << eggLow << " type=" << egg->GetGoType() << " area=" << egg->GetAreaId()
            << " state=" << unsigned(egg->getLootState()) << " spawned=" << egg->isSpawned() << '\n';
    }
    Require(IsEgg(egg) && egg->getLootState() == GO_READY, "The original Black Dragon Egg was not ready in the forest");

    ObsidianVisitor player(KeepSession(map, "Obsidian hatchlings"), map, playerLow, giver->GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(85);
    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Lirastrasza skipped the original prerequisite");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(28173);
    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(FlameItem, 1),
        "Accepting did not provide Mother's Flame");
    Move(player, cave->GetPosition());
    cave->AI()->MoveInLineOfSight_Safe(&player);
    Require(!player.GetQuestObjectiveData(QuestId, Infiltration), "Cave arrival skipped hatching an egg");
    Move(player, egg->GetPosition());
    egg->Use(&player);
    Require(player.GetSummonList(Whelp)->empty() && egg->getLootState() == GO_READY, "Direct interaction hatched an egg without Mother's Flame");
    UseFlame(player);
    std::cout << "SITE hatch " << uint32(race) << " count=" << player.GetSummonList(Whelp)->size()
        << " objective=" << player.GetQuestObjectiveData(QuestId, Controller) << '\n';
    Require(!player.GetSummonList(Whelp)->empty() && player.GetQuestObjectiveData(QuestId, Controller) == 1,
        "The real Flame did not open an egg and summon a credited hatchling");
    auto const hatched = player.GetSummonList(Whelp)->size();
    UseFlame(player);
    Require(player.GetSummonList(Whelp)->size() == hatched && player.GetQuestObjectiveData(QuestId, Controller) == 1,
        "Repeating the Flame published a second guide group");

    auto const guid = *player.GetSummonList(Whelp)->begin();
    auto* whelp = map.GetCreature(guid);
    Require(whelp && whelp->HasQuestObjectScope() && whelp->IsInPersonnalVisibilityList(player.GetGUID()),
        "The hatchling was not private to the genuine egg user");
    whelp->Update(1700);
    Require(!whelp->movespline->Finalized(), "The hatchling did not leave the egg for the cave");
    for (uint32 elapsed = 0; elapsed < 65000 && !whelp->movespline->Finalized(); elapsed += 100)
    {
        whelp->Update(100);
        map.MoveAllCreaturesInMoveList();
    }
    Require(whelp->movespline->Finalized() && whelp->GetExactDist(Mouth) < 3.0f,
        "The guide hatchling did not reach the measured cave mouth");
    Require(!player.GetQuestObjectiveData(QuestId, Infiltration), "The guide's travel granted distant cave credit");
    Position const caveEntrance{-5099.36f,-5369.66f,44.8f};
    Move(player, caveEntrance);
    whelp->Update(500);
    Require(whelp->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE,
        "The guide did not continue with its owner into the cave");
    Move(player, cave->GetPosition());
    cave->AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(QuestId, Infiltration) == 1,
        "The player entering the lair did not earn the real second milestone");
    Move(player, receiver->GetPosition());
    Reward(player, *receiver, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The real Baleflame could not hand out the quest reward");
    map.RemoveAllObjectsInRemoveList();
    std::cout << "PASS " << uint32(race) << " native Flame, egg hatch, guide movement, actual lair arrival and Baleflame reward\n";
}

void CheckFollowingTheYoungHome()
{
    LoadLocalInputs();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    Map map(0, 331, 0, DIFFICULTY_NONE);
    CheckRoute(map, RACE_HUMAN, 2817600, FirstEgg + 6);
    CheckRoute(map, RACE_ORC, 2817601, FirstEgg + 8);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckFollowingTheYoungHome, false);
}

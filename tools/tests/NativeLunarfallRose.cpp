#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DisableMgr.h"
#include "GameObjectModel.h"
#include "LootPackets.h"
#include "MapInstanced.h"
#include "SmartScriptMgr.h"

void AddSC_lunarfall_rose();

namespace
{
constexpr uint32 QuestId = 36160, Rose = 233843, RoseItem = 114779, Baros = 77209, RoseReceiver = 84270;

struct Plot
{
    uint32 map, owner;
    uint64 giver, receiver, flower;
    bool canStart;
};

constexpr std::array<Plot, 3> Plots{{
    {1159, 361601, 261342, 25394010, 25394007, true},
    {1331, 361602, 261139, 25394011, 25394008, true},
    {1158, 361603, 351727, 25394012, 25394009, false}
}};

void LoadRose()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables AS SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry=36160");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    DisableMgr::LoadDisables();
    LoadBarrensQuests(
#include "NativeLunarfallRose.inc"
        , 1);
    DisableMgr::CheckQuestDisables();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(261342,261139,351727,25394010,25394011,25394012)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=36160");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=36160");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=233843 OR guid=106829");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=54937");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=4 AND SourceGroup=54937) OR (SourceTypeOrReferenceId IN(19,20) AND SourceEntry=36160)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(77209,84270)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "The client strings could not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    LoadGameObjectModelList(sWorld->GetDataPath());
    if (!std::getenv("LUNARFALL_ROSE_BASELINE"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_lunarfall_rose();
        sScriptMgr->SwapScriptContext(true);
    }
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    if (!std::getenv("LUNARFALL_ROSE_BASELINE"))
        sConditionMgr->LoadConditions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    std::unordered_map<uint32, std::vector<uint32>> maps{{1158, {}}, {1159, {}}, {1331, {}}};
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe(maps);
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

Creature& FindBaros(Player& player, uint32 entry, uint64 spawn)
{
    std::list<Creature*> actors;
    player.GetCreatureListWithEntryInGrid(actors, entry, 6.f);
    Require(actors.size() == 1 && actors.front()->GetDBTableGUIDLow() == spawn, "The original Baros stage is missing");
    return *actors.front();
}

unsigned TakeRose(LootPlayer& player, GameObject& flower)
{
    player.CastSpell(&flower, 6477, false);
    Tick(player, 4000);
    if (player.GetLootGUID() != flower.GetGUID())
        return 0;
    auto* loot = flower.IsPersonal() ? player.GetPersonalLoot(flower.GetGUID()) : &flower.loot;
    Require(loot, "The opened rose did not create its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, OWNER_PERMISSION);
    for (auto const& drop : response.Items)
    {
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({loot->GetGUID(), drop.LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = flower.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return player.GetItemCount(RoseItem);
}

void CheckPlot(Plot const& plot)
{
    MapInstanced parent(plot.map, 0);
    InstanceMap map(plot.map, 0, plot.owner, DIFFICULTY_NORMAL, &parent);
    auto const* pose = sObjectMgr->GetCreatureData(plot.giver);
    Require(pose, "The historic Lunarfall starter has no location");
    Position position(pose->posX, pose->posY, pose->posZ, pose->orientation);
    LootPlayer owner(KeepSession(map, "Lunarfall owner"), map, plot.owner, position);
    PrepareVisitor(owner, RACE_HUMAN);
    owner.SetLevel(100);
    auto& baros = FindBaros(owner, Baros, plot.giver);
    Accept(owner, baros, QuestId);
    if (std::getenv("LUNARFALL_ROSE_DISABLED_BASELINE"))
    {
        Require(DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, QuestId, &owner) &&
            owner.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && sObjectMgr->GetGOData(plot.flower) &&
            sObjectMgr->GetCreatureData(plot.receiver),
            "The live disable did not block acceptance with the rose and receivers already present");
        owner.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL: the stale disable blocks Baros despite the restored quest actors\n";
        return;
    }
    if (std::getenv("LUNARFALL_ROSE_BASELINE"))
    {
        Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            !sObjectMgr->GetGOData(plot.flower) && !sObjectMgr->GetCreatureData(plot.receiver),
            "The original starter, missing rose or missing turn-in did not reproduce");
        owner.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL: Baros offers the quest without its rose or turn-in actor\n";
        return;
    }
    if (!plot.canStart)
    {
        Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Rank-one Lunarfall offered a new campaign quest");
        owner.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(QuestId), &baros);
    }
    Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "The owner could not start or resume the campaign quest");
    auto& receiver = FindBaros(owner, RoseReceiver, plot.receiver);
    Require(!owner.canSeeOrDetect(&receiver) && owner.canSeeOrDetect(&baros), "Baros switched stages before the rose was found");

    auto const* location = sObjectMgr->GetGOData(plot.flower);
    Require(location && location->id == Rose, "The native rose has no garden placement");
    Position garden(location->posX, location->posY, location->posZ, location->orientation);
    Move(owner, garden);
    owner.UpdateZone(7078, location->areaId);
    std::list<GameObject*> roses;
    owner.GetGameObjectListWithEntryInGrid(roses, Rose, 4.f);
    Require(roses.size() == 1 && roses.front()->GetDBTableGUIDLow() == plot.flower, "The instanced rose did not spawn");
    auto& flower = *roses.front();
    for (unsigned tick = 0; tick < 30 && flower.getLootState() == GO_NOT_READY; ++tick)
        flower.Update(1000);
    Require(flower.getLootState() == GO_READY, "The native map chest did not finish arming");
    Require(owner.canSeeOrDetect(&flower), "The rose was hidden from the eligible owner");
    LootPlayer visitor(KeepSession(map, "Lunarfall visitor"), map, plot.owner + 20, position);
    PrepareVisitor(visitor, RACE_HUMAN);
    visitor.SetLevel(100);
    Accept(visitor, baros, QuestId);
    Require(visitor.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "A visitor could accept in another owner's Lunarfall");
    visitor.AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(QuestId), &baros);
    Move(visitor, garden);
    LootState const originalLootState = flower.getLootState();
    Require(!visitor.canSeeOrDetect(&flower) && TakeRose(visitor, flower) == 0 && flower.isSpawned() &&
        flower.getLootState() == originalLootState, "A visitor opened or altered another owner's rose");
    Require(visitor.AddItem(RoseItem, 1) && visitor.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The visitor could not enter with a rose from their own garrison");
    Move(visitor, position);
    Reward(visitor, receiver, QuestId);
    Require(!visitor.GetQuestRewardStatus(QuestId) && visitor.GetItemCount(RoseItem) == 1,
        "A visitor turned in at the owner's hidden Baros");
    visitor.GetSession()->SetPlayer(nullptr);

    Require(TakeRose(owner, flower) == 1 && owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The original garden rose did not complete the objective");
    Move(owner, position);
    Require(owner.canSeeOrDetect(&receiver) && !owner.canSeeOrDetect(&baros), "The campaign Baros stages overlapped");
    Reward(owner, receiver, QuestId);
    Reward(owner, receiver, QuestId);
    Require(owner.GetQuestRewardStatus(QuestId) && !owner.GetItemCount(RoseItem) &&
        !owner.canSeeOrDetect(&receiver) && owner.canSeeOrDetect(&baros),
        "Baros did not consume and reward the true objective once");
    owner.GetSession()->SetPlayer(nullptr);
}

void CheckRose()
{
    LoadRose();
    for (auto const& plot : Plots)
    {
        CheckPlot(plot);
        if (std::getenv("LUNARFALL_ROSE_BASELINE") || std::getenv("LUNARFALL_ROSE_DISABLED_BASELINE"))
            return;
    }
    std::cout << "PASS both released Lunarfall ranks and existing rank-one quest, owner-only rose loot and the original Baros turn-in\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckRose, false);
}

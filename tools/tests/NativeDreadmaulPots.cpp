#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "DreadmaulPots.h"
#include "GameTime.h"

namespace GameTime { extern time_t GameTime; }

namespace
{
using namespace DreadmaulPots;
constexpr uint32 Ransacking = 35761, Investigation = 36292;

void LoadPots()
{
    LoadBarrensQuests(
#include "NativeDreadmaulPots.inc"
        , 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(254965,400825)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(35496,35761,35764)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(35496,35761,35764)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id IN(232625,233224,233227,233228) AND map=0");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(232625,233224,233227,233228)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(54409,54410,54411)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400829);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 400829);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 3, "The original Nethergarde caches lacked their quest loot");
    sQuestDataStore->LoadGameObjectForQuests();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

Creature* FindActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->phaseMask == 2, "A present-day Blasted Lands questgiver is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
    Require(actor && actor->IsAlive(), "The original questgiver did not enter the map");
    return actor;
}

GameObject* FindObject(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->id == entry, "An original Blasted Lands quest object is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, entry, guid));
    Require(object && object->isSpawned(), "The original quest object did not enter the map");
    return object;
}

void MoveInPresent(Player& player, Position const& position)
{
    Move(player, position);
    player.SetPhaseMask(2, false);
}

void UseObject(Player& player, GameObject& object)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void ResetPot(GameObject& object)
{
    auto const oldTime = GameTime::GetGameTime();
    GameTime::GameTime = oldTime + 4;
    object.Update(5000);
    object.Update(5000);
    GameTime::GameTime = oldTime;
    Require(object.getLootState() == GO_READY && object.isSpawned(), "The shared pot did not recover after its original cooldown");
}

void LootRelic(LootPlayer& player, Map& map, uint64 guid, uint32 entry, uint32 expected)
{
    auto chest = FindObject(map, entry, guid);
    Require(chest->GetGOInfo()->GetLockId() == 43, "Restored chest lost the original opening action");
    MoveInPresent(player, chest->GetPosition());
    chest->Update(5000);
    Require(chest->getLootState() == GO_READY, "The original chest had not initialized its loot state");
    Require(player.CastSpell(chest, 6478, false) == SPELL_CAST_OK, "Opening the original Nethergarde chest failed");
    Tick(player, 7000);
    auto loot = chest->IsPersonal() ? player.GetPersonalLoot(chest->GetGUID()) : &chest->loot;
    Require(loot, "The original cache did not create its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    if (response.Items.size() != 1 || response.Items.front().Loot.ItemID != expected)
        std::cerr << "Nethergarde loot entry=" << entry << " expected=" << expected << " rows=" << response.Items.size()
            << " nativeRequired=" << player.HasQuestForItem(expected) << " window=" << (player.GetLootGUID() == chest->GetGUID())
            << " state=" << unsigned(chest->getLootState()) << '\n';
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == expected, "The native cache exposed the wrong memento");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = chest->GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.HasItemCount(expected, 1, false), "The original memento did not enter inventory");
}

void CheckPots()
{
    LoadPots();
    Map map(0, 509, 0, DIFFICULTY_NONE);
    auto first = FindObject(map, Entry, 104906);
    if (sConfigMgr->GetBoolDefault("NativeDreadmaulPots.Baseline", false))
    {
        Require(!sObjectMgr->GetCreatureData(OkrillaSpawn) && !sObjectMgr->GetGOData(400826), "The missing NPC/cache baseline already had the repair");
        LootPlayer player(KeepSession(map, "Original Dreadmaul failure"), map, 821, first->GetPosition());
        PrepareVisitor(player, RACE_ORC);
        player.SetLevel(90);
        MoveInPresent(player, first->GetPosition());
        player.AddQuest(sQuestDataStore->GetQuestTemplate(HordeQuest), nullptr);
        UseObject(player, *first);
        Require(!player.GetQuestObjectiveData(HordeQuest, Entry), "The old Alliance-only goober did not reproduce the Horde objective failure");
        std::cout << "EXPECTED COUNTERFACTUAL: Okrilla and her caches were missing, and the original pot rejected the Horde objective\n";
        return;
    }

    auto orc = FindActor(map, Okrilla, OkrillaSpawn);
    auto dwarf = FindActor(map, 76111, 254965);
    float const floor = map.GetHeight(orc->GetPositionX(), orc->GetPositionY(), orc->GetPositionZ() + 3.f, true, 6.f);
    if (std::abs(floor - orc->GetPositionZ()) >= .35f)
        std::cerr << "Dreadmaul outpost terrain height " << floor << '\n';
    Require(std::abs(floor - orc->GetPositionZ()) < .35f, "Okrilla is off the Dreadmaul outpost terrain");
    LootPlayer horde(KeepSession(map, "Horde Nethergarde record recovery"), map, 822, orc->GetPosition());
    LootPlayer alliance(KeepSession(map, "Alliance Dreadmaul pots"), map, 823, dwarf->GetPosition());
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(alliance, RACE_HUMAN);
    horde.SetLevel(90);
    alliance.SetLevel(90);
    MoveInPresent(horde, orc->GetPosition());
    Accept(horde, *orc, HordeQuest);
    Accept(horde, *orc, Ransacking);
    Require(horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_NONE && horde.GetQuestStatus(Ransacking) == QUEST_STATUS_NONE,
        "Okrilla skipped the investigation or the previous assignment");
    const_cast<RewardedQuestSet&>(horde.getRewardedQuests()).insert(Investigation);
    horde.AddAura(OldTimeline, &horde);
    Accept(horde, *orc, Ransacking);
    Require(horde.GetQuestStatus(Ransacking) == QUEST_STATUS_NONE, "Past timeline characters could accept the invasion quest from Okrilla");
    horde.RemoveAurasDueToSpell(OldTimeline);
    MoveInPresent(horde, orc->GetPosition());
    Accept(horde, *orc, Ransacking);
    Require(horde.GetQuestStatus(Ransacking) == QUEST_STATUS_INCOMPLETE, "Okrilla did not admit the investigation survivor");
    LootRelic(horde, map, 400826, 233224, 113436);
    LootRelic(horde, map, 400827, 233227, 113437);
    LootRelic(horde, map, 400828, 233228, 113439);
    MoveInPresent(horde, orc->GetPosition());
    Reward(horde, *orc, Ransacking);
    Require(horde.GetQuestRewardStatus(Ransacking), "Okrilla did not reward the three authentic relics");
    Accept(horde, *orc, HordeQuest);
    MoveInPresent(alliance, dwarf->GetPosition());
    Accept(alliance, *dwarf, AllianceQuest);
    Require(horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_INCOMPLETE && alliance.GetQuestStatus(AllianceQuest) == QUEST_STATUS_INCOMPLETE,
        "Both factions could not start their original Dreadmaul quests");

    std::array<GameObject*, 3> pots{first, FindObject(map, Entry, 105029), FindObject(map, Entry, 105039)};
    GameObject* alias = FindObject(map, Entry, 104907);
    UseObject(horde, *first);
    Require(!horde.GetQuestObjectiveData(HordeQuest, Entry), "A distant pot granted credit");
    for (size_t i = 0; i < pots.size(); ++i)
    {
        auto pot = pots[i];
        Require(pot->GetGOInfo()->goober.questID == AllianceQuest && pot->GetGOInfo()->GetLockId() == 93, "Original pot identity changed");
        MoveInPresent(horde, pot->GetPosition());
        MoveInPresent(alliance, pot->GetPosition());
        Require(pot->ActivateToQuest(&horde) && pot->ActivateToQuest(&alliance), "The shared pot lacked an active faction's quest highlight");
        horde.AddAura(OldTimeline, &horde);
        UseObject(horde, *pot);
        Require(horde.GetQuestObjectiveData(HordeQuest, Entry) == i, "An old timeline use advanced Dreadmaul progress");
        horde.RemoveAurasDueToSpell(OldTimeline);
        horde.SetPhaseMask(2, false);
        if (i == 0)
        {
            Require(horde.CastSpell(pot, 6477, false) == SPELL_CAST_OK, "The original tinkering action rejected the pot");
            Tick(horde, 4000);
        }
        else
            UseObject(horde, *pot);
        Require(horde.GetQuestObjectiveData(HordeQuest, Entry) == i + 1 && alliance.GetQuestObjectiveData(AllianceQuest, Entry) == i,
            "The Horde use did not advance exactly once for its owner");
        ResetPot(*pot);
        UseObject(horde, *pot);
        Require(horde.GetQuestObjectiveData(HordeQuest, Entry) == i + 1 && !pot->ActivateToQuest(&horde),
            "A repeated physical location gave double credit");
        if (i == 1)
            Require(!alias->ActivateToQuest(&horde), "The same location's alternate phase GUID offered duplicate credit");
        Require(pot->ActivateToQuest(&alliance), "The Horde use took the pot from the Alliance player");
        UseObject(alliance, *pot);
        Require(alliance.GetQuestObjectiveData(AllianceQuest, Entry) == i + 1, "The native Alliance credit was lost");
        ResetPot(*pot);
    }
    MoveInPresent(horde, orc->GetPosition());
    MoveInPresent(alliance, dwarf->GetPosition());
    Reward(horde, *orc, HordeQuest);
    Reward(alliance, *dwarf, AllianceQuest);
    Require(horde.GetQuestRewardStatus(HordeQuest) && alliance.GetQuestRewardStatus(AllianceQuest), "The original faction receivers did not accept the completed pot quests");

    LootPlayer retry(KeepSession(map, "Dreadmaul pot abandonment"), map, 824, orc->GetPosition());
    PrepareVisitor(retry, RACE_ORC);
    retry.SetLevel(90);
    retry.SetPhaseMask(2, false);
    const_cast<RewardedQuestSet&>(retry.getRewardedQuests()).insert(Ransacking);
    Accept(retry, *orc, HordeQuest);
    MoveInPresent(retry, first->GetPosition());
    UseObject(retry, *first);
    Require(retry.GetQuestObjectiveData(HordeQuest, Entry) == 1, "The original abandonment attempt did not record its pot");
    ResetPot(*first);
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = retry.FindQuestSlot(HordeQuest);
    retry.GetSession()->HandleQuestLogRemoveQuest(abandon);
    MoveInPresent(retry, orc->GetPosition());
    Accept(retry, *orc, HordeQuest);
    MoveInPresent(retry, first->GetPosition());
    UseObject(retry, *first);
    Require(retry.GetQuestObjectiveData(HordeQuest, Entry) == 1, "A fresh acceptance reused the prior attempt's pot state");
    std::cout << "PASS original three Nethergarde caches, Okrilla's native sequence and separate three-pot rewards for both factions\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckPots, false);
}

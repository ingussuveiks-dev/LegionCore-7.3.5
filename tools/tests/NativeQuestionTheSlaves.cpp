#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "GameTime.h"
#include "LootPackets.h"
#include "QuestItemObjectUse.h"
#include <thread>

void AddSC_question_the_slaves();

namespace
{
namespace DeepholmRescue = QuestionTheSlaves;
constexpr uint32 Previous = 26256, Followup = 26260, Maruut = 43065;

void LoadDeepholm()
{
    LoadBarrensQuests(
#include "NativeQuestionTheSlaves.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=154607 OR (map=646 AND id=44768)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=49137 OR (map=646 AND id IN(201969,205098))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(26256,26261,26260)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(26256,26261,26260)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=205097");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=44768");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original coffer's quest loot is missing");
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25163814);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{DeepholmRescue::MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{DeepholmRescue::MapId,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_question_the_slaves();
    sScriptMgr->SwapScriptContext(true);
}

GameObject& FindObject(Map& map, uint64 spawn, uint32 entry)
{
    auto placement = sObjectMgr->GetGOData(spawn);
    Require(placement && placement->id == entry, "A placed Deepholm object uses the wrong original template");
    map.LoadGrid(placement->posX, placement->posY);
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(DeepholmRescue::MapId, entry, spawn));
    Require(object != nullptr, "A placed Deepholm gameobject was absent from its original grid");
    for (uint32 elapsed = 0; object->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        object->Update(1000);
    return *object;
}

void UseObject(Player& player, GameObject const& object, bool report = false)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse packet{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        packet.Guid = object.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(packet);
        return;
    }
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = object.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
}

void Arrive(Player& player, WorldObject const& object)
{
    Move(player, object.GetPosition());
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void Tick(Player& player, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        player.Unit::Update(100);
}

void LootCoffer(Player& player, GameObject& coffer)
{
    Arrive(player, coffer);
    Require(coffer.GetGOInfo()->GetLockId() == 1691 && player.CastSpell(&coffer, 3365, false) == SPELL_CAST_OK,
        "The original Slavemaster's Coffer Opening failed");
    Tick(player, 9000);
    auto loot = coffer.IsPersonal() ? player.GetPersonalLoot(coffer.GetGUID()) : &coffer.loot;
    Require(loot, "The original coffer did not create its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == DeepholmRescue::Key, "The coffer did not offer exactly one original key");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = coffer.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(DeepholmRescue::Key) == 1 && !player.HasQuestForItem(DeepholmRescue::Key), "The coffer key did not enter the bag or lost its native source limit");
}

void CheckDeepholm()
{
    LoadDeepholm();
    Map map(DeepholmRescue::MapId, 342, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(154607);
    Require(placement && placement->id == Maruut, "The original Maruut Stonebinder placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(DeepholmRescue::MapId, Maruut, 154607));
    Require(giver && giver->IsAlive(), "The original Maruut Stonebinder failed to load");
    GameObject& coffer = FindObject(map, DeepholmRescue::CofferSpawn, DeepholmRescue::Coffer);
    std::array<GameObject*, 42> chains{};
    std::unordered_set<ObjectGuid> miners;
    for (uint32 index = 0; index < chains.size(); ++index)
    {
        GameObject& chain = FindObject(map, 49276 + index, DeepholmRescue::Chain);
        chains[index] = &chain;
        auto miner = chain.FindNearestCreature(DeepholmRescue::Miner, 2.0f);
        Require(miner && miner->AI()->GetData(DeepholmRescue::InChains) && miners.insert(miner->GetGUID()).second &&
            chain.GetGOInfo()->GetLockId() == DeepholmRescue::Lock, "A chain does not have its own original captive or lock");
    }

    bool const horde = sConfigMgr->GetBoolDefault("NativeQuestionTheSlaves.Horde", false);
    LootPlayer player(KeepSession(map, "Deepholm rescue owner"), map, 815, giver->GetPosition());
    LootPlayer outsider(KeepSession(map, "Deepholm observer"), map, 816, coffer.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    PrepareVisitor(outsider, horde ? RACE_HUMAN : RACE_ORC);
    player.SetLevel(82);
    outsider.SetLevel(82);
    Arrive(player, *giver);
    Accept(player, *giver, DeepholmRescue::Quest);
    Require(player.GetQuestStatus(DeepholmRescue::Quest) == QUEST_STATUS_NONE, "Missing Deepholm prerequisite was accepted");
    player.SetRewardedQuest(Previous);
    Accept(player, *giver, DeepholmRescue::Quest);
    Require(player.GetQuestStatus(DeepholmRescue::Quest) == QUEST_STATUS_INCOMPLETE, "Maruut did not offer Question the Slaves");
    Require(!outsider.HasQuestForItem(DeepholmRescue::Key) && player.HasQuestForItem(DeepholmRescue::Key), "The key loot was visible in the wrong quest state");

    Arrive(player, *chains[0]);
    UseObject(player, *chains[0]);
    Tick(player, 3000);
    Require(!player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom), "A chain opened without the original key");
    LootCoffer(player, coffer);
    UseObject(player, *chains[0]);
    Tick(player, 3000);
    Require(!player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom), "An out-of-range chain opened remotely");
    Arrive(player, *chains[0]);
    UseObject(player, *chains[0]);
    Arrive(player, coffer);
    Tick(player, 9000);
    Require(!player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom) && chains[0]->isSpawned(),
        "Leaving during the key cast still released the miner or consumed the chain");

    for (uint32 index = 0; index < 6; ++index)
    {
        GameObject& chain = *chains[index];
        Arrive(player, chain);
        Arrive(outsider, chain);
        auto captive = chain.FindNearestCreature(DeepholmRescue::Miner, 2.0f);
        Require(captive && captive->AI()->GetData(DeepholmRescue::InChains), "An original captive is not ready");
        auto binding = QuestItemObjectUse::ForObject(chain.GetEntry());
        if (!binding || !QuestItemObjectUse::CanUse(&chain, &player, *binding))
            std::cerr << "Chain admission: zone=" << chain.GetZoneId() << " flags=" << chain.GetUInt32Value(GAMEOBJECT_FIELD_FLAGS)
                      << " state=" << unsigned(chain.getLootState()) << " phase=" << chain.InSamePhase(&player) << " los="
                      << player.IsWithinLOSInMap(&chain) << " visible=" << player.canSeeOrDetect(&chain) << '\n';
        Require(binding && QuestItemObjectUse::CanUse(&chain, &player, *binding), "The authored keyed chain declined its actual eligible rescuer");
        chain.Use(&player);
        UseObject(player, chain, true);
        Require(player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom) == index, "Direct use or a report packet fabricated a completed lock cast");
        UseObject(player, chain);
        Tick(player, 9000);
        if (player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom) != index + 1)
            std::cerr << "Key cast at chain " << chain.GetDBTableGUIDLow() << " with "
                << player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom) << " credits, diagnostic result="
                << player.CastSpell(&chain, DeepholmRescue::OpenChain, false,
                QuestItemObjectUse::FindUsableItem(player, *binding)) << '\n';
        Require(player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom) == index + 1 && !captive->AI()->GetData(DeepholmRescue::InChains) &&
            !outsider.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom) && player.GetItemCount(DeepholmRescue::Key) == 1,
            "The native spell did not release one actual captive for its key owner");
        std::this_thread::sleep_for(2200ms);
        GameTime::UpdateGameTimers();
        UseObject(player, chain);
        Tick(player, 9000);
        Require(player.GetQuestObjectiveData(DeepholmRescue::Quest, DeepholmRescue::Freedom) == index + 1, "The same captive credited twice");
        captive->Update(3000);
        map.MoveAllCreaturesInMoveList();
        chain.Update(1000);
    }

    Require(player.GetQuestStatus(DeepholmRescue::Quest) == QUEST_STATUS_COMPLETE, "Six physical miner releases did not complete the quest");
    Reward(player, player, DeepholmRescue::Quest);
    Require(player.GetQuestRewardStatus(DeepholmRescue::Quest), "The original Deepholm tracker reward failed");
    Arrive(player, *giver);
    if (player.GetQuestStatus(Followup) == QUEST_STATUS_NONE)
        Accept(player, *giver, Followup);
    Require(player.GetQuestStatus(Followup) != QUEST_STATUS_NONE, "The Forgemaster's Log was unavailable after rescue");
    std::cout << "PASS native Question the Slaves coffer, 42 locked chains, six miner releases, reward and follow-up\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDeepholm, false);
}

#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTriggerData.h"
#include "CreatureTextMgr.h"
#include "InstanceSaveMgr.h"
#include "LFGMgr.h"
#include "LootPackets.h"
#include "MapInstanced.h"
#include "../../src/server/scripts/Northrend/Nexus/EyeOfEternity/eye_of_eternity.h"

void AddSC_boss_malygos();
void AddSC_instance_eye_of_eternity();

namespace
{
constexpr uint32 Northrend = 571, Eye = 616, Krasus = 27990;
constexpr uint32 NormalQuest = 13384, HeroicQuest = 13385;
constexpr uint32 NormalHeart = 44650, HeroicHeart = 44651;
constexpr uint64 KrasusSpawn = 73290;
Position const HeartLocation{755.351f, 1298.31f, 223.909f, 0.0f};

void LoadHeartQuests()
{
    LoadBarrensQuests(
#include "NativeEyeHeartOfMagic.inc"
        , 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(73290,74148,196625)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13384,13385)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(13384,13385)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE ScriptName LIKE '%malygos%' OR ScriptName LIKE '%alexstrasza%' OR ScriptName LIKE 'spell_eoe_%'");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original NPC text");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadInstanceTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatureClassLevelStats();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons();
    sObjectMgr->LoadInstanceEncounters();
    sCreatureTextMgr->LoadCreatureTexts();
    sScriptDataStore->LoadSpellScriptNames();
    auto& loot = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry IN(26859,26860)";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() >= 2, "The two Heart of Magic loot templates were missing");
    loot = original;
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Northrend,{}},{Eye,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Northrend,{}},{Eye,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_malygos();
    AddSC_instance_eye_of_eternity();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void JoinMap(LootPlayer& player, Map& destination, Position const& position)
{
    player.GetMap()->RemovePlayerFromMap(&player, false);
    player.Relocate(position);
    player.SetMap(&destination);
    player.GetSession()->SetMap(&destination);
    Require(destination.AddPlayerToMap(&player), "Could not join the real quest or encounter map");
}

void CheckHeart()
{
    LoadHeartQuests();
    bool const heroic = sConfigMgr->GetBoolDefault("NativeEyeHeartOfMagic.Heroic", false);
    Difficulty const difficulty = heroic ? DIFFICULTY_25_N : DIFFICULTY_10_N;
    uint32 const quest = heroic ? HeroicQuest : NormalQuest;
    uint32 const otherQuest = heroic ? NormalQuest : HeroicQuest;
    uint32 const item = heroic ? HeroicHeart : NormalHeart;
    uint32 const heartEntry = heroic ? GO_HEART_OF_MAGIC_25 : GO_HEART_OF_MAGIC_10;
    uint32 const otherHeart = heroic ? GO_HEART_OF_MAGIC_10 : GO_HEART_OF_MAGIC_25;
    Map city(Northrend, 300, 0, DIFFICULTY_NONE);
    MapInstanced parent(Eye, 300);
    InstanceMap raid(Eye, 300, 990616, difficulty, &parent);
    raid.CreateInstanceData(nullptr);
    auto instance = raid.GetInstanceScript();
    Require(instance && sInstanceSaveMgr->AddInstanceSave(Eye, raid.GetInstanceId(), difficulty, 0, {}, 0, true, true),
        "The Eye of Eternity did not create its original instance and save");
    auto data = sObjectMgr->GetCreatureData(KrasusSpawn);
    Require(data && data->id == Krasus && data->mapid == Northrend, "Krasus's original Northrend placement is absent");
    city.LoadGrid(data->posX, data->posY);
    auto krasus = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Northrend, Krasus, KrasusSpawn));
    Require(krasus && krasus->IsAlive(), "Krasus did not publish at Wyrmrest Temple");
    LootPlayer player(KeepSession(city, "Heart of Magic quest"), city, 942, krasus->GetPosition());
    auto unbind = [difficulty](LootPlayer* visitor) { visitor->UnbindInstance(Eye, difficulty, true); };
    auto registration = std::unique_ptr<LootPlayer, decltype(unbind)>(&player, unbind);
    PrepareVisitor(player, heroic ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    Accept(player, *krasus, quest);
    Accept(player, *krasus, otherQuest);
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.GetQuestStatus(otherQuest) == QUEST_STATUS_INCOMPLETE,
        "Krasus did not offer both original difficulty quests");

    JoinMap(player, raid, HeartLocation);
    auto bossData = sObjectMgr->GetCreatureData(196625);
    Require(bossData && bossData->id == NPC_MALYGOS, "The raid was missing Malygos's original placement");
    raid.LoadGrid(bossData->posX, bossData->posY);
    auto malygos = raid.GetCreature(instance->GetGuidData(DATA_MALYGOS));
    auto bunny = raid.GetCreature(instance->GetGuidData(DATA_GIFT_BOX_BUNNY_GUID));
    Require(malygos && malygos->IsAIEnabled && bunny && bunny->GetEntry() == NPC_ALEXSTRASZAS_GIFT,
        "Malygos or the original gift summon was absent");
    Require(!player.FindNearestGameObject(heartEntry, 15.0f), "A Heart of Magic was present before the encounter death");
    // Exercise the real death and gift callback without replaying the unchanged encounter phases.
    player.Kill(malygos, false);
    auto chest = player.FindNearestGameObject(heartEntry, 15.0f);
    Require(!malygos->IsAlive() && chest && !player.FindNearestGameObject(otherHeart, 15.0f),
        "Malygos's death did not publish exactly the right Heart of Magic chest");
    for (uint32 elapsed = 0; chest->getLootState() == GO_NOT_READY && elapsed < 30000; elapsed += 1000)
        chest->Update(1000);
    Require(chest->getLootState() == GO_READY, "The Heart of Magic chest never reached its native ready state");
    Move(player, chest->GetPosition());
    player.SendLoot(chest->GetGUID(), LOOT_CORPSE);
    auto loot = chest->IsPersonal() ? player.GetPersonalLoot(chest->GetGUID()) : &chest->loot;
    Require(loot && player.GetLootGUID() == chest->GetGUID(), "The actual Heart of Magic chest did not open its loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    std::cout << "Heart chest=" << chest->GetEntry() << " difficulty=" << uint32(raid.GetLootDifficulty())
        << " quest item needed=" << player.HasQuestForItem(item) << " loot count=" << response.Items.size() << '\n';
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == item,
        "The correct 10/25-player quest item was missing or mixed with the other difficulty");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), response.Items.front().LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(chest->GetGUID());
    Require(player.GetItemCount(item) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE &&
        player.GetQuestStatus(otherQuest) == QUEST_STATUS_INCOMPLETE, "Exactly one genuine heart should complete its corresponding quest");
    JoinMap(player, city, krasus->GetPosition());
    Reward(player, *krasus, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(item), "Krasus did not consume the appropriate heart on turn-in");
    std::cout << "PASS native Malygos Heart of Magic, one matching loot item, original Krasus reward: " << quest << '\n';
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckHeart, false);
}

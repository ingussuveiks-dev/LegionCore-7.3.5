#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartScriptMgr.h"
#include "TanithriaTailoring.h"

void AddSC_tanithria_tailoring();

namespace
{
using namespace TanithriaTailoring;
constexpr uint32 Previous = 38944, Next = 38946, Tanithria = 93542, ShopZone = 7502;

struct Material { uint32 ObjectEntry, Spawn, ItemEntry, Count; };
constexpr Material Materials[] = {
    {242633, 136222, 127286, 20},
    {242634, 136224, 127287, 1},
    {242636, 110436, 127289, 1},
    {242638, 110434, 127291, 1}
};

void LoadShop(bool baseline)
{
    LoadBarrensQuests(
#include "NativeTanithriaTailoring.inc"
        , 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=272766");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(136222,136224,110436,110434,110441)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(242633,242634,242636,242638,242640)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(242633,242634,60878,60880)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38945,38946) AND id=93542");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=38945");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=93542 AND source_type=0 AND id IN(0,2)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=93542");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=4 AND SourceGroup IN(242633,242634,60878,60880)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(186017,186738)");
    if (baseline)
        WorldDatabase.DirectExecute("INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,"
            "action_type,action_param1,target_type,comment) VALUES (93542,0,0,0,19,100,38945,33,94349,7,'Original credit at acceptance')");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 4, "The original tailoring materials did not load");
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_tanithria_tailoring();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
}

void Collect(LootPlayer& player, Map& map, Material const& material)
{
    auto object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, material.ObjectEntry, material.Spawn));
    Require(object && object->isSpawned(), "An original tailoring material placement was unavailable");
    Move(player, object->GetPosition());
    object->Update(5000);
    Require(player.CastSpell(object, 6478, false) == SPELL_CAST_OK, "The original tailoring material lock was not opened");
    Advance(player, 7000);
    auto loot = object->IsPersonal() ? player.GetPersonalLoot(object->GetGUID()) : &object->loot;
    Require(loot && player.GetLootGUID() == object->GetGUID(), "Opening the original material did not create its loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == material.ItemEntry,
        "The original supply displayed the wrong material");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = object->GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(material.ItemEntry) == material.Count, "The original material quantity was not stored");
}

void CheckTailoring()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeTanithriaTailoring.Baseline", false);
    LoadShop(baseline);
    for (uint8 race : {RACE_HUMAN, RACE_UNDEAD_PLAYER})
    {
        Map map(MapId, 389450 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(-773.125f, 4585.3f);
        auto trainer = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Tanithria, 272766));
        auto table = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, FinishingTable, TableSpawn));
        Require(trainer && table && table->isSpawned(), "The original tailoring trainer or finishing table did not publish");
        LootPlayer player(KeepSession(map, "Tanithria's apprentice"), map, 389450 + race, trainer->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        PrepareVisitor(player, race);
        player.SetLevel(100);
        player.SetSkill(SKILL_TAILORING, 0, 1, 800);
        player.UpdateZone(ShopZone, ShopArea);
        player.SetRewardedQuest(Previous);
        Advance(player, 400);
        Require(!player.HasSpell(Recipe), "A visitor was given the tutorial recipe before quest acceptance");
        Accept(player, *trainer, QuestId);
        Advance(player, 500);
        if (baseline)
        {
            Require(player.GetQuestObjectiveData(QuestId, CraftingCredit) == 1 && !player.HasItemCount(Robe),
                "The old acceptance shortcut did not reproduce credit without crafting");
            continue;
        }
        Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !player.GetQuestObjectiveData(QuestId, CraftingCredit),
            "Accepting the quest applied the old crafting shortcut");
        auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
        for (auto const& objective : quest->GetObjectives())
            if (objective.ObjectID == CraftingCredit)
                player.SetQuestObjectiveData(quest, &objective, 1);
        player.SetQuestStatus(QuestId, QUEST_STATUS_COMPLETE);
        Require(!player.CanRewardQuest(quest, false) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestObjectiveData(QuestId, CraftingCredit), "An old false completion did not regain the crafting step");

        for (auto const& material : Materials)
            Collect(player, map, material);
        Move(player, table->GetPosition());
        Advance(player, 1000);
        Require(player.HasSpell(Recipe), "The original finishing table did not make its recipe available");
        Position const awayFromTable{table->GetPositionX() + 25.0f, table->GetPositionY(), table->GetPositionZ()};
        Move(player, awayFromTable);
        Advance(player, 1000);
        Require(!player.HasSpell(Recipe) && player.CastSpell(&player, Recipe, false) != SPELL_CAST_OK,
            "The recipe could be used away from the original table");

        Move(player, table->GetPosition());
        Advance(player, 1000);
        std::vector<uint16> fillers;
        for (unsigned attempt = 0; attempt < 200; ++attempt)
        {
            ItemPosCountVec position;
            auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, 25, 1);
            if (result == EQUIP_ERR_INV_FULL)
                break;
            Require(result == EQUIP_ERR_OK && !position.empty() && player.StoreNewItem(position, 25, true),
                "Could not fill the apprentice's inventory");
            fillers.push_back(position.front().pos);
        }
        Require(!fillers.empty() && fillers.size() < 200 && player.CastSpell(&player, Recipe, false) != SPELL_CAST_OK &&
            !player.GetQuestObjectiveData(QuestId, CraftingCredit), "Full bags granted crafting progress");
        for (auto const& material : Materials)
            Require(player.GetItemCount(material.ItemEntry) == material.Count, "A failed cast consumed reagents");
        for (auto position : fillers)
            player.DestroyItem(uint8(position >> 8), uint8(position), true);
        Require(player.HasSpell(Recipe) && player.CastSpell(&player, Recipe, false) == SPELL_CAST_OK,
            "The native recipe rejected its original table and reagents");
        Advance(player, 12000);
        Require(player.GetItemCount(Robe) == 1 && player.GetQuestObjectiveData(QuestId, CraftingCredit) == 1 &&
            player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The real craft did not produce and credit one robe");
        for (auto const& material : Materials)
            Require(!player.HasItemCount(material.ItemEntry), "Native crafting did not consume the original reagent quantity");
        Require(!player.HasSpell(Recipe), "The temporary recipe survived quest completion");
        Move(player, trainer->GetPosition());
        Reward(player, *trainer, QuestId);
        Require(player.GetQuestRewardStatus(QuestId), "Tanithria did not reward the genuine craft");
        Require(player.HasSpell(185919) && player.HasSpell(185920), "The two native reward recipes were not learned");
        Accept(player, *trainer, Next);
        Require(player.GetQuestStatus(Next) == QUEST_STATUS_INCOMPLETE || player.GetQuestStatus(Next) == QUEST_STATUS_COMPLETE,
            "Tanithria did not offer the next tailoring quest");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Tanithria credited crafting on quest acceptance without any robe\n" :
        "PASS Tanithria tailoring: real material loot, native craft, old-save recovery and reward for both factions\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTailoring, false); }

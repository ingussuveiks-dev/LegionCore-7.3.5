#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "LyndrasTailoring.h"
#include "SmartScriptMgr.h"

void AddSC_tanithria_tailoring();

namespace
{
using namespace LyndrasTailoring;
constexpr uint32 HardTimes = 38947, RunicCatgut = 38948, Next = 38950;
constexpr uint32 Lyndras = 93967, LyndrasSpawn = 369609, Supply = 242657, SupplySpawn = 108800;
constexpr uint32 Catgut = 127343, Silk = 124437, Robe = 127344, Bracers = 127345;

void LoadWorkshop(bool baseline)
{
    LoadBarrensQuests(
#include "NativeLyndrasTailoring.inc"
        , 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=369609");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(108799,108800)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(242657,242658)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=242657");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38949,38950) AND id=93967");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=38949 AND id=93967");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=93967 AND source_type=0 AND id IN(3,4,9)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=93967");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=4 AND SourceGroup=242657) OR (SourceTypeOrReferenceId=19 AND SourceEntry=38949)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=186018");
    if (baseline)
        WorldDatabase.DirectExecute("INSERT INTO smart_scripts (entryorguid,source_type,id,link,event_type,event_chance,event_param1,"
            "action_type,action_param1,action_param2,target_type,comment) VALUES "
            "(93967,0,3,0,19,100,38949,56,127344,1,7,'Original robe at quest acceptance'),"
            "(93967,0,4,0,19,100,38949,56,127345,1,7,'Original bracers at quest acceptance')");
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
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() == 1, "The original Lyndras catgut loot did not load");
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

void CollectCatgut(LootPlayer& player, GameObject& source)
{
    Move(player, source.GetPosition());
    source.Update(5000);
    Require(player.CastSpell(&source, 6478, false) == SPELL_CAST_OK, "The original catgut lock was not opened");
    Advance(player, 7000);
    auto loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot && player.GetLootGUID() == source.GetGUID(), "The original catgut source did not open its loot");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(response.Items.size() == 1 && response.Items.front().Loot.ItemID == Catgut && response.Items.front().Quantity == 2,
        "The original workshop showed the wrong catgut quantity");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.push_back({loot->GetGUID(), response.Items.front().LootListID});
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    Require(player.GetItemCount(Catgut) == 2, "The two original catgut pieces were not stored");
}

void CheckLyndras()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeLyndrasTailoring.Baseline", false);
    LoadWorkshop(baseline);
    for (uint8 race : {RACE_HUMAN, RACE_UNDEAD_PLAYER})
    {
        Map map(MapId, 389490 + race, 0, DIFFICULTY_NONE);
        map.LoadGrid(283.309f, 5874.39f);
        auto trainer = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Lyndras, LyndrasSpawn));
        auto table = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, FinishingTable, TableSpawn));
        auto supply = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Supply, SupplySpawn));
        Require(trainer && table && supply && table->isSpawned() && supply->isSpawned(), "Lyndras' original workshop did not publish");
        LootPlayer player(KeepSession(map, "Lyndras' apprentice"), map, 389490 + race, trainer->GetPosition());
        player.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        PrepareVisitor(player, race);
        player.SetLevel(100);
        player.SetSkill(SKILL_TAILORING, 1, 75, 800);
        uint32 const firstPrerequisite = race == RACE_HUMAN ? HardTimes : RunicCatgut;
        uint32 const otherPrerequisite = race == RACE_HUMAN ? RunicCatgut : HardTimes;
        player.SetRewardedQuest(firstPrerequisite);
        Quest const* quest = sQuestDataStore->GetQuestTemplate(QuestId);
        Require(quest && !player.CanTakeQuest(quest, false), "One prerequisite alone unlocked the Lyndras workshop");
        player.SetRewardedQuest(otherPrerequisite);
        Require(player.CanTakeQuest(quest, false), "Both original prerequisites did not unlock the Lyndras workshop");
        Accept(player, *trainer, QuestId);
        Advance(player, 500);
        if (baseline)
        {
            Require(player.HasItemCount(Robe) && player.HasItemCount(Bracers), "Original Lyndras script did not reproduce both premature items");
            continue;
        }
        Require(!player.HasItemCount(Robe) && !player.HasItemCount(Bracers) && !player.CanRewardQuest(quest, false),
            "Accepting the workshop granted clothing or reward eligibility before crafting");
        CollectCatgut(player, *supply);
        ItemPosCountVec position;
        Require(player.CanStoreNewItem(NULL_BAG, NULL_SLOT, position, Silk, 20) == EQUIP_ERR_OK && player.StoreNewItem(position, Silk, true),
            "Could not provide the two recipes' ordinary Silkweave");

        Move(player, table->GetPosition());
        Advance(player, 1000);
        Require(player.HasSpell(RobeRecipe) && player.HasSpell(BracersRecipe), "Lyndras' table did not publish both recipes");
        Position const distant{table->GetPositionX() + 28.0f, table->GetPositionY(), table->GetPositionZ()};
        Move(player, distant);
        Advance(player, 1000);
        Require(!player.HasSpell(RobeRecipe) && !player.HasSpell(BracersRecipe) && player.CastSpell(&player, RobeRecipe, false) != SPELL_CAST_OK,
            "The recipe remained usable away from Lyndras' original table");
        Move(player, table->GetPosition());
        Advance(player, 1000);
        uint32 const first = race == RACE_HUMAN ? RobeRecipe : BracersRecipe;
        uint32 const second = race == RACE_HUMAN ? BracersRecipe : RobeRecipe;
        std::vector<uint16> fillers;
        for (unsigned attempt = 0; attempt < 200; ++attempt)
        {
            ItemPosCountVec filler;
            auto const result = player.CanStoreNewItem(NULL_BAG, NULL_SLOT, filler, 25, 1);
            if (result == EQUIP_ERR_INV_FULL)
                break;
            Require(result == EQUIP_ERR_OK && !filler.empty() && player.StoreNewItem(filler, 25, true),
                "Could not fill the apprentice's inventory");
            fillers.push_back(filler.front().pos);
        }
        Require(!fillers.empty() && fillers.size() < 200 && player.CastSpell(&player, first, false) != SPELL_CAST_OK &&
            player.GetItemCount(Catgut) == 2 && player.GetItemCount(Silk) == 20 && !player.HasItemCount(Robe) && !player.HasItemCount(Bracers),
            "A failed full-inventory craft consumed materials or produced clothing");
        for (auto slot : fillers)
            player.DestroyItem(uint8(slot >> 8), uint8(slot), true);
        Require(player.CastSpell(&player, first, false) == SPELL_CAST_OK, "The first native craft was rejected at Lyndras' table");
        Advance(player, 12000);
        Require(player.GetItemCount(Catgut) == 1 && player.GetItemCount(Silk) == (first == RobeRecipe ? 5 : 15) &&
            !player.CanRewardQuest(quest, false), "First craft failed to consume its recipe or allowed an early reward");
        Require(player.CastSpell(&player, second, false) == SPELL_CAST_OK, "The second native craft was rejected at Lyndras' table");
        Advance(player, 12000);
        Require(player.GetItemCount(Robe) == 1 && player.GetItemCount(Bracers) == 1 && !player.HasItemCount(Catgut) && !player.HasItemCount(Silk) &&
            player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && !player.HasSpell(RobeRecipe) && !player.HasSpell(BracersRecipe),
            "The real crafts did not consume their materials, produce two items and close both temporary recipes");
        Move(player, trainer->GetPosition());
        Reward(player, *trainer, QuestId);
        Require(player.GetQuestRewardStatus(QuestId) && player.HasSpell(185918) && player.HasSpell(185925),
            "Lyndras did not reward both native patterns");
        Accept(player, *trainer, Next);
        Require(player.IsActiveQuest(Next), "Lyndras did not offer The Wayward Tailor");
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL: Lyndras supplied both finished items on acceptance\n" :
        "PASS Lyndras tailoring: both prerequisites, real catgut, both craft orders and the two reward recipes\n");
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckLyndras, false); }

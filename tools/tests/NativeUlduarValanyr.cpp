#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "AreaTriggerData.h"
#include "InstanceSaveMgr.h"
#include "Item.h"
#include "LFGMgr.h"
#include "LootPackets.h"
#include "MapInstanced.h"
#include "ScriptSystem.h"
#include "TemporarySummon.h"
#include "../../src/server/scripts/Northrend/Ulduar/Ulduar/ulduar.h"

void AddSC_boss_yoggsaron();
void AddSC_instance_ulduar();

namespace
{
constexpr uint32 Ulduar = 603, QuestId = 13629, Prerequisite = 13622;
constexpr uint32 Console = 194555, Sara = 33134, YoggSaron = 33288;
constexpr uint32 Shards = 45896, Hammer = 45897, ThrowShards = 64184, Roar = 64189;
constexpr int32 StartFinalPhase = 5;

struct UlduarPet : LootPet
{
    UlduarPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

void LoadValanyr()
{
    LoadBarrensQuests(
#include "NativeUlduarValanyr.inc"
        , 2);
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=13629");
    Require(bool(addon), "The original Val'anyr quest addon was missing");
    auto quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId));
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=250208");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=103506");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=13629");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_questender AS SELECT * FROM legion_world.gameobject_questender WHERE quest=13629");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=13 AND SourceEntry=64184) OR (SourceTypeOrReferenceId=1 AND SourceGroup=33288 AND SourceEntry=45897)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=64184 OR ScriptName LIKE 'spell_yogg%' OR ScriptName IN('spell_hodir_protective_gaze','spell_destabilization_matrix','spell_titanic_storm','spell_psychosis','spell_malady_of_the_mind','spell_lunatic_gaze','spell_induce_madness')");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Could not load original encounter text");
    sScriptSystemMgr->LoadScriptTexts();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadInstanceTemplate();
    sAreaTriggerDataStore->LoadAreaTriggerTeleports();
    sLFGMgr->LoadLFGDungeons();
    sObjectMgr->LoadInstanceEncounters();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sQuestDataStore->LoadGameobjectInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptDataStore->LoadSpellScriptNames();
    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const original = loot;
    loot += " WHERE Entry=33288";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Yogg-Saron's original loot table did not load");
    loot = original;
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Ulduar,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Ulduar,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_boss_yoggsaron();
    AddSC_instance_ulduar();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

void UseShards(LootPlayer& player)
{
    auto item = player.GetItemByEntry(Shards);
    Require(item && item->IsInWorld(), "The original quest did not provide the carried shards");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = ThrowShards;
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 1200);
}

void CheckValanyr()
{
    LoadValanyr();
    bool const skipThrow = sConfigMgr->GetBoolDefault("NativeUlduarValanyr.SkipThrow", false);
    MapInstanced parent(Ulduar, 300);
    InstanceMap map(Ulduar, 300, 970603, DIFFICULTY_NORMAL_RAID, &parent);
    map.CreateInstanceData(nullptr);
    auto raid = map.GetInstanceScript();
    Require(raid && sInstanceSaveMgr->AddInstanceSave(Ulduar, map.GetInstanceId(), DIFFICULTY_NORMAL_RAID, 0, {}, 0, true, true),
        "The original Ulduar instance or its in-memory save was missing");
    auto object = sObjectMgr->GetGOData(103506);
    Require(object && object->id == Console, "The original Archivum Console was missing");
    map.LoadGrid(object->posX, object->posY);
    Position const archivum{object->posX, object->posY, object->posZ, object->orientation};
    LootPlayer player(KeepSession(map, "Archivum claimant"), map, 912, archivum);
    auto unbind = [](LootPlayer* visitor) { visitor->UnbindInstance(Ulduar, DIFFICULTY_NORMAL_RAID, true); };
    auto registration = std::unique_ptr<LootPlayer, decltype(unbind)>(&player, unbind);
    PrepareVisitor(player, RACE_DWARF);
    player.SetClass(CLASS_PALADIN);
    player.SetLevel(90);
    auto console = player.FindNearestGameObject(Console, 3.0f);
    Require(console && console->GetDBTableGUIDLow() == 103506, "The normal 7.3.5 raid did not publish the Archivum Console");
    Accept(player, *console, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE, "Archivum Console ignored Ancient History");
    player.SetRewardedQuest(Prerequisite);
    Accept(player, *console, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Shards),
        "The original Archivum Console did not accept the previous quest and issue the item");

    auto placement = sObjectMgr->GetCreatureData(250208);
    Require(placement && placement->id == Sara, "The original Sara spawn is missing");
    map.LoadGrid(placement->posX, placement->posY);
    Move(player, Position{placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto sara = player.FindNearestCreature(Sara, 3.0f);
    Require(sara && sara->GetDBTableGUIDLow() == 250208, "The original Sara actor did not publish");
    auto yogg = sara->SummonCreature(YoggSaron, sara->GetPosition(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 600000);
    Require(yogg && map.GetCreature(raid->GetGuidData(DATA_YOGGSARON)) == yogg && yogg->IsAIEnabled,
        "The original summoned Yogg-Saron did not register in Ulduar");
    Move(player, yogg->GetNearPosition(7.0f, 0.0f));
    yogg->AI()->DoAction(StartFinalPhase);
    yogg->CastStop();
    UseShards(player);
    Require(!yogg->HasAura(ThrowShards), "The item accepted a quiet boss before Deafening Roar");
    Require(yogg->CastSpell(yogg, Roar, false) == SPELL_CAST_OK && yogg->FindCurrentSpellBySpellId(Roar),
        "The native Deafening Roar did not begin casting");
    Require(player.CastSpell(yogg, ThrowShards, true) != SPELL_CAST_OK, "A bare spell can throw without the quest item");
    if (!skipThrow)
    {
        Move(player, yogg->GetNearPosition(24.0f, 0.0f));
        UseShards(player);
        Require(!yogg->HasAura(ThrowShards), "The item reached Yogg-Saron from outside 20 yards");
        Move(player, yogg->GetNearPosition(7.0f, 0.0f));
        UseShards(player);
        Require(yogg->HasAura(ThrowShards) && !player.HasItemCount(Hammer), "The real throw failed or directly granted the quest loot");
    }
    yogg->CastStop();
    Unit* killer = &player;
    std::unique_ptr<UlduarPet> pet;
    if (!skipThrow)
    {
        pet = std::make_unique<UlduarPet>(player, map);
        pet->setFaction(player.getFaction());
        killer = pet.get();
    }
    killer->DealDamage(yogg, std::max(yogg->GetHealth(), yogg->GetHealth(killer)));
    Require(!yogg->IsAlive(), "Yogg-Saron did not die from real damage");
    Advance(player, 150);
    player.SendLoot(yogg->GetGUID(), LOOT_CORPSE);
    auto loot = yogg->IsPersonal() ? player.GetPersonalLoot(yogg->GetGUID()) : &yogg->loot;
    Require(loot, "The actual Yogg-Saron corpse loot did not load");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto hammer = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& item) { return item.Loot.ItemID == Hammer; });
    if (skipThrow)
    {
        Require(hammer == response.Items.end() && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
            "An ordinary Yogg-Saron death exposed the reforged hammer");
        std::cout << "PASS native Yogg-Saron kill without the authentic throw gives no hammer\n";
        return;
    }
    Require(hammer != response.Items.end(), "The genuine throw and pet kill did not make the quest loot available");
    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
    take.Loot.emplace_back(loot->GetGUID(), hammer->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->HandleAutostoreLootItemOpcode(take);
    player.GetSession()->DoLootRelease(yogg->GetGUID());
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE && player.GetItemCount(Hammer) == 1,
        "The real loot did not yield exactly one quest hammer");
    Move(player, console->GetPosition());
    Reward(player, *console, QuestId);
    Require(player.GetQuestRewardStatus(QuestId) && player.HasItemCount(46017) && !player.HasItemCount(Hammer),
        "The original Archivum Console did not exchange the loot for Val'anyr");
    std::cout << "PASS native Legion Ulduar Val'anyr: Archivum offer, actual Deafening Roar and shards, pet kill, corpse loot and reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckValanyr, false);
}

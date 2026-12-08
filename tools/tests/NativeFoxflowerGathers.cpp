#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 BrokenIsles = 1220;
constexpr uint32 ChaseTheCulprit = 40026;
constexpr uint32 TeenyBiteMarks = 40025;
constexpr uint32 ThePiedPicker = 40028;
constexpr uint32 Sample = 129119;
constexpr uint32 Stem = 129137;
constexpr uint32 Gland = 129278;
constexpr uint32 FoxflowerSample = 40024;
constexpr uint32 Node = 241641;
constexpr uint32 LootKey = 62227;
constexpr uint32 Herb = 124103;
constexpr uint32 Kuhuine = 92464;
constexpr uint64 KuhuineSpawn = 272778;

void LoadFoxflower()
{
    LoadBarrensQuests(
#include "NativeFoxflowerGathers.inc"
        , 4);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(ChaseTheCulprit));
    auto requirements = WorldDatabase.Query("SELECT RequiredSkillID,RequiredSkillPoints FROM quest_template_addon WHERE ID=40026");
    Require(bool(requirements), "The original herbalism quest requirements are missing");
    quest->RequiredSkillId = requirements->Fetch()[0].GetUInt32();
    quest->RequiredSkillPoints = requirements->Fetch()[1].GetUInt32();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=272778");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(40024,40025,40026,40028)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(40024,40025,40026,40028)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(241641,247388)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(62227,241641)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=4 AND SourceGroup IN(62227,241641)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=1 AND entryorguid=241641");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native gathering and reward messages did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() >= 1, "Foxflower loot did not load");
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

class FoxflowerPlacement : public GameObject
{
public:
    FoxflowerPlacement(Map& map, uint32 index)
    {
        auto row = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=1220 AND zoneId=7503 AND PhaseId='' ORDER BY guid LIMIT %u,1", Node, index);
        Require(bool(row), "An original Highmountain Foxflower placement is missing");
        auto fields = row->Fetch();
        m_DBTableGuid = fields[0].GetUInt64();
        Position const pos(fields[1].GetFloat(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat());
        G3D::Quat const rotation(fields[5].GetFloat(), fields[6].GetFloat(), fields[7].GetFloat(), fields[8].GetFloat());
        map.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
        Require(Create(m_DBTableGuid, Node, &map, PHASEMASK_NORMAL, pos, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the exact Foxflower placement");
        Update(10000);
        Require(getLootState() == GO_READY, "Foxflower placement failed to become ready");
    }

    ~FoxflowerPlacement()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

class Herbalist : public LootPlayer
{
public:
    Herbalist(Map& map, uint32 low, uint8 race, Position const& start) :
        LootPlayer(KeepSession(map, "Foxflower herbalist"), map, low, start)
    {
        PrepareVisitor(*this, race);
        SetLevel(100);
    }

    ~Herbalist()
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                item->RemoveFromWorld();
        GetSession()->SetPlayer(nullptr);
    }
};

void Gather(Herbalist& player, FoxflowerPlacement& node, bool canFindStem)
{
    Move(player, node.GetPosition());
    Require(player.CastSpell(&node, 2366, false) == SPELL_CAST_OK, "Native Herbalism rejected Foxflower");
    Tick(player, 4000);
    Require(player.GetLootGUID() == node.GetGUID(), "Native Herbalism did not open Foxflower");
    auto* loot = node.IsPersonal() ? player.GetPersonalLoot(node.GetGUID()) : &node.loot;
    Require(loot, "Foxflower did not publish its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    bool foundHerb = false;
    for (auto const& item : response.Items)
    {
        uint32 const id = item.Loot.ItemID;
        foundHerb |= id == Herb;
        Require(id != Gland && (id != Stem || canFindStem), "A later Foxflower rank starter dropped early");
        if (id == Herb || id == Sample || id == Stem)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    }
    Require(foundHerb, "The original node lost its ordinary Foxflower");
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = node.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CheckFoxflower()
{
    LoadFoxflower();
    auto const* node = sObjectMgr->GetGameObjectTemplate(Node);
    auto const* flourishing = sObjectMgr->GetGameObjectTemplate(247388);
    Require(node && flourishing && flourishing->GetLootId() == LootKey &&
        LootTemplates_Gameobject.HaveQuestLootFor(LootKey), "The shared world-quest source changed");
    if (std::getenv("FOXFLOWER_BASELINE"))
    {
        Require(node->GetLootId() == LootKey && LootTemplates_Gameobject.GetLootFor(Node),
            "The baseline did not reproduce the ordinary plant reading the world-quest key");
        std::cout << "EXPECTED COUNTERFACTUAL: ordinary Foxflower reads the shared world-quest table\n";
        return;
    }
    Require(node->GetLootId() == Node && LootTemplates_Gameobject.GetLootFor(Node),
        "The ordinary plant does not read its own drops");

    // Keep actual SQL probabilities and quest gates in the migration. Make the native rolls deterministic here.
    for (Rates rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY, RATE_DROP_ITEM_ARTIFACT, RATE_DROP_ZONE_LOOT})
        sWorld->setRate(rate, 1000.f);
    auto const* reward = sSpellMgr->GetSpellInfo(193421);
    Require(reward && reward->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original Foxflower rank reward is missing");
    uint32 const rank = reward->GetEffect(EFFECT_0)->TriggerSpell;
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(BrokenIsles, 400260 + race, 0, DIFFICULTY_NONE);
        auto const* start = sObjectMgr->GetCreatureData(KuhuineSpawn);
        Require(start, "Kuhuine's original placement is missing");
        map.LoadGrid(start->posX, start->posY);
        auto* kuhuine = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Kuhuine, KuhuineSpawn));
        Require(kuhuine && kuhuine->hasQuest(ChaseTheCulprit) && kuhuine->hasInvolvedQuest(ChaseTheCulprit),
            "Kuhuine's original quest relations are missing");
        Herbalist player(map, 400260 + race, race, kuhuine->GetPosition());
        player.learnSpell(2366, false, 0, false);
        player.SetSkill(SKILL_HERBALISM, 1, 100, 800);
        Accept(player, *kuhuine, ChaseTheCulprit);
        Require(player.GetQuestStatus(ChaseTheCulprit) == QUEST_STATUS_NONE, "A visitor skipped Teeny Bite Marks");
        auto const* teeny = sQuestDataStore->GetQuestTemplate(TeenyBiteMarks);
        auto const* pied = sQuestDataStore->GetQuestTemplate(ThePiedPicker);
        Require(!player.CanTakeQuest(teeny, false) && !player.CanTakeQuest(pied, false),
            "An existing starter item could skip an earlier Foxflower rank");
        uint32 sourceIndex = 0;
        while (player.GetItemCount(Herb) < 20 && sourceIndex < 20)
        {
            FoxflowerPlacement source(map, sourceIndex++);
            Gather(player, source, false);
        }
        Require(player.GetItemCount(Herb) >= 20 && player.GetQuestStatus(FoxflowerSample) == QUEST_STATUS_COMPLETE,
            "Twenty naturally gathered Foxflowers did not finish Foxflower Sample");
        uint32 const before = player.GetItemCount(Herb);
        Move(player, kuhuine->GetPosition());
        Require(!player.HasSpell(rank), "The reward rank was already known before handing in");
        Reward(player, *kuhuine, FoxflowerSample);
        Require(player.GetQuestRewardStatus(FoxflowerSample) && player.HasSpell(rank) && player.GetItemCount(Herb) == before - 20,
            "Kuhuine did not consume twenty gathered Foxflowers and teach the first rank");
        {
            FoxflowerPlacement source(map, sourceIndex);
            Gather(player, source, true);
        }
        Move(player, kuhuine->GetPosition());
        Require(player.GetQuestStatus(TeenyBiteMarks) == QUEST_STATUS_COMPLETE &&
            player.GetQuestStatus(ThePiedPicker) == QUEST_STATUS_NONE, "The ordinary plant did not open only the eligible next quest");
        Require(!player.CanTakeQuest(pied, false), "Rank three was offered before the chase reward");
        Reward(player, *kuhuine, TeenyBiteMarks);
        Require(player.GetQuestRewardStatus(TeenyBiteMarks), "Kuhuine did not accept the nibbled stem");
        Accept(player, *kuhuine, ChaseTheCulprit);
        Require(player.GetQuestStatus(ChaseTheCulprit) == QUEST_STATUS_INCOMPLETE,
            "Kuhuine did not offer the original chase after the stem turn-in");
    }
    std::cout << "PASS both factions gathered twenty Foxflowers, earned rank one, handed in the stem and accepted the chase. The world-quest key is intact.\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckFoxflower, false);
}

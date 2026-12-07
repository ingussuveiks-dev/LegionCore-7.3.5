#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 BrokenIsles = 1220;
constexpr uint32 EmpatheticHerb = 40019;
constexpr uint32 DreamleafSample = 40018;
constexpr uint32 HealthyNode = 244775;
constexpr uint32 BlightedNode = 244776;
constexpr uint32 HealthyLeaf = 129150;
constexpr uint32 BlightedLeaf = 129151;
constexpr uint32 Herb = 124102;
constexpr uint32 Kuhuine = 92464;
constexpr uint64 KuhuineSpawn = 272778;

void LoadDreamleaf()
{
    LoadBarrensQuests(
#include "NativeEmpatheticHerb.inc"
        , 2);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(EmpatheticHerb));
    auto requirements = WorldDatabase.Query("SELECT RequiredSkillID,RequiredSkillPoints FROM quest_template_addon WHERE ID=40019");
    Require(bool(requirements), "The original herbalism quest requirements are missing");
    quest->RequiredSkillId = requirements->Fetch()[0].GetUInt32();
    quest->RequiredSkillPoints = requirements->Fetch()[1].GetUInt32();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=272778");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=40019");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=40019");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(244775,244776)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(62218,62222,244775)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=4 AND SourceGroup IN(62218,62222,244775)");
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
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() >= 2, "Dreamleaf loot did not load");
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

class DreamleafPlacement : public GameObject
{
public:
    DreamleafPlacement(Map& map, uint32 entry, uint32 index)
    {
        auto row = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=1220 AND zoneId=7558 AND PhaseId='' ORDER BY guid LIMIT %u,1", entry, index);
        Require(bool(row), "An original Val'sharah Dreamleaf placement is missing");
        auto fields = row->Fetch();
        m_DBTableGuid = fields[0].GetUInt64();
        Position const pos(fields[1].GetFloat(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat());
        G3D::Quat const rotation(fields[5].GetFloat(), fields[6].GetFloat(), fields[7].GetFloat(), fields[8].GetFloat());
        map.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
        Require(Create(m_DBTableGuid, entry, &map, PHASEMASK_NORMAL, pos, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the exact Dreamleaf placement");
        Update(10000);
        Require(getLootState() == GO_READY, "Dreamleaf placement failed to become ready");
    }

    ~DreamleafPlacement()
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
        LootPlayer(KeepSession(map, "Dreamleaf herbalist"), map, low, start)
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

void Gather(Herbalist& player, DreamleafPlacement& node, uint32 objectiveItem, uint32 expectedCount)
{
    Move(player, node.GetPosition());
    Require(player.CastSpell(&node, 2366, false) == SPELL_CAST_OK, "Native Herbalism rejected the original node");
    Tick(player, 4000);
    Require(player.GetLootGUID() == node.GetGUID(), "Native Herbalism did not open the original node");
    auto* loot = node.IsPersonal() ? player.GetPersonalLoot(node.GetGUID()) : &node.loot;
    Require(loot, "The node did not publish its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    Require(std::any_of(response.Items.begin(), response.Items.end(),
        [](auto const& item) { return item.Loot.ItemID == Herb; }), "The original node lost its ordinary Dreamleaf");
    for (auto const& item : response.Items)
        if (item.Loot.ItemID == HealthyLeaf || item.Loot.ItemID == BlightedLeaf)
        {
            Require(objectiveItem && item.Loot.ItemID == objectiveItem, "The wrong quest leaf was visible");
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = node.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    if (objectiveItem)
        Require(player.GetItemCount(objectiveItem) == expectedCount, "Real herbalism loot did not increment the intended objective");
}

void CheckDreamleaf()
{
    LoadDreamleaf();
    auto const* healthy = sObjectMgr->GetGameObjectTemplate(HealthyNode);
    auto const* blighted = sObjectMgr->GetGameObjectTemplate(BlightedNode);
    Require(healthy && blighted && healthy->GetLootId() == 62218 && blighted->GetLootId() == 62222,
        "The original healthy and blighted Dreamleaf variants lost their native loot keys");
    if (std::getenv("EMPATHETIC_HERB_BASELINE"))
    {
        Require(!LootTemplates_Gameobject.GetLootFor(62218) && LootTemplates_Gameobject.HaveQuestLootFor(244775),
            "Original data did not reproduce the missing native loot table");
        std::cout << "EXPECTED COUNTERFACTUAL: the healthy node read an empty loot key, while quest loot was stored under the object entry\n";
        return;
    }

    for (Rates rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY, RATE_DROP_ITEM_ARTIFACT, RATE_DROP_ZONE_LOOT})
        sWorld->setRate(rate, 1000.f);
    auto const* reward = sSpellMgr->GetSpellInfo(193418);
    Require(reward && reward->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original Dreamleaf rank reward is missing");
    uint32 const rank = reward->GetEffect(EFFECT_0)->TriggerSpell;
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(BrokenIsles, 400190 + race, 0, DIFFICULTY_NONE);
        auto const* start = sObjectMgr->GetCreatureData(KuhuineSpawn);
        Require(start, "Kuhuine's original placement is missing");
        map.LoadGrid(start->posX, start->posY);
        auto* kuhuine = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Kuhuine, KuhuineSpawn));
        Require(kuhuine && kuhuine->hasQuest(EmpatheticHerb) && kuhuine->hasInvolvedQuest(EmpatheticHerb), "Kuhuine's original quest relations are missing");
        Herbalist player(map, 400190 + race, race, kuhuine->GetPosition());
        player.SetRewardedQuest(DreamleafSample);
        Accept(player, *kuhuine, EmpatheticHerb);
        Require(player.GetQuestStatus(EmpatheticHerb) == QUEST_STATUS_NONE, "An untrained visitor accepted the Herbalism quest");
        player.learnSpell(2366, false, 0, false);
        player.SetSkill(SKILL_HERBALISM, 1, 100, 800);
        {
            DreamleafPlacement node(map, HealthyNode, 15);
            Gather(player, node, 0, 0);
        }
        Move(player, kuhuine->GetPosition());
        Accept(player, *kuhuine, EmpatheticHerb);
        Require(player.GetQuestStatus(EmpatheticHerb) == QUEST_STATUS_INCOMPLETE, "Kuhuine did not accept the trained herbalist");
        for (uint32 count = 1; count <= 15; ++count)
        {
            DreamleafPlacement node(map, HealthyNode, count - 1);
            Gather(player, node, HealthyLeaf, count);
        }
        Require(player.GetQuestStatus(EmpatheticHerb) == QUEST_STATUS_INCOMPLETE, "Healthy leaves wrongly satisfied the full quest");
        for (uint32 count = 1; count <= 5; ++count)
        {
            DreamleafPlacement node(map, BlightedNode, count - 1);
            Gather(player, node, BlightedLeaf, count);
        }
        Move(player, kuhuine->GetPosition());
        Require(!player.HasSpell(rank), "The reward rank was already known before handing in");
        Reward(player, *kuhuine, EmpatheticHerb);
        Require(player.GetQuestRewardStatus(EmpatheticHerb) && player.HasSpell(rank) &&
            !player.HasItemCount(HealthyLeaf) && !player.HasItemCount(BlightedLeaf),
            "Native reward did not teach the Dreamleaf rank and consume both kinds of leaves");
    }
    std::cout << "PASS both factions gathered 15 healthy and 5 blighted leaves from their native nodes and received Kuhuine's reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckDreamleaf, false);
}

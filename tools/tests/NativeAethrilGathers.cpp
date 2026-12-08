#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 BrokenIsles = 1220;
constexpr uint32 SpayedByTheSpade = 40014;
constexpr uint32 AethrilSample = 40013;
constexpr uint32 Node = 244774;
constexpr uint32 LootKey = 62214;
constexpr uint32 Herb = 124101;
constexpr uint32 Sample = 129117;
constexpr uint32 Pistil = 129128;
constexpr uint32 Stamen = 129131;
constexpr uint32 Kuhuine = 92464;
constexpr uint64 KuhuineSpawn = 272778;

void LoadAethril()
{
    LoadBarrensQuests(
#include "NativeAethrilGathers.inc"
        , 2);
    auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(SpayedByTheSpade));
    auto requirements = WorldDatabase.Query("SELECT RequiredSkillID,RequiredSkillPoints FROM quest_template_addon WHERE ID=40014");
    Require(bool(requirements), "The original herbalism quest requirements are missing");
    quest->RequiredSkillId = requirements->Fetch()[0].GetUInt32();
    quest->RequiredSkillPoints = requirements->Fetch()[1].GetUInt32();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=272778");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(40013,40014)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(40013,40014)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=244774");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(62214,244774)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=4 AND SourceGroup IN(62214,244774)");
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
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))() >= 1, "Aethril loot did not load");
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

class AethrilPlacement : public GameObject
{
public:
    AethrilPlacement(Map& map, uint32 index)
    {
        auto row = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=1220 AND zoneId=7334 AND PhaseId='' ORDER BY guid LIMIT %u,1", Node, index);
        Require(bool(row), "An original Azsuna Aethril placement is missing");
        auto fields = row->Fetch();
        m_DBTableGuid = fields[0].GetUInt64();
        Position const pos(fields[1].GetFloat(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat());
        G3D::Quat const rotation(fields[5].GetFloat(), fields[6].GetFloat(), fields[7].GetFloat(), fields[8].GetFloat());
        map.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
        Require(Create(m_DBTableGuid, Node, &map, PHASEMASK_NORMAL, pos, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the exact Aethril placement");
        Update(10000);
        Require(getLootState() == GO_READY, "Aethril placement failed to become ready");
    }

    ~AethrilPlacement()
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
        LootPlayer(KeepSession(map, "Aethril herbalist"), map, low, start)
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

void Gather(Herbalist& player, AethrilPlacement& node, bool questActive)
{
    Move(player, node.GetPosition());
    Require(player.CastSpell(&node, 2366, false) == SPELL_CAST_OK, "Native Herbalism rejected Aethril");
    Tick(player, 4000);
    Require(player.GetLootGUID() == node.GetGUID(), "Native Herbalism did not open Aethril");
    auto* loot = node.IsPersonal() ? player.GetPersonalLoot(node.GetGUID()) : &node.loot;
    Require(loot, "Aethril did not publish its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    bool foundHerb = false;
    for (auto const& item : response.Items)
    {
        uint32 const id = item.Loot.ItemID;
        foundHerb |= id == Herb;
        if (id == Pistil || id == Stamen)
            Require(questActive, "Inactive Aethril quest exposed its collection items");
        if (id == Pistil || id == Stamen || id == Sample)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), item.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
        }
    }
    Require(foundHerb, "The original node lost its ordinary Aethril");
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = node.GetGUID();
    player.GetSession()->HandleLootRelease(close);
}

void CheckAethril()
{
    LoadAethril();
    auto const* node = sObjectMgr->GetGameObjectTemplate(Node);
    Require(node && node->GetLootId() == LootKey, "The original Aethril loot link was changed");
    if (std::getenv("AETHRIL_BASELINE"))
    {
        Require(!LootTemplates_Gameobject.GetLootFor(LootKey) && LootTemplates_Gameobject.HaveQuestLootFor(Node),
            "The baseline did not reproduce the empty native loot link");
        std::cout << "EXPECTED COUNTERFACTUAL: Aethril reads an empty loot key, while quest loot exists under the object entry\n";
        return;
    }

    // Keep actual SQL probabilities and quest gates in the migration. Make the native rolls deterministic here.
    for (Rates rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY, RATE_DROP_ITEM_ARTIFACT, RATE_DROP_ZONE_LOOT})
        sWorld->setRate(rate, 1000.f);
    auto const* reward = sSpellMgr->GetSpellInfo(193415);
    Require(reward && reward->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original Aethril rank reward is missing");
    uint32 const rank = reward->GetEffect(EFFECT_0)->TriggerSpell;
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(BrokenIsles, 400140 + race, 0, DIFFICULTY_NONE);
        auto const* start = sObjectMgr->GetCreatureData(KuhuineSpawn);
        Require(start, "Kuhuine's original placement is missing");
        map.LoadGrid(start->posX, start->posY);
        auto* kuhuine = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, Kuhuine, KuhuineSpawn));
        Require(kuhuine && kuhuine->hasQuest(SpayedByTheSpade) && kuhuine->hasInvolvedQuest(SpayedByTheSpade),
            "Kuhuine's original quest relations are missing");
        Herbalist player(map, 400140 + race, race, kuhuine->GetPosition());
        player.learnSpell(2366, false, 0, false);
        player.SetSkill(SKILL_HERBALISM, 1, 100, 800);
        Accept(player, *kuhuine, SpayedByTheSpade);
        Require(player.GetQuestStatus(SpayedByTheSpade) == QUEST_STATUS_NONE, "A visitor skipped Aethril Sample");
        {
            AethrilPlacement source(map, 0);
            Gather(player, source, false);
        }
        Move(player, kuhuine->GetPosition());
        Require(player.GetQuestStatus(AethrilSample) == QUEST_STATUS_COMPLETE, "The sample's original quest did not activate");
        Reward(player, *kuhuine, AethrilSample);
        Require(player.GetQuestRewardStatus(AethrilSample), "Kuhuine did not reward the gathered sample");
        Accept(player, *kuhuine, SpayedByTheSpade);
        Require(player.GetQuestStatus(SpayedByTheSpade) == QUEST_STATUS_INCOMPLETE, "Kuhuine did not offer the next Aethril quest");
        {
            AethrilPlacement source(map, 1);
            Gather(player, source, true);
        }
        Require(player.GetQuestStatus(SpayedByTheSpade) == QUEST_STATUS_COMPLETE &&
            player.GetItemCount(Pistil) == 1 && player.GetItemCount(Stamen) == 1, "Aethril collection did not grant both items exactly once");
        Move(player, kuhuine->GetPosition());
        Require(!player.HasSpell(rank), "The reward rank was already known before handing in");
        Reward(player, *kuhuine, SpayedByTheSpade);
        Require(player.GetQuestRewardStatus(SpayedByTheSpade) && player.HasSpell(rank) &&
            !player.GetItemCount(Pistil) && !player.GetItemCount(Stamen), "Kuhuine did not consume both items and teach the Aethril rank");
        {
            AethrilPlacement source(map, 2);
            Gather(player, source, false);
        }
    }
    std::cout << "PASS both factions gathered the Aethril sample, pistil and stamen, then received Kuhuine's rank reward\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckAethril, false);
}

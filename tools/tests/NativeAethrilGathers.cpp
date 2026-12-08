#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 BrokenIsles = 1220;
constexpr uint32 SpayedByTheSpade = 40014;
constexpr uint32 AethrilSample = 40013;
constexpr uint32 RaggedStripsOfSilk = 40015;
constexpr uint32 DesperationBreedsIngenuity = 40016;
constexpr uint32 ASlipOfTheHand = 40017;
constexpr uint32 Node = 244774;
constexpr uint32 LootKey = 62214;
constexpr uint32 Herb = 124101;
constexpr uint32 Sample = 129117;
constexpr uint32 Pistil = 129128;
constexpr uint32 Stamen = 129131;
constexpr uint32 RaggedSilk = 129135;
constexpr uint32 TornStrip = 129153;
constexpr uint32 Kuhuine = 92464;
constexpr uint64 KuhuineSpawn = 272778;

void LoadAethril()
{
    LoadBarrensQuests(
#include "NativeAethrilGathers.inc"
        , 5);
    auto requirements = WorldDatabase.Query("SELECT ID,RequiredSkillID,RequiredSkillPoints FROM quest_template_addon WHERE ID BETWEEN 40013 AND 40017");
    Require(requirements && requirements->GetRowCount() == 5, "The original herbalism quest requirements are missing");
    do
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(requirements->Fetch()[0].GetUInt32()));
        quest->RequiredSkillId = requirements->Fetch()[1].GetUInt32();
        quest->RequiredSkillPoints = requirements->Fetch()[2].GetUInt32();
    } while (requirements->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(272778,266387,266393,266395,266405,266406,266430,266433,266435)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 40013 AND 40017");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 40013 AND 40017");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(244774,269278,269887)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template "
        "WHERE Entry IN(62214,244774,72960,73715,269278,269887)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Item=129153 AND Entry IN(89801,90318,90379,90380,90389,90390,90616,109826)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=4 AND SourceGroup IN(62214,244774)) OR (SourceTypeOrReferenceId=30 AND SourceEntry=129135)");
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
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 8, "The eight original Withered loot rows are missing");
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

class HerbPlacement : public GameObject
{
public:
    HerbPlacement(Map& map, uint32 index, uint32 entry = Node, uint32 zone = 7334)
    {
        auto row = WorldDatabase.PQuery("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
            "FROM gameobject WHERE id=%u AND map=1220 AND zoneId=%u AND PhaseId='' ORDER BY guid LIMIT %u,1", entry, zone, index);
        Require(bool(row), "An original Legion herb placement is missing");
        auto fields = row->Fetch();
        m_DBTableGuid = fields[0].GetUInt64();
        Position const pos(fields[1].GetFloat(), fields[2].GetFloat(), fields[3].GetFloat(), fields[4].GetFloat());
        G3D::Quat const rotation(fields[5].GetFloat(), fields[6].GetFloat(), fields[7].GetFloat(), fields[8].GetFloat());
        map.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
        Require(Create(m_DBTableGuid, entry, &map, PHASEMASK_NORMAL, pos, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "Could not publish the exact herb placement");
        Update(10000);
        Require(getLootState() == GO_READY, "Herb placement failed to become ready");
    }

    ~HerbPlacement()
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

void Gather(Herbalist& player, HerbPlacement& node, bool questActive, bool collectSilk = false, bool collectHerb = false)
{
    Move(player, node.GetPosition());
    Require(player.CastSpell(&node, 2366, false) == SPELL_CAST_OK, "Native Herbalism rejected the herb");
    Tick(player, 4000);
    Require(player.GetLootGUID() == node.GetGUID(), "Native Herbalism did not open the herb");
    auto* loot = node.IsPersonal() ? player.GetPersonalLoot(node.GetGUID()) : &node.loot;
    Require(loot, "The herb did not publish its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    bool foundHerb = false;
    for (auto const& item : response.Items)
    {
        uint32 const id = item.Loot.ItemID;
        foundHerb |= id == Herb;
        if (id == Pistil || id == Stamen)
            Require(questActive, "Inactive Aethril quest exposed its collection items");
        if (id == RaggedSilk)
            Require(player.GetQuestRewardStatus(SpayedByTheSpade), "The native rank-two starter appeared before rank one");
        if (id == Pistil || id == Stamen || id == Sample || (id == RaggedSilk && collectSilk) || (id == Herb && collectHerb))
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

void CheckFelEncrusted(bool expectLoot)
{
    for (auto const& [entry, treasure] : {std::pair{269278u, 72960u}, std::pair{269887u, 73715u}})
    {
        auto* info = sObjectMgr->GetGameObjectTemplate(entry);
        Require(info && info->GetLootId() == treasure, "The native Broken Shore treasure link changed");
        Require(bool(LootTemplates_Gameobject.GetLootFor(treasure)) == expectLoot, "The linked Broken Shore loot has the wrong availability");
        if (!expectLoot)
            continue;

        for (uint8 race : {RACE_HUMAN, RACE_ORC})
        {
            uint32 const attempt = 400320 + (entry == 269887 ? 10 : 0) + race;
            Map map(BrokenIsles, attempt, 0, DIFFICULTY_NONE);
            HerbPlacement before(map, 0, entry, 7543);
            HerbPlacement after(map, 1, entry, 7543);
            Herbalist player(map, attempt, race, before.GetPosition());
            player.SetLevel(110);
            player.learnSpell(2366, false, 0, false);
            player.SetSkill(SKILL_HERBALISM, 1, 100, 800);
            Gather(player, before, false, true, true);
            Require(player.HasItemCount(Herb) && player.GetQuestStatus(RaggedStripsOfSilk) == QUEST_STATUS_NONE,
                "The herb omitted its ordinary loot or gave a starter before rank one");
            player.SetRewardedQuest(SpayedByTheSpade);
            Gather(player, after, false, true, true);
            Require(player.GetQuestStatus(RaggedStripsOfSilk) == QUEST_STATUS_COMPLETE,
                "The Broken Shore herb did not give its eligible starter");
        }
    }
    if (expectLoot)
        std::cout << "PASS both Broken Shore herb types gave ordinary herbs and the eligible rank starter to both factions\n";
    else
        std::cout << "EXPECTED COUNTERFACTUAL: both native Broken Shore herb loot keys were empty\n";
}

bool TakeStrip(Herbalist& player, Map& map, uint64 guid, bool usePet)
{
    auto* data = sObjectMgr->GetCreatureData(guid);
    Require(data, "The original Withered placement is missing");
    map.LoadGrid(data->posX, data->posY);
    auto* enemy = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(BrokenIsles, data->id, guid));
    Require(enemy && enemy->IsAlive(), "The original Withered did not enter the world");
    Move(player, enemy->GetPosition());
    enemy->SetLootRecipient(&player);
    enemy->LowerPlayerDamageReq(uint32(enemy->GetMaxHealth()));
    if (usePet)
    {
        LootPet pet(player, map);
        pet.Kill(enemy, false);
    }
    else
        player.Kill(enemy, false);
    Tick(player, 100);

    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = enemy->GetGUID();
    player.GetSession()->HandleLootUnit(open);
    auto* loot = player.GetPersonalLoot(enemy->GetGUID());
    if (!loot || !loot->GetGUID())
        loot = &enemy->loot;
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    bool found = false;
    for (auto const& slot : response.Items)
        if (slot.Loot.ItemID == TornStrip)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), slot.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            found = true;
            break;
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = enemy->GetGUID();
    player.GetSession()->HandleLootRelease(close);
    player.RemoveLoot(enemy->GetGUID());
    return found;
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
    if (char const* felEncrusted = std::getenv("FEL_ENCRUSTED_HERBS"))
    {
        CheckFelEncrusted(std::string_view(felEncrusted) == "fixed");
        return;
    }
    auto const* reward = sSpellMgr->GetSpellInfo(193415);
    Require(reward && reward->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original Aethril rank reward is missing");
    uint32 const rank = reward->GetEffect(EFFECT_0)->TriggerSpell;
    auto const* secondReward = sSpellMgr->GetSpellInfo(193416);
    Require(secondReward && secondReward->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original rank-two teaching is missing");
    uint32 const secondRank = secondReward->GetEffect(EFFECT_0)->TriggerSpell;
    bool const rankTwoBaseline = std::getenv("AETHRIL_RANK_TWO_BASELINE");
    char const* discoveryMode = std::getenv("AETHRIL_DISCOVERY_MODE");
    bool const expectDiscovery = discoveryMode && std::string_view(discoveryMode) == "fixed";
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
        Require(player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(RaggedStripsOfSilk), false) == rankTwoBaseline,
            "The item starter did not mirror the previous rank gate");
        Require(!TakeStrip(player, map, 266433, race == RACE_ORC), "An unaccepted quest exposed its corpse loot");
        Move(player, kuhuine->GetPosition());
        Accept(player, *kuhuine, SpayedByTheSpade);
        Require(player.GetQuestStatus(SpayedByTheSpade) == QUEST_STATUS_NONE, "A visitor skipped Aethril Sample");
        {
            HerbPlacement source(map, 0);
            Gather(player, source, false, false, discoveryMode != nullptr);
        }
        Require(player.GetQuestStatus(ASlipOfTheHand) == QUEST_STATUS_NONE, "Harvesting before rank two started rank three");
        Move(player, kuhuine->GetPosition());
        Require(player.GetQuestStatus(AethrilSample) == QUEST_STATUS_COMPLETE, "The sample's original quest did not activate");
        Reward(player, *kuhuine, AethrilSample);
        Require(player.GetQuestRewardStatus(AethrilSample), "Kuhuine did not reward the gathered sample");
        Accept(player, *kuhuine, SpayedByTheSpade);
        Require(player.GetQuestStatus(SpayedByTheSpade) == QUEST_STATUS_INCOMPLETE, "Kuhuine did not offer the next Aethril quest");
        {
            HerbPlacement source(map, 1);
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
            HerbPlacement source(map, 2);
            Gather(player, source, false, true);
        }
        Require(player.GetQuestStatus(RaggedStripsOfSilk) == QUEST_STATUS_COMPLETE, "The original plant did not start rank two");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, RaggedStripsOfSilk);
        Accept(player, *kuhuine, DesperationBreedsIngenuity);
        Require(player.GetQuestStatus(DesperationBreedsIngenuity) == QUEST_STATUS_INCOMPLETE, "Kuhuine did not start the six-strip quest");
        uint32 quantity = 0;
        for (uint64 guid : {266387, 266393, 266395, 266405, 266406, 266430})
        {
            Require(TakeStrip(player, map, guid, race == RACE_ORC), "The original Withered did not give its quest loot");
            ++quantity;
            Require(player.GetItemCount(TornStrip) == quantity, "A corpse changed the silk count more than once");
            if (quantity < 6)
                Require(player.GetQuestStatus(DesperationBreedsIngenuity) == QUEST_STATUS_INCOMPLETE, "The quest completed before six strips");
        }
        Require(player.GetQuestStatus(DesperationBreedsIngenuity) == QUEST_STATUS_COMPLETE, "Six genuine strips did not complete rank two");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, DesperationBreedsIngenuity);
        Require(player.GetQuestRewardStatus(DesperationBreedsIngenuity) && player.HasSpell(secondRank) && !player.GetItemCount(TornStrip),
            "Kuhuine did not consume the six strips and teach rank two");
        Require(!TakeStrip(player, map, 266435, race == RACE_ORC), "A rewarded quest exposed more strips");
        if (!discoveryMode)
            continue;

        auto const* finalReward = sSpellMgr->GetSpellInfo(193417);
        Require(finalReward && finalReward->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original rank-three teaching is missing");
        uint32 const thirdRank = finalReward->GetEffect(EFFECT_0)->TriggerSpell;
        Require(player.AddItem(Herb, 1) && player.GetQuestStatus(ASlipOfTheHand) == QUEST_STATUS_NONE,
            "An unrelated item receipt started the discovery");
        {
            HerbPlacement source(map, 3);
            Gather(player, source, false);
        }
        Require(player.GetQuestStatus(ASlipOfTheHand) == QUEST_STATUS_NONE, "Opening a plant without obtaining Aethril started the discovery");
        sWorld->setRate(RATE_DROP_ZONE_LOOT, 0.f);
        {
            HerbPlacement source(map, 4);
            Gather(player, source, false, false, true);
        }
        Require(player.GetQuestStatus(ASlipOfTheHand) == QUEST_STATUS_NONE, "A failed discovery roll opened the quest");
        sWorld->setRate(RATE_DROP_ZONE_LOOT, 1000.f);
        {
            HerbPlacement source(map, 5);
            Gather(player, source, false, false, true);
        }
        Require(player.GetQuestStatus(ASlipOfTheHand) == (expectDiscovery ? QUEST_STATUS_COMPLETE : QUEST_STATUS_NONE),
            "Native Aethril loot gave the wrong discovery result");
        if (!expectDiscovery)
            continue;

        Move(player, kuhuine->GetPosition());
        Require(!player.HasSpell(thirdRank), "The discovery skipped the original turn-in");
        Reward(player, *kuhuine, ASlipOfTheHand);
        Require(player.GetQuestRewardStatus(ASlipOfTheHand) && player.HasSpell(thirdRank),
            "Kuhuine did not reward the actual Aethril discovery");
        {
            HerbPlacement source(map, 6);
            Gather(player, source, false, false, true);
        }
        Require(player.GetQuestStatus(ASlipOfTheHand) == QUEST_STATUS_REWARDED, "Harvesting again restarted the rewarded discovery");
    }
    if (expectDiscovery)
        std::cout << "PASS both factions discovered and earned the third Aethril rank after storing harvested Aethril\n";
    else if (discoveryMode)
        std::cout << "EXPECTED COUNTERFACTUAL: harvesting Aethril after rank two gave neither faction the discovery\n";
    else if (rankTwoBaseline)
        std::cout << "EXPECTED COUNTERFACTUAL: the item quest permitted bypassing rank one, while Withered quest loot worked\n";
    else
        std::cout << "PASS both factions gathered Aethril and earned both ranks through native loot and Kuhuine's rewards\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckAethril, false);
}

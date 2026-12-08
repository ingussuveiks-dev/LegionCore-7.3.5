#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();
void AddSC_azsuna();

namespace
{
constexpr uint32 MapId = 1220, FirstRank = 40035, Handle = 40036, Blade = 40037, Page = 40038, Finale = 40039;
constexpr uint32 Kuhuine = 92464, Pile = 244850, Tharillon = 98214, Dust = 129158, Node = 244778;
constexpr uint64 KuhuineSpawn = 272778, PileSpawn = 108762;

void LoadStarlight()
{
    LoadBarrensQuests(
#include "NativeStarlightFinale.inc"
        , 5);
    auto skills = WorldDatabase.Query(
        "SELECT ID,RequiredSkillID,RequiredSkillPoints FROM quest_template_addon WHERE ID BETWEEN 40035 AND 40039");
    Require(skills && skills->GetRowCount() == 5, "The original herbalism requirements are missing");
    do
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(skills->Fetch()[0].GetUInt32()));
        quest->RequiredSkillId = skills->Fetch()[1].GetUInt32();
        quest->RequiredSkillPoints = skills->Fetch()[2].GetUInt32();
    } while (skills->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=272778");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 40035 AND 40039");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 40035 AND 40039");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(244778,244850,244853)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS "
        "SELECT * FROM legion_world.gameobject WHERE guid IN(108762,112660) UNION ALL "
        "SELECT * FROM (SELECT * FROM legion_world.gameobject WHERE id=244778 AND map=1220 AND zoneId=7637 "
        "AND PhaseId='' ORDER BY guid LIMIT 32) AS plants");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(62237,244853)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template WHERE Entry=98214");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=15 AND SourceGroup=18858) OR (SourceTypeOrReferenceId=22 AND SourceEntry IN(244850,244778)) OR "
        "(SourceTypeOrReferenceId=30 AND SourceEntry IN(129121,129140,129143)) OR "
        "(SourceTypeOrReferenceId=4 AND SourceGroup IN(62237,244853))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(98214,244850,244778)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(18844,18858)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=18858");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT t.* FROM legion_world.npc_text t JOIN gossip_menu g ON g.TextID=t.ID WHERE g.MenuID IN(18844,18858)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    Require(sObjectMgr->LoadTrinityStrings(), "Native quest messages did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sObjectMgr->LoadGameObjectTemplate();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 25400000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25400000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() == 1, "The original boss loot row is missing");
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_azsuna();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

class StarlightPlayer : public LootPlayer
{
public:
    StarlightPlayer(Map& map, uint32 low, uint8 race, Position const& start) :
        LootPlayer(KeepSession(map, "Starlight herbalist"), map, low, start)
    {
        PrepareVisitor(*this, race);
        SetLevel(100);
        learnSpell(2366, false, 0, false);
        SetSkill(SKILL_HERBALISM, 1, 100, 800);
    }

    ~StarlightPlayer()
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                item->RemoveFromWorld();
        GetSession()->SetPlayer(nullptr);
    }
};

GameObject& Placed(Map& map, uint32 entry, uint64 guid)
{
    auto* data = sObjectMgr->GetGOData(guid);
    Require(data && data->id == entry, "An original quest object placement is missing");
    map.LoadGrid(data->posX, data->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, entry, guid));
    Require(object, "The original quest object did not enter the world");
    object->Update(10000);
    return *object;
}

GameObject& Plant(Map& map, uint32 index)
{
    auto row = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=244778 ORDER BY guid LIMIT %u,1", index);
    Require(bool(row), "An original Suramar Starlight Rose placement is missing");
    uint64 guid = row->Fetch()[0].GetUInt64();
    auto* data = sObjectMgr->GetGOData(guid);
    Require(data && data->id == Node, "The original plant template is missing");
    // The full world rotates these nodes through pool 60062. The fixture
    // publishes each selected original placement without simulating that rotation.
    map.LoadGrid(data->posX, data->posY);
    auto source = std::make_unique<GameObject>();
    Require(source->LoadGameObjectFromDB(guid, &map), "The original plant could not be published");
    source->Update(10000);
    return *source.release();
}

bool Collect(StarlightPlayer& player, GameObject& source, uint32 spell, uint32 item)
{
    Move(player, source.GetPosition());
    Require(source.getLootState() == GO_READY, "The original source did not become ready");
    auto result = player.CastSpell(&source, spell, false);
    if (result != SPELL_CAST_OK)
        std::cerr << "source=" << source.GetEntry() << " spell=" << spell << " cast result=" << uint32(result) << '\n';
    Require(result == SPELL_CAST_OK, "The native opening spell rejected a quest source");
    Tick(player, 4000);
    Require(player.GetLootGUID() == source.GetGUID(), "The source did not open its own loot");
    auto* loot = source.IsPersonal() ? player.GetPersonalLoot(source.GetGUID()) : &source.loot;
    Require(loot, "The source did not publish its native loot container");
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    if (response.Items.empty())
    {
        std::cerr << "source=" << source.GetEntry() << " loot=" << source.GetGOInfo()->GetLootId()
            << " raw items=" << loot->items.size() << " personal=" << source.IsPersonal() << '\n';
        for (auto const& raw : loot->items)
            std::cerr << "raw item=" << raw.item.ItemID << '\n';
    }
    bool found = false;
    for (auto const& slot : response.Items)
    {
        uint32 const entry = slot.Loot.ItemID;
        if (entry != item && entry != Dust)
            continue;
        found |= entry == item;
        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
        take.Loot.push_back({loot->GetGUID(), slot.LootListID});
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
        player.GetSession()->HandleAutostoreLootItemOpcode(take);
    }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = source.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    return found;
}

uint32 StashOpeningSpell()
{
    auto* lock = sLockStore.LookupEntry(43);
    Require(lock, "The original lock is missing from the 26972 catalog");
    for (uint32 id : {3365, 6247, 6477, 6478, 8386})
    {
        auto* spell = sSpellMgr->GetSpellInfo(id);
        auto* effect = spell ? spell->GetEffect(EFFECT_0) : nullptr;
        if (!effect || effect->Effect != SPELL_EFFECT_OPEN_LOCK)
            continue;
        for (uint8 slot = 0; slot < MAX_LOCK_CASE; ++slot)
            if (lock->Type[slot] == LOCK_KEY_SKILL && lock->Index[slot] == effect->MiscValue)
                return id;
    }
    throw std::runtime_error("No native opening spell for Tharillon's Stash");
}

void Choose(StarlightPlayer& player, GameObject& cairn)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = cairn.GetGUID();
    select.GossipID = 18858;
    select.GossipIndex = 1;
    player.GetSession()->HandleGossipSelectOption(select);
}

void TakeNotes(StarlightPlayer& player, Creature& boss)
{
    WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
    open.Unit = boss.GetGUID();
    player.GetSession()->HandleLootUnit(open);
    auto* loot = player.GetPersonalLoot(boss.GetGUID());
    if (!loot || !loot->GetGUID())
        loot = &boss.loot;
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    for (auto const& slot : response.Items)
        if (slot.Loot.ItemID == 129209)
        {
            WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
            take.Loot.push_back({loot->GetGUID(), slot.LootListID});
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            player.GetSession()->HandleAutostoreLootItemOpcode(take);
            break;
        }
    WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
    close.Unit = boss.GetGUID();
    player.GetSession()->HandleLootRelease(close);
    player.RemoveLoot(boss.GetGUID());
}

void CheckStarlight()
{
    LoadStarlight();
    auto taughtSpell = [](uint32 teaching)
    {
        auto* spell = sSpellMgr->GetSpellInfo(teaching);
        Require(spell && spell->GetEffect(EFFECT_0)->Effect == SPELL_EFFECT_LEARN_SPELL, "The original rank teaching is absent");
        return spell->GetEffect(EFFECT_0)->TriggerSpell;
    };
    for (Rates rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY, RATE_DROP_ITEM_ARTIFACT, RATE_DROP_ZONE_LOOT})
        sWorld->setRate(rate, 1000.f);
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, 403390 + race, 0, DIFFICULTY_NONE);
        auto* start = sObjectMgr->GetCreatureData(KuhuineSpawn);
        Require(start, "Kuhuine's original Dalaran placement is missing");
        map.LoadGrid(start->posX, start->posY);
        auto* kuhuine = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Kuhuine, KuhuineSpawn));
        Require(kuhuine && kuhuine->hasQuest(Blade) && kuhuine->hasQuest(Finale), "The original rose offers are missing");
        StarlightPlayer player(map, 403390 + race, race, kuhuine->GetPosition());
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Handle), false), "An existing handle skipped rank one");
        player.SetRewardedQuest(FirstRank);
        Require(Collect(player, Plant(map, 0), 2366, 129140) && player.GetQuestStatus(Handle) == QUEST_STATUS_COMPLETE,
            "The original rose did not give the right starter");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Handle);
        Accept(player, *kuhuine, Blade);
        Require(Collect(player, Placed(map, 244853, 112660), StashOpeningSpell(), 129155) && player.GetItemCount(129155) == 1,
            "The original stash did not give the broken blade");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Blade);
        Require(player.HasSpell(taughtSpell(193428)), "Kuhuine did not teach the second Starlight Rose rank");
        Require(Collect(player, Plant(map, 1), 2366, 129143) && player.GetQuestStatus(Page) == QUEST_STATUS_COMPLETE,
            "The original rose did not give the final starter after rank two");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Page);
        Accept(player, *kuhuine, Finale);
        Require(player.GetQuestStatus(Finale) == QUEST_STATUS_INCOMPLETE, "Kuhuine did not start Tharillon's Fall");

        GameObject& pile = Placed(map, Pile, PileSpawn);
        Move(player, pile.GetPosition());
        player.DestroyItemCount(Dust, player.GetItemCount(Dust), true);
        Require(player.AddItem(Dust, 19), "Could not prepare an offering short by one");
        pile.Use(&player);
        Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(1), "Nineteen dust showed the offering choice");
        Choose(player, pile);
        Require(player.GetItemCount(Dust) == 19 && !pile.FindNearestCreature(Tharillon, 70.0f), "An incomplete offering took dust or summoned Tharillon");
        Require(player.AddItem(Dust, 21), "Could not prepare two complete offerings");
        pile.Use(&player);
        Require(player.PlayerTalkClass->GetGossipMenu().GetItem(1), "The native pile option is missing");
        Move(player, kuhuine->GetPosition());
        Choose(player, pile);
        Require(player.GetItemCount(Dust) == 40 && !pile.FindNearestCreature(Tharillon, 70.0f), "Leaving the pile consumed an offering");
        Move(player, pile.GetPosition());
        pile.Use(&player);
        Choose(player, pile);
        auto* boss = pile.FindNearestCreature(Tharillon, 70.0f);
        Require(boss && player.GetItemCount(Dust) == 20 && !player.HasItemCount(129209), "A valid offering did not publish exactly one fight before payment");
        pile.Use(&player);
        Choose(player, pile);
        Require(pile.FindNearestCreature(Tharillon, 70.0f) == boss && player.GetItemCount(Dust) == 20,
            "A second selection duplicated the same offering");
        Move(player, boss->GetPosition());
        boss->SetLootRecipient(&player);
        boss->LowerPlayerDamageReq(uint32(boss->GetMaxHealth()));
        if (race == RACE_ORC)
        {
            LootPet pet(player, map);
            pet.Kill(boss, false);
        }
        else
            player.Kill(boss, false);
        Tick(player, 100);
        Require(player.GetQuestStatus(Finale) == QUEST_STATUS_INCOMPLETE, "The boss death skipped looting the notes");
        TakeNotes(player, *boss);
        Require(player.GetQuestStatus(Finale) == QUEST_STATUS_COMPLETE && player.GetItemCount(129209) == 1,
            "The genuine boss corpse did not deliver one set of notes");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Finale);
        Require(player.HasSpell(taughtSpell(193429)) && player.GetQuestRewardStatus(Finale) && !player.HasItemCount(129209),
            "The original turn-in did not take the notes and teach rank three");
    }
    std::cout << "PASS both factions earned Starlight Rose ranks two and three through the original stash, shared boss and native quest loot.\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckStarlight, false);
}

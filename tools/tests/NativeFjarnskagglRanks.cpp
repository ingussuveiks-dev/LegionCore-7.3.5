#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipData.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"

void AddSC_SmartScripts();
void AddSC_stormheim();

namespace
{
constexpr uint32 MapId = 1220, Sample = 40029, Trowel = 40030, Books = 40031, Page = 40032, Finale = 40033;
constexpr uint32 Kuhuine = 92464, Cairn = 244844, Torgus = 98197, Herb = 124104, Node = 244777;
constexpr uint64 KuhuineSpawn = 272778, CairnSpawn = 115345;

void LoadFjarnskaggl()
{
    LoadBarrensQuests(
#include "NativeFjarnskagglRanks.inc"
        , 5);
    auto skills = WorldDatabase.Query(
        "SELECT ID,RequiredSkillID,RequiredSkillPoints FROM quest_template_addon WHERE ID BETWEEN 40029 AND 40033");
    Require(skills && skills->GetRowCount() == 5, "The original herbalism requirements are missing");
    do
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(skills->Fetch()[0].GetUInt32()));
        quest->RequiredSkillId = skills->Fetch()[1].GetUInt32();
        quest->RequiredSkillPoints = skills->Fetch()[2].GetUInt32();
    } while (skills->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=272778");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest BETWEEN 40029 AND 40033");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest BETWEEN 40029 AND 40033");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(244777,244828,244829,244830,244844)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS "
        "SELECT * FROM legion_world.gameobject WHERE guid IN(115129,115382,115537,115345) UNION ALL "
        "SELECT * FROM (SELECT * FROM legion_world.gameobject WHERE id=244777 AND map=1220 AND zoneId=7541 "
        "AND PhaseId='' ORDER BY guid LIMIT 32) AS plants");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template AS SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(62231,244828,244829,244830)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=15 AND SourceGroup=18853) OR (SourceTypeOrReferenceId=22 AND SourceEntry=244844) OR "
        "(SourceTypeOrReferenceId=30 AND SourceEntry IN(129120,129138,129142))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(98197,244844)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuID=18853");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuID=18853");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT t.* FROM legion_world.npc_text t JOIN gossip_menu g ON g.TextID=t.ID WHERE g.MenuID=18853");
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
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadGameObjectForQuests();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_stormheim();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

class FjarnskagglPlayer : public LootPlayer
{
public:
    FjarnskagglPlayer(Map& map, uint32 low, uint8 race, Position const& start) :
        LootPlayer(KeepSession(map, "Fjarnskaggl herbalist"), map, low, start)
    {
        PrepareVisitor(*this, race);
        SetLevel(100);
        learnSpell(2366, false, 0, false);
        SetSkill(SKILL_HERBALISM, 1, 100, 800);
    }

    ~FjarnskagglPlayer()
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
    auto row = WorldDatabase.PQuery("SELECT guid FROM gameobject WHERE id=244777 ORDER BY guid LIMIT %u,1", index);
    Require(bool(row), "An original Stormheim Fjarnskaggl placement is missing");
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

bool Collect(FjarnskagglPlayer& player, GameObject& source, uint32 spell, uint32 item)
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
        if (entry != item && entry != Herb && entry != 129120)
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

uint32 BookOpeningSpell()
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
    throw std::runtime_error("No native opening spell for the three books");
}

void Choose(FjarnskagglPlayer& player, GameObject& cairn)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = cairn.GetGUID();
    select.GossipID = 18853;
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckFjarnskaggl()
{
    LoadFjarnskaggl();
    for (Rates rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE,
        RATE_DROP_ITEM_EPIC, RATE_DROP_ITEM_LEGENDARY, RATE_DROP_ITEM_ARTIFACT, RATE_DROP_ZONE_LOOT})
        sWorld->setRate(rate, 1000.f);
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        Map map(MapId, 402330 + race, 0, DIFFICULTY_NONE);
        auto* start = sObjectMgr->GetCreatureData(KuhuineSpawn);
        Require(start, "Kuhuine's original Dalaran placement is missing");
        map.LoadGrid(start->posX, start->posY);
        auto* kuhuine = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Kuhuine, KuhuineSpawn));
        Require(kuhuine && kuhuine->hasQuest(Books) && kuhuine->hasQuest(Finale), "The original profession offers are missing");
        FjarnskagglPlayer player(map, 402330 + race, race, kuhuine->GetPosition());
        Require(!player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Trowel), false) &&
            !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Page), false), "A starter item could skip an earlier rank");

        uint32 plant = 0;
        for (; player.GetItemCount(Herb) < 20 && plant < 26; ++plant)
        {
            GameObject& node = Plant(map, plant);
            Require(Collect(player, node, 2366, Herb), "The actual plant did not provide Fjarnskaggl");
        }
        Require(player.GetQuestStatus(Sample) == QUEST_STATUS_COMPLETE && !player.HasItemCount(129138),
            "Twenty herbs did not open the first hand-in or a trowel dropped too early");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Sample);
        Require(player.HasSpell(193301), "The normal first turn-in did not teach rank one");
        {
            GameObject& node = Plant(map, plant++);
            Require(Collect(player, node, 2366, 129138) && player.GetQuestStatus(Trowel) == QUEST_STATUS_COMPLETE,
                "A genuine Fjarnskaggl node did not provide the next quest");
        }
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Trowel);
        Accept(player, *kuhuine, Books);
        for (auto const [entry, guid, item] : std::array<std::tuple<uint32, uint64, uint32>, 3>{{
            {244828,115382,129200}, {244829,115537,129201}, {244830,115129,129202}}})
        {
            GameObject& shelf = Placed(map, entry, guid);
            Require(Collect(player, shelf, BookOpeningSpell(), item) && player.GetItemCount(item) == 1,
                "The original Stormheim book did not give one copy");
        }
        Require(player.GetQuestStatus(Books) == QUEST_STATUS_COMPLETE, "The three original books did not complete Vrykul Herblore");
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Books);
        Require(player.HasSpell(193302), "The book turn-in did not teach rank two");
        {
            GameObject& node = Plant(map, plant++);
            Require(Collect(player, node, 2366, 129142) && player.GetQuestStatus(Page) == QUEST_STATUS_COMPLETE,
                "The next rank did not open the genuine Runed Journal Page");
        }
        Move(player, kuhuine->GetPosition());
        Reward(player, *kuhuine, Page);
        Accept(player, *kuhuine, Finale);
        Require(player.GetQuestStatus(Finale) == QUEST_STATUS_INCOMPLETE, "Kuhuine did not start the final offering");

        GameObject& cairn = Placed(map, Cairn, CairnSpawn);
        Move(player, cairn.GetPosition());
        player.DestroyItemCount(Herb, player.GetItemCount(Herb), true);
        Require(player.AddItem(Herb, 19), "Could not prepare an offering short by one");
        cairn.Use(&player);
        Require(!player.PlayerTalkClass->GetGossipMenu().GetItem(0), "Nineteen herbs showed the valid offering choice");
        Choose(player, cairn);
        Require(player.GetItemCount(Herb) == 19 && !cairn.FindNearestCreature(Torgus, 70.0f), "An incomplete offering took herbs or summoned Torgus");
        Require(player.AddItem(Herb, 21), "Could not prepare two complete offerings");
        cairn.Use(&player);
        Require(player.PlayerTalkClass->GetGossipMenu().GetItem(0), "The genuine menu failed to show the valid offering");
        Move(player, kuhuine->GetPosition());
        Choose(player, cairn);
        Require(player.GetItemCount(Herb) == 40, "Leaving the original cairn consumed an offering");
        Move(player, cairn.GetPosition());
        cairn.Use(&player);
        Choose(player, cairn);
        auto* boss = cairn.FindNearestCreature(Torgus, 70.0f);
        Require(boss && player.GetItemCount(Herb) == 20 && player.GetQuestStatus(Finale) == QUEST_STATUS_INCOMPLETE,
            "A valid offering did not publish an actual fight before payment");
        cairn.Use(&player);
        Choose(player, cairn);
        Require(cairn.FindNearestCreature(Torgus, 70.0f) == boss && player.GetItemCount(Herb) == 20,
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
        Require(player.GetQuestStatus(Finale) == QUEST_STATUS_COMPLETE, "A genuine Torgus death was not credited");
        WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
        reward.QuestGiverGUID = player.GetGUID();
        reward.QuestID = Finale;
        player.GetSession()->HandleQuestGiverChooseReward(reward);
        Require(player.HasSpell(193303) && player.GetQuestRewardStatus(Finale), "The native quest-log reward did not teach rank three");
    }
    std::cout << "PASS both factions earned all three ranks with real Fjarnskaggl, the original three books, one shared offering and native player/pet credit.\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckFjarnskaggl, false);
}

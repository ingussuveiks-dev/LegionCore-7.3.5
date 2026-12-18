#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameObjectModel.h"
#include "LootPackets.h"
#include "ScriptsData.h"
#include <fstream>

void AddSC_ungoro_crater();

namespace
{
constexpr uint32 BaitQuest = 24733;
constexpr uint32 ScentQuest = 24732;
constexpr uint32 Larkorwi = 9684;
constexpr uint32 Head = 11510;
constexpr uint32 Pouch = 11568;
constexpr uint32 Meat = 11569;
constexpr uint32 Pheromones = 11570;
constexpr uint32 Carcass = 169216;
constexpr uint32 Rock = 169217;

void LoadBait(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(176502,178017)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template WHERE entry IN(9619,9684,38263,6517)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(55283,55557)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(169216,169217,172619)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts SELECT * FROM legion_world.event_scripts WHERE id IN(3980,3981)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24732,24733)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(24732,24733)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=9684 AND Item=11510");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE item_loot_template SELECT * FROM legion_world.item_loot_template WHERE Entry=11568");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(15118,15119)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("UPDATE creature_template SET ScriptName=CASE entry WHEN 38263 THEN 'npc_ithis_pylon_guide' "
            "WHEN 6517 THEN 'npc_ungoro_tar_source' END WHERE entry IN(38263,6517)");
        WorldDatabase.DirectExecute("INSERT INTO spell_script_names VALUES (71349,'spell_garls_net'),"
            "(71969,'spell_taras_tar_scraper'),(71978,'spell_taras_tar_scraper')");
        auto migration = std::getenv("LEGION_LARKORWI_BAIT_MIGRATION");
        Require(migration, "A staged bait migration is required");
        for (int pass = 0; pass < 2; ++pass)
        {
            std::ifstream contents(migration);
            Require(bool(contents), "Could not read the bait migration");
            for (std::string statement; std::getline(contents, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(24732,24733)");
    LoadBarrensQuests(query.c_str(), 2);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    LoadGameObjectModelList(sWorld->GetDataPath());
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 180000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 56000);
    HashMapHolder<Pet>::SetSize(300);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sScriptDataStore->LoadEventScripts();
    if (!baseline)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_ungoro_crater();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    LootIdSet loaded;
    LootTemplates_Creature.LoadAndCollectLootIds(loaded);
    Require(loaded.count(Larkorwi), "Lar'korwi head loot did not load");
    loaded.clear();
    LootTemplates_Item.LoadAndCollectLootIds(loaded);
    Require(loaded.count(Pouch), "Torwa pouch loot did not load");
}

void Take(LootPlayer& player, ObjectGuid source, uint32 itemId, Loot* common)
{
    Require(player.GetLootGUID() == source, "The original source did not open its loot window");
    for (auto* loot : {common, player.GetPersonalLoot(source)})
        if (loot)
        {
            WorldPackets::Loot::LootResponse response;
            loot->BuildLootResponse(response, &player, ALL_PERMISSION);
            for (auto const& item : response.Items)
                if (item.Loot.ItemID == itemId)
                {
                    WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                    take.Loot.emplace_back(loot->GetGUID(), item.LootListID);
                    player.GetSession()->HandleAutostoreLootItemOpcode(take);
                    return;
                }
        }
    Require(false, "The expected item was missing from the actual loot response");
}

void OpenPouch(LootPlayer& player)
{
    auto* pouch = player.GetItemByEntry(Pouch);
    Require(pouch && player.GetItemCount(Pouch) == 1, "Torwa did not provide the real pouch");
    ObjectGuid const source = pouch->GetGUID();
    player.SetClientControl(&player, true);
    Require(player.GetUnitBeingMoved() == &player, "The actor does not control their own item-use mover");
    // CMSG_OPEN_ITEM sends bag before slot. Its legacy parser field names are reversed.
    WorldPacket raw(CMSG_OPEN_ITEM);
    raw << pouch->GetBagSlot() << pouch->GetSlot();
    WorldPackets::Spells::OpenItem packet{std::move(raw)};
    packet.Read();
    player.GetSession()->HandleOpenItem(packet);
    Take(player, source, Meat, &pouch->loot);
    Take(player, source, Pheromones, &pouch->loot);
    if (player.GetLootGUID() == source)
        player.GetSession()->DoLootRelease(source);
    Require(player.GetItemCount(Meat) == 1 && player.GetItemCount(Pheromones) == 1, "Actual pouch reagents did not enter carried inventory");
}

SpellCastResult UseItem(LootPlayer& player, uint32 item, uint32 spell)
{
    Item* actual = player.GetItemByEntry(item);
    Require(actual, "The actual quest item is missing");
    auto result = player.CastSpell(&player, spell, false, actual);
    Advance(player, 8000);
    return result;
}

void AcceptBait(LootPlayer& player, Creature& torwa)
{
    Move(player, torwa.GetPosition());
    Accept(player, torwa, BaitQuest);
    Require(player.GetQuestStatus(BaitQuest) == QUEST_STATUS_INCOMPLETE, "Torwa did not accept Bait after Scent");
    OpenPouch(player);
}

struct BaitHunterPet : LootPet
{
    BaitHunterPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
    }
};

void CheckBait()
{
    bool const baseline = std::getenv("LEGION_LARKORWI_BAIT_BASELINE") != nullptr;
    LoadBait(baseline);
    Map map(1, 0, 0, DIFFICULTY_NONE);
    auto* torwa = Spawn(map, 9619, 176502);
    LootPlayer player(KeepSession(map, "Un'Goro bait owner"), map, 6601921, torwa->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(54);

    Accept(player, *torwa, BaitQuest);
    Require(!player.IsActiveQuest(BaitQuest), "Bait accepted before Scent");
    player.SetRewardedQuest(ScentQuest);
    if (baseline)
        for (auto rate : {RATE_DROP_ITEM_POOR, RATE_DROP_ITEM_NORMAL, RATE_DROP_ITEM_UNCOMMON, RATE_DROP_ITEM_RARE})
            sWorld->setRate(rate, 1000.f);
    AcceptBait(player, *torwa);
    auto const* placement = sObjectMgr->GetGOData(55283);
    Require(placement && placement->id == Rock, "The actual flat rock placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* rock = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Rock, 55283));
    Require(rock, "The flat rock did not publish");
    Position const rockPosition(rock->GetPositionX(), rock->GetPositionY(), -272.052f);
    Require(sSpellMgr->GetSpellInfo(15118)->CastingReq.RequiresSpellFocus == 603 &&
        sSpellMgr->GetSpellInfo(15119)->CastingReq.RequiresSpellFocus == 604, "The original item spell focuses changed");
    if (baseline)
    {
        Require(sObjectMgr->GetCreatureData(178017) && sObjectMgr->GetGOData(55557), "The old placements did not reproduce");
        Require(sEventScripts.count(3981), "The old unguarded event did not load");
        Move(player, rockPosition);
        Require(UseItem(player, Meat, 15118) == SPELL_FAILED_REQUIRES_SPELL_FOCUS, "The old cast unexpectedly found the missing rock focus");
        auto* bypass = player.FindNearestCreature(Larkorwi, 15.f);
        Require(bypass && bypass->GetDBTableGUIDLow() == 178017 && bypass->IsAlive(), "The static raptor could not bypass the two-item bait");
        std::cout << "EXPECTED COUNTERFACTUAL the meat focus was missing and the static raptor could be fought before any bait was placed\n";
    }
    else
    {
        auto* focus = sObjectMgr->GetGOData(55557);
        Require(!sObjectMgr->GetCreatureData(178017) && focus && focus->id == 172619, "The unconditional bait bypass survived");
        Require(UseItem(player, Meat, 15118) != SPELL_CAST_OK, "The carcass could be placed back at Torwa");
        Move(player, rockPosition);
        Require(UseItem(player, Pheromones, 15119) != SPELL_CAST_OK, "Pheromones worked without the personal carcass");
        Require(UseItem(player, Meat, 15118) == SPELL_CAST_OK, "The authored meat spell failed at the original rock");
        auto* meat = player.FindNearestGameObject(Carcass, 7.f);
        Require(meat && meat->HasQuestObjectScope() && meat->GetSummonerGUID() == player.GetGUID(), "The real personal carcass did not publish");
        Require(UseItem(player, Meat, 15118) != SPELL_CAST_OK, "Another carcass was placed over the active one");

        LootPlayer guest(KeepSession(map, "Un'Goro second hunter"), map, 6601922, torwa->GetPosition());
        PrepareVisitor(guest, RACE_HUMAN);
        guest.SetLevel(54);
        guest.SetRewardedQuest(ScentQuest);
        AcceptBait(guest, *torwa);
        Move(guest, rockPosition);
        Require(!meat->CanCollideWith(&guest) && UseItem(guest, Pheromones, 15119) != SPELL_CAST_OK,
            "The other hunter could use the owner's carcass");

        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(BaitQuest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(meat->IsQuestObjectExpired() && !player.HasItemCount(Meat) && !player.HasItemCount(Pheromones), "Abandonment retained the carcass or the bait items");
        AcceptBait(player, *torwa);
        Move(player, rockPosition);
        Require(UseItem(player, Pheromones, 15119) != SPELL_CAST_OK, "A retry borrowed the abandoned carcass");
        Require(UseItem(player, Meat, 15118) == SPELL_CAST_OK && UseItem(player, Pheromones, 15119) == SPELL_CAST_OK,
            "The real meat and pheromone sequence failed");
        auto* larkorwi = player.FindNearestCreature(Larkorwi, 15.f);
        Require(larkorwi && larkorwi->ToTempSummon() && larkorwi->getVictim() == &player, "Lar'korwi did not emerge and attack at the rock");
        Require(UseItem(player, Pheromones, 15119) != SPELL_CAST_OK, "A living Lar'korwi did not block a duplicate summon");
        BaitHunterPet pet(player, map);
        double const damage = std::ceil(double(larkorwi->GetHealth(&pet)) * larkorwi->GetHealthMultiplierForTarget(&pet)) + 1;
        Require(damage > 0 && damage <= std::numeric_limits<uint32>::max(), "Invalid Lar'korwi damage");
        pet.DealDamage(larkorwi, uint32(damage));
        Tick(player, 200);
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = larkorwi->GetGUID();
        player.GetSession()->HandleLootUnit(open);
        Take(player, larkorwi->GetGUID(), Head, &larkorwi->loot);
        if (player.GetLootGUID() == larkorwi->GetGUID())
            player.GetSession()->DoLootRelease(larkorwi->GetGUID());
        Require(player.GetItemCount(Head) == 1 && player.GetQuestStatus(BaitQuest) == QUEST_STATUS_COMPLETE,
            "The head from Lar'korwi did not complete Bait");
        Move(player, torwa->GetPosition());
        Reward(player, *torwa, BaitQuest);
        Require(player.GetQuestRewardStatus(BaitQuest) && !player.HasItemCount(Head), "Torwa did not reward the actual head");
        guest.GetSession()->SetPlayer(nullptr);
        std::cout << "PASS real pouch, ordered casts at the original rock, personal carcass, retry, kill, head and Torwa reward\n";
    }
    player.GetSession()->SetPlayer(nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBait, false); }

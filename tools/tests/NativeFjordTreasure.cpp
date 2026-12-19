#define LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "NativeVashjirRescueSupplies.cpp"
#undef LEGION_VASHJIR_SUPPLY_FIXTURE_ONLY
#include "Spell.h"
#include <fstream>

namespace
{
constexpr uint32 ForgottenTreasure = 11434;
constexpr uint32 DeadRise = 11504;
constexpr uint32 Grezzix = 11508;
constexpr uint32 StreetCred = 11509;
constexpr uint32 FragranceOfMoney = 11455;
constexpr uint32 Bladder = 34076;
constexpr uint32 WaterBreathing = 44235;
constexpr uint32 Vase = 34069;
constexpr uint32 Figurine = 34070;
constexpr uint32 ScalawagPoint = 3990;

void LoadFjordTreasure(char const* migration)
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(11434,11455,11462,11504,11508,11509)");
    LoadBarrensQuests(query.c_str(), 6);
    auto provided = WorldDatabase.Query("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=11434");
    Require(provided && provided->Fetch()[0].GetUInt32() == 1, "Handsome Terry's bladder receipt is missing");
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(ForgottenTreasure))->SourceItemIdCount = 1;

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(38023,60624,60858)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN(43658,43659)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(11434,11455,11509)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(11434,11455,11509)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry IN(186885,186886)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(44017,44018)");
    if (migration)
    {
        for (auto statement : {"SHOW CREATE TABLE spell_area", "SHOW CREATE TABLE gameobject_loot_template"})
        {
            auto shadow = WorldDatabase.Query(statement);
            Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
                "The Scalawag trial needs both private tables");
        }
        std::ifstream contents(migration);
        Require(bool(contents), "The Scalawag migration could not be opened");
        for (std::string statement; std::getline(contents, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellAreas();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 300000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    LootIdSet loaded;
    LootTemplates_Gameobject.LoadAndCollectLootIds(loaded);
    Require(loaded.count(186885) && loaded.count(186886), "The original treasure chest loot tables did not load");
    auto chance = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject_loot_template "
        "WHERE (Entry=186885 AND Item=34069 OR Entry=186886 AND Item=34070) "
        "AND QuestRequired=1 AND MinCount=1 AND MaxCount=1 AND Chance=100");
    Require(chance && chance->Fetch()[0].GetUInt32() == (migration ? 2 : 0), "The scoped chest rolls had the wrong guarantee");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{571,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{571,{}}});
}

GameObject& TreasureAt(Map& map, uint32 entry, uint64 guid, uint32 lock)
{
    auto placement = sObjectMgr->GetGOData(guid);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "A native treasure chest is missing its original placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto* object = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(map.GetId(), entry, guid));
    Require(object && object->isSpawned() && object->GetGOInfo()->GetLockId() == lock, "A placed treasure chest lacked its native lock");
    Require(map.getLiquidStatus(placement->posX, placement->posY, placement->posZ, MAP_ALL_LIQUIDS) & LIQUID_MAP_UNDER_WATER,
        "A treasure chest is no longer within the actual submerged wreck");
    for (uint32 time = 0; object->getLootState() == GO_NOT_READY && time < 30000; time += 1000)
        object->Update(1000);
    return *object;
}

void CheckFjordTreasure()
{
    char const* migration = std::getenv("LEGION_FJORD_TREASURE_MIGRATION");
    LoadFjordTreasure(migration);
    Map map(571, 0, 0, DIFFICULTY_NONE);
    auto& terry = Actor(map, 24537, 60624);
    auto& grezzix = Actor(map, 24643, 38023);
    auto& harry = Actor(map, 24539, 60858);
    auto& vase = TreasureAt(map, 186885, 43658, 1691);
    auto& figurine = TreasureAt(map, 186886, 43659, 1690);
    LootPlayer player(KeepSession(map, "Howling Fjord treasure collector"), map, 6601996, terry.GetPosition());
    PrepareVisitor(player, std::getenv("LEGION_NESPIRAH_HORDE") ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(63);
    Require(!LootTemplates_Gameobject.HaveQuestLootForPlayer(vase.GetEntry(), &player) &&
        !LootTemplates_Gameobject.HaveQuestLootForPlayer(figurine.GetEntry(), &player), "An unqualified visitor was eligible for the quest treasure");
    Require(terry.IsHostileTo(&player) && !player.CanInteractWithQuestGiver(&terry),
        "Northsea Freebooters allowed interaction before The Dead Rise!");
    player.SetRewardedQuest(DeadRise);
    player.SetRewardedQuest(Grezzix);
    player.UpdateArea(player.GetAreaId());
    Advance(player, 200);
    auto const* reaction = player.GetReputationMgr().GetForcedRankIfAny(terry.getFactionTemplateEntry());
    std::cout << "POINT Scalawag area=" << player.GetAreaId() << " reaction=" << (reaction ? int(*reaction) : -1) << '\n';
    Require(player.GetAreaId() == ScalawagPoint && reaction && *reaction == (migration ? REP_FRIENDLY : REP_NEUTRAL)
        && player.HasAura(migration ? 44018 : 44017) && player.CanInteractWithQuestGiver(&terry),
        "The original rewarded area did not apply the selected pirate reaction");
    if (!migration)
    {
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL original neutral pirate reaction and non-guaranteed quest chest rolls\n";
        return;
    }

    Accept(player, terry, ForgottenTreasure);
    Require(!player.IsActiveQuest(ForgottenTreasure), "Terry accepted Forgotten Treasure before Street Cred's reward");
    Move(player, grezzix.GetPosition());
    Accept(player, grezzix, StreetCred);
    Require(player.IsActiveQuest(StreetCred), "The original Grezzix did not offer Street Cred");
    Move(player, harry.GetPosition());
    Reward(player, harry, StreetCred);
    Require(player.GetQuestRewardStatus(StreetCred), "The original Silvermoon Harry did not reward Street Cred");
    Move(player, terry.GetPosition());
    Accept(player, terry, ForgottenTreasure);
    auto* bladder = player.GetItemByEntry(Bladder);
    Require(player.GetQuestStatus(ForgottenTreasure) == QUEST_STATUS_INCOMPLETE && bladder && bladder->IsInWorld(),
        "Terry did not start the quest and provide the actual Fish Bladder");

    Move(player, vase.GetPosition());
    uint32 diveZone, diveArea;
    player.GetZoneAndAreaId(diveZone, diveArea);
    player.UpdateZone(diveZone, diveArea);
    if (diveArea != ScalawagPoint && diveZone != ScalawagPoint)
        Require(!player.HasAura(44018), "The Scalawag reaction persisted outside its actual area");
    player.SetInWater(true);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = bladder->GetGUID();
    use.bagIndex = bladder->GetBagSlot();
    use.slot = bladder->GetSlot();
    use.Cast.SpellID = WaterBreathing;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    Advance(player, 200);
    Require(player.HasAura(WaterBreathing), "The genuine Fish Bladder did not apply its native breathing aura underwater");

    Require(TakeSupplies(player, vase, Vase) && player.GetQuestStatus(ForgottenTreasure) == QUEST_STATUS_INCOMPLETE,
        "The original Amani Vase did not supply the first of two distinct objects");
    Require(TakeSupplies(player, figurine, Figurine) && player.GetQuestStatus(ForgottenTreasure) == QUEST_STATUS_COMPLETE,
        "The original Eagle Figurine did not finish the treasure objective");
    Move(player, terry.GetPosition());
    player.SetInWater(false);
    uint32 returnZone, returnArea;
    player.GetZoneAndAreaId(returnZone, returnArea);
    player.UpdateZone(returnZone, returnArea);
    Require(player.HasAura(44018) && !terry.IsHostileTo(&player), "Returning to Scalawag did not restore the genuine area reaction");
    Reward(player, terry, ForgottenTreasure);
    Require(player.GetQuestRewardStatus(ForgottenTreasure) && !player.HasItemCount(Vase) && !player.HasItemCount(Figurine) &&
        !player.HasItemCount(Bladder), "Terry did not reward the genuine artifacts and clear the used supplies");
    Accept(player, terry, FragranceOfMoney);
    Require(player.IsActiveQuest(FragranceOfMoney), "Terry did not offer his next quest after the treasure reward");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS Forgotten Treasure, real breathing item, both submerged chest locks, cleanup and successor\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckFjordTreasure, false); }

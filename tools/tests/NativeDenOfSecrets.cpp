#define main RetainedKhadgarTaskMain
#include "NativeKhadgarTask.cpp"
#undef main
#include "EventObject.h"
#include "EventObjectData.h"
#include "KhadgarTask.h"

namespace DenOfSecrets { void Register(); }

namespace
{
using KhadgarTask::DenDiscovered;
using KhadgarTask::OrbQuest;
using KhadgarTask::PrisonerQuest;
constexpr uint32 ShadowWar = 37835, BreakingBadness = 37836, DiscoverySpell = 180144;
constexpr uint32 OrbEntry = 240124, OrbSpawn = 25800024, OrbItem = 122155, OrbLock = 1690;
constexpr uint32 EventEntry = 2657, EventSpawn = 400714, Enforcer = 88663;
Position const EntryPoint{1972.f, -1481.f, -2.72f};
Position const Surface{1972.f, -1481.f, 51.90f};
Position const OrbPoint{1836.f, -1506.f, -6.50f};

void LoadDen(char const* update)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN(36017,37834,37835,37836,39023)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=14620011 OR (areaId=7460 AND id IN(88663,88664,90549))");
    WorldDatabase.DirectExecute("INSERT INTO creature (guid,id,map,zoneId,areaId,position_x,position_y,position_z,orientation,spawntimesecs) "
        "SELECT 14620011,83823,1116,6662,7157,3168,754,81.32,3.8,120 WHERE NOT EXISTS (SELECT 1 FROM creature WHERE guid=14620011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(36017,37834,37835,37836)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(36017,37834,37835,37836)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE id=240124");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=240124");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_loot_template SELECT * FROM legion_world.gameobject_loot_template WHERE Entry=240124");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry IN(88663,88664,90549)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject SELECT * FROM legion_world.eventobject WHERE guid=400714");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE eventobject_template SELECT * FROM legion_world.eventobject_template WHERE entry=2657");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=180144");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE "
        "(SourceTypeOrReferenceId=19 AND SourceEntry IN(37834,37835)) OR (SourceTypeOrReferenceId=4 AND SourceGroup=240124)");
    for (char const* table : {"quest_template_addon", "gameobject", "gameobject_template", "eventobject", "eventobject_template", "spell_script_names", "conditions"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Den repair requires isolated temporary tables");
    }
    ApplyMigration(update);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(36017,37834,37835,37836,39023)");
    LoadBarrensQuests(sql.c_str(), 5);
    auto links = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(37834,37836) ORDER BY ID");
    Require(links && links->GetRowCount() == 2, "Den quest relationships are missing");
    do
    {
        auto* fields = links->Fetch();
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()));
        Require(quest, "A Den quest is missing from its native relationship");
        quest->prevQuests.push_back(fields[1].GetInt32());
    } while (links->NextRow());

    sObjectMgr->LoadScriptNames();
    if (update)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        DenOfSecrets::Register();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->LoadSpellScriptNames();
        sScriptDataStore->ValidateSpellScripts();
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadNPCText();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameObjectForQuests();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    LootIdSet loot;
    LootTemplates_Creature.LoadAndCollectLootIds(loot);
    LootTemplates_Gameobject.LoadAndCollectLootIds(loot);
    if (update)
        sConditionMgr->LoadConditions();

    ObjectAccessor::SetGuidSize(HighGuid::Player, 360480);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, KhadgarSpawn + 64);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, OrbSpawn + 1);
    ObjectAccessor::SetGuidSize(HighGuid::EventObject, EventSpawn + 1);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(KhadgarSpawn + 1);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(378340000);
    sObjectMgr->LoadCreatures();
    if (update)
    {
        sObjectMgr->LoadGameobjects();
        sEventObjectDataStore->LoadEventObjectTemplates();
        sEventObjectDataStore->LoadEventObjects();
    }
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{MapId, {}}});
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

bool LootOrb(LootPlayer& player, GameObject& orb)
{
    if (player.CastSpell(&orb, 3365, false) == SPELL_CAST_OK)
        Tick(player, 6000);
    auto* loot = player.GetPersonalLoot(orb.GetGUID());
    if (player.GetLootGUID() != orb.GetGUID() || !loot)
        return false;

    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto item = std::find_if(response.Items.begin(), response.Items.end(), [](auto const& entry) { return entry.Loot.ItemID == OrbItem; });
    if (item == response.Items.end())
        return false;
    WorldPackets::Loot::AutoStoreLootItem request{WorldPacket(CMSG_LOOT_ITEM)};
    request.Loot.emplace_back(loot->GetGUID(), item->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(request);
    if (player.GetLootGUID() == orb.GetGUID())
    {
        WorldPackets::Loot::LootRelease release{WorldPacket(CMSG_LOOT_RELEASE)};
        release.Unit = orb.GetGUID();
        player.GetSession()->HandleLootRelease(release);
    }
    return true;
}

void DefeatDenMob(Map& map, LootPlayer& player, LootPlayer& member, uint32 spawn, uint32 entry, bool petKiller)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->areaId == 7460, "An original Shadow Council placement is missing");
    Position const point{placement->posX, placement->posY, placement->posZ, placement->orientation};
    MoveVisitor(map, player, point);
    MoveVisitor(map, member, point);
    auto* target = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, spawn));
    Require(target && target->IsAlive(), "A Shadow Council target did not load");
    target->SetLootRecipient(&player);
    target->LowerPlayerDamageReq(target->GetHealth());
    if (petKiller)
    {
        LootPet pet(player, map);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(target, false);
    }
    else
        player.Kill(target, false);
    Require(!target->IsAlive(), "A native Shadow Council death was not dispatched");
    Tick(player, 250);
    Tick(member, 250);
}

void Reward(LootPlayer& player, Creature& khadgar, uint32 quest)
{
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = khadgar.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest), "Khadgar rejected the valid Den turn-in");
}

void CheckDen()
{
    auto const* update = std::getenv("LEGION_DEN_UPDATE");
    LoadDen(update);
    Map den(MapId, 334, 0, DIFFICULTY_NONE);
    Position const towerPoint{3168.f, 754.f, 81.32f};
    den.LoadGrid(towerPoint.GetPositionX(), towerPoint.GetPositionY());
    auto* khadgar = den.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Khadgar, KhadgarSpawn));
    Require(khadgar && khadgar->hasQuest(OrbQuest), "The original Khadgar offer is missing");
    LootPlayer alliance(KeepSession(den, "Alliance Orb of Dominion"), den, 360380, towerPoint);
    LootPlayer member(KeepSession(den, "Alliance Shadow War group member"), den, 360381, towerPoint);
    LootPlayer horde(KeepSession(den, "Horde Orb of Dominion"), den, 360382, towerPoint);
    LootPlayer outsider(KeepSession(den, "Unquested Den visitor"), den, 360383, towerPoint);
    for (auto* player : {&alliance, &member, &horde, &outsider})
    {
        PrepareVisitor(*player, player == &horde ? RACE_ORC : RACE_HUMAN);
        player->SetLevel(100);
        player->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        Accept(*player, *khadgar, OrbQuest);
        Require(!player->IsActiveQuest(OrbQuest), "Orb of Dominion opened before the interrogation reward");
    }
    for (auto* player : {&alliance, &member, &horde})
    {
        player->SetRewardedQuest(PrisonerQuest);
        Accept(*player, *khadgar, OrbQuest);
        Require(player->IsActiveQuest(OrbQuest) == bool(update), "Unexpected Khadgar offer after the actual interrogation reward");
    }
    if (!update)
    {
        auto const* info = sObjectMgr->GetGameObjectTemplate(OrbEntry);
        auto spawn = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE id=240124");
        Require(info && info->GetLockId() == OrbLock && !info->GetLootId() && spawn && spawn->Fetch()[0].GetUInt64() == 0,
            "The missing Den source did not reproduce");
        std::cout << "EXPECTED COUNTERFACTUAL the Orb offer requires a placeholder and its original chest has no spawn or loot binding\n";
        return;
    }

    den.LoadGrid(EntryPoint.GetPositionX(), EntryPoint.GetPositionY());
    auto* entrance = den.GetEventObject(ObjectGuid::Create<HighGuid::EventObject>(MapId, EventEntry, EventSpawn));
    Require(entrance && entrance->eventTemplate && entrance->eventTemplate->SpellID == DiscoverySpell, "The native Den discovery event did not load");
    MoveVisitor(den, alliance, Surface);
    MoveVisitor(den, outsider, EntryPoint);
    entrance->Update(100);
    Require(!alliance.GetQuestObjectiveData(OrbQuest, DenDiscovered) && !outsider.IsActiveQuest(ShadowWar), "The surface or an outsider triggered the Den quests");
    for (auto* player : {&alliance, &horde})
        MoveVisitor(den, *player, EntryPoint);
    entrance->Update(100);
    entrance->Update(100);
    for (auto* player : {&alliance, &horde})
        Require(player->GetQuestObjectiveData(OrbQuest, DenDiscovered) == 1 && player->IsActiveQuest(ShadowWar),
            "The native spell did not record the Den and start the optional quest exactly once");

    MoveVisitor(den, alliance, OrbPoint);
    MoveVisitor(den, horde, OrbPoint);
    MoveVisitor(den, member, OrbPoint);
    MoveVisitor(den, outsider, OrbPoint);
    auto* orb = den.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, OrbEntry, OrbSpawn));
    Require(orb && orb->isSpawned() && orb->IsPersonal() && orb->GetGOInfo()->GetLockId() == OrbLock && orb->GetGOInfo()->GetLootId() == OrbEntry,
        "The original Orb of Dominion chest or lock is missing");
    orb->Update(6000);
    Require(!LootOrb(outsider, *orb) && !outsider.HasItemCount(OrbItem), "An unquested visitor looted the Orb");
    Require(!LootOrb(member, *orb) && !member.HasItemCount(OrbItem) && !member.GetQuestObjectiveData(OrbQuest, DenDiscovered),
        "The chest gave a player the Orb before the discovery event");

    FillCoinBags(horde);
    ItemPosCountVec destinations;
    Require(horde.CanStoreNewItem(NULL_BAG, NULL_SLOT, destinations, OrbItem, 1) == EQUIP_ERR_INV_FULL,
        "The Horde player still has room to store the Orb");
    for (unsigned attempt = 0; attempt < 2; ++attempt)
    {
        Require(LootOrb(horde, *orb) && !horde.HasItemCount(OrbItem) && horde.GetQuestStatus(OrbQuest) == QUEST_STATUS_INCOMPLETE,
            "A full backpack lost the Orb attempt or bypassed native item storage");
        auto* pending = horde.GetPersonalLoot(orb->GetGUID());
        Require(pending && !pending->isOpen && !pending->isLooted() && horde.GetLootGUID().IsEmpty(),
            "Closing the loot window consumed the pending personal Orb");
    }
    Require(LootOrb(alliance, *orb) && alliance.GetItemCount(OrbItem) == 1 && !LootOrb(alliance, *orb), "The Alliance picker did not receive exactly one Orb");

    MoveVisitor(den, horde, Surface);
    entrance->Update(100);
    MoveVisitor(den, horde, EntryPoint);
    MoveVisitor(den, member, EntryPoint);
    entrance->Update(100);
    Require(horde.GetQuestObjectiveData(OrbQuest, DenDiscovered) == 1 && member.GetQuestObjectiveData(OrbQuest, DenDiscovered) == 1 &&
        member.IsActiveQuest(ShadowWar), "Returning to the Den lost or duplicated discovery credit");
    MoveVisitor(den, horde, OrbPoint);
    auto* filler = horde.GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START);
    Require(filler && filler->GetEntry() == 25, "The first backpack slot must hold a filler item");
    horde.DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
    Require(LootOrb(horde, *orb) && horde.GetItemCount(OrbItem) == 1 && !LootOrb(horde, *orb),
        "The Horde picker did not receive exactly one Orb after freeing one slot and returning to the chest");

    {
        TestParty group(alliance, member, 37835);
        std::array<std::pair<uint32, uint32>, 15> const spawns{{
            {310315, 88663}, {310319, 88663}, {310321, 88663}, {310322, 88663}, {310323, 88664}, {310324, 88663},
            {310325, 88664}, {310326, 88663}, {310327, 88664}, {310330, 88664}, {310331, 88664}, {310334, 88664},
            {310336, 88664}, {310343, 90549}, {310337, 88663}}};
        uint32 amount = 0;
        for (auto const& [spawn, entry] : spawns)
        {
            DefeatDenMob(den, alliance, member, spawn, entry, amount % 2 == 0);
            ++amount;
            auto const leaderCredit = alliance.GetQuestObjectiveData(ShadowWar, Enforcer);
            auto const memberCredit = member.GetQuestObjectiveData(ShadowWar, Enforcer);
            if (leaderCredit != amount || memberCredit != amount)
                std::cerr << "Shadow Council entry=" << entry << " expected=" << amount << " owner=" << leaderCredit << " group=" << memberCredit << '\n';
            Require(leaderCredit == amount && memberCredit == amount,
                "A native kill alias lost or duplicated eligible group credit");
        }
    }
    Require(!horde.GetQuestObjectiveData(ShadowWar, Enforcer) && !outsider.GetQuestObjectiveData(ShadowWar, Enforcer),
        "A bystander shared the optional quest’s kill credit");
    for (auto* player : {&alliance, &horde})
    {
        MoveVisitor(den, *player, towerPoint);
        Reward(*player, *khadgar, OrbQuest);
        Require(!player->HasItemCount(OrbItem), "The original Orb was not handed to Khadgar");
        Accept(*player, *khadgar, BreakingBadness);
        Require(player->IsActiveQuest(BreakingBadness), "Khadgar did not offer Breaking Badness after the Orb reward");
    }
    Reward(alliance, *khadgar, ShadowWar);
    std::cout << "PASS Den of Secrets discovery and re-entry, personal Orb after two full-bag retries, native group kills and Khadgar follow-up\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckDen, false); }

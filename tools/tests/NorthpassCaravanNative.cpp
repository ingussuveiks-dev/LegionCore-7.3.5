#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "PlaguelandsCaravan.h"
#include "WaypointManager.h"

void AddSC_eastern_plaguelands();

namespace
{
using namespace PlaguelandsCaravan;
constexpr uint32 BookEntry = 205537;
constexpr uint32 BookItem = 61318;

void LoadCaravan()
{
    LoadBarrensQuests(
#include "NativeNorthpassCaravan.inc"
        , 8);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=0 AND "
        "(guid IN(124143,129932,25190041,25190042,25190073,25190074,25190075,25190076) OR id IN(45743,45744))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=38424");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(27466,27487,27488,27489,27522)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(27466,27487,27488,27489,27522)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=85393");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(45423,45547,45782,45783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=85393");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory "
        "WHERE EntryOrAura IN(45782,45783)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(46192,46193,46194)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoint_data AS SELECT * FROM legion_world.waypoint_data WHERE id=4578200");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->GetCreatureTemplate(Harness) && sObjectMgr->GetCreatureTemplate(Wagon), "Original caravan bodies are missing");
    auto eastwall = WorldDatabase.Query("SELECT COUNT(*) FROM creature WHERE guid IN(25190075,25190076)");
    Require(eastwall && eastwall->Fetch()[0].GetUInt32() == 2, "Eastwall Tarenar and Fiona were absent at their own station");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_eastern_plaguelands();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellTargetPositions();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sCreatureTextMgr->LoadCreatureTexts();
    sWaypointMgr->Load();
    auto& table = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto original = table;
    table += " WHERE Entry=34714";
    Require((LootTemplates_Gameobject.*Access(LoadLootTableTag{}))(), "The original prayer book loot is missing");
    table = original;
    auto& combatLoot = LootTemplates_Creature.*Access(LootTableNameTag{});
    original = combatLoot;
    combatLoot += " WHERE Entry IN(45743,45744)";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))(), "Missing the original Ix'lar loot catalog");
    combatLoot = original;
}

void Board(Player& player, Creature const& wagon)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = wagon.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

Creature* PersonalActor(Unit& owner, uint32 entry)
{
    for (auto const& guid : *owner.GetSummonList(entry))
        if (auto* creature = owner.GetMap()->GetCreature(guid); creature && !creature->IsDespawn() && !creature->IsQuestObjectExpired())
            return creature;
    std::list<Creature*> nearby;
    owner.GetCreatureListWithEntryInGrid(nearby, entry, 55.0f);
    for (auto* creature : nearby)
        if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == owner.GetGUID() &&
            !summon->IsDespawn() && !summon->IsQuestObjectExpired())
            return summon;
    return nullptr;
}

void TickCaravan(LootPlayer& rider, uint32 duration)
{
    Map& map = *rider.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        rider.Unit::Update(100);
        GuidList const harnesses = *rider.GetSummonList(Harness);
        for (auto const& guid : harnesses)
        {
            auto* harness = map.GetCreature(guid);
            if (!harness)
                continue;
            for (auto entry : {45433u,45434u,Wagon})
                if (auto* child = PersonalActor(*harness, entry))
                {
                    for (auto actorEntry : {46192u,46193u,46194u})
                        if (auto* actor = PersonalActor(*child, actorEntry))
                            actor->Update(100);
                    child->Update(100);
                }
            harness->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

Creature* LoadPlaguelandsCreature(Map& map, uint32 entry, uint64 guid)
{
    auto data = sObjectMgr->GetCreatureData(guid);
    Require(data && data->id == entry, "Missing Plaguelands station or combat spawn");
    map.LoadGrid(data->posX, data->posY);
    auto creature = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, entry, guid));
    Require(creature && creature->IsAlive(), "Failed to load the Plaguelands actor");
    return creature;
}

void KillIxLarEnemy(LootPlayer& rider, Creature& enemy, bool byPet)
{
    Require(enemy.IsAlive(), "Hostile spawn did not respawn before being attacked");
    Move(rider, enemy.GetPosition());
    auto kill = [&enemy](Unit& source)
    {
        uint64 health = std::max(enemy.GetHealth(), enemy.GetHealth(&source));
        float factor = std::max(1.0f, enemy.GetHealthMultiplierForTarget(&source));
        source.DealDamage(&enemy, uint32(std::ceil(double(health) * factor)) + 1, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    };
    if (byPet)
    {
        LootPet pet(rider, *rider.GetMap());
        pet.SetOwnerGUID(ObjectGuid::Empty);
        rider.SetMinion(&pet, true);
        pet.SetOwnerGUID(rider.GetGUID());
        pet.Relocate(enemy.GetPosition());
        pet.setFaction(rider.getFaction());
        pet.SetLevel(rider.getLevel());
        kill(pet);
        rider.SetMinion(&pet, false);
    }
    else
        kill(rider);
    Advance(rider, 1000);
    Require(!enemy.IsAlive(), "The original Ix'lar enemy did not die from the real lethal hit");
}

void CollectPrayerBook(LootPlayer& rider, Map& map)
{
    auto data = sObjectMgr->GetGOData(38424);
    Require(data && data->id == BookEntry, "Missing native prayer book gameobject");
    map.LoadGrid(data->posX, data->posY);
    auto book = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, BookEntry, 38424));
    Require(book && book->GetGoType() == GAMEOBJECT_TYPE_CHEST && book->GetGOInfo()->GetLockId() == 43,
        "The prayer book did not load with its original lock");
    Move(rider, book->GetPosition());
    if (!book->isSpawned())
    {
        book->Respawn();
        book->SetRespawnTime(0);
    }
    for (uint8 attempt = 0; attempt < 6 && !rider.HasItemCount(BookItem, 1, false); ++attempt)
    {
        book->Update(1000);
        Require(book->isSpawned(), "The prayer book retry reached a despawned chest");
        Require(rider.CastSpell(book, 6478, false) == SPELL_CAST_OK, "The native kneeling prayer book lock could not be opened");
        Advance(rider, 5000);
        for (auto* loot : {&book->loot, rider.GetPersonalLoot(book->GetGUID())})
            if (loot)
            {
                WorldPackets::Loot::LootResponse response;
                loot->BuildLootResponse(response, &rider, ALL_PERMISSION);
                for (auto const& item : response.Items)
                    if (item.Loot.ItemID == BookItem)
                    {
                        WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                        take.Loot.push_back({loot->GetGUID(), item.LootListID});
                        rider.GetSession()->HandleAutostoreLootItemOpcode(take);
                    }
            }
        if (!rider.HasItemCount(BookItem, 1, false))
        {
            WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
            close.Unit = book->GetGUID();
            rider.GetSession()->HandleLootRelease(close);
            book->Respawn();
            book->SetRespawnTime(0);
        }
    }
    Require(rider.HasItemCount(BookItem, 1, false) && rider.GetQuestStatus(PrayerBook) == QUEST_STATUS_COMPLETE,
        "The actual gameobject did not give Gidwin's original prayer book");
}

void CheckJourney(uint8 race)
{
    Map map(0, 300, 0, DIFFICULTY_NONE);
    auto tarenar = LoadPlaguelandsCreature(map,45729,25190075);
    auto fiona = LoadPlaguelandsCreature(map,45417,25190076);
    auto eastwall = LoadPlaguelandsCreature(map,ParkedWagon,EastwallWagonSpawn);
    auto northpass = LoadPlaguelandsCreature(map,45729,25190073);
    auto otherWagon = LoadPlaguelandsCreature(map,ParkedWagon,129932);
    LootPlayer rider(KeepSession(map, "Northpass caravan native"), map, 2748900 + race, tarenar->GetPosition());
    PrepareVisitor(rider, race);
    rider.SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_HUNTER);
    rider.SetLevel(39);

    Accept(rider, *tarenar, Northdale);
    Require(rider.GetQuestStatus(Northdale) == QUEST_STATUS_NONE, "Northdale bypassed the preceding Noxious Glade");
    const_cast<RewardedQuestSet&>(rider.getRewardedQuests()).insert(27465);
    Accept(rider, *tarenar, Northdale);
    Require(rider.GetQuestStatus(Northdale) == QUEST_STATUS_COMPLETE, "The original Northdale breadcrumb did not start");
    Move(rider, fiona->GetPosition());
    Reward(rider, *fiona, Northdale);
    Require(rider.GetQuestRewardStatus(Northdale), "Fiona could not receive Northdale at Eastwall");

    Move(rider, tarenar->GetPosition());
    Accept(rider, *tarenar, PrayerBook);
    Require(rider.GetQuestStatus(PrayerBook) == QUEST_STATUS_NONE, "Impatience bypassed Ix'lar the Underlord");
    Accept(rider, *tarenar, Underlord);
    Require(rider.GetQuestStatus(Underlord) == QUEST_STATUS_INCOMPLETE, "The original Ix'lar quest did not start");
    auto ixlar = WorldDatabase.Query("SELECT guid FROM creature WHERE id=45744");
    Require(ixlar && ixlar->GetRowCount() == 1, "Missing original Ix'lar");
    KillIxLarEnemy(rider, *LoadPlaguelandsCreature(map,45744,ixlar->Fetch()[0].GetUInt64()), true);
    auto minions = WorldDatabase.Query("SELECT guid FROM creature WHERE id=45743 ORDER BY guid");
    Require(minions && minions->GetRowCount() == 6, "Original minion placements changed");
    std::vector<Creature*> targets;
    do { targets.push_back(LoadPlaguelandsCreature(map,45743,minions->Fetch()[0].GetUInt64())); } while (minions->NextRow());
    for (size_t count = 0; count < 10; ++count)
    {
        auto* enemy = targets[count % targets.size()];
        if (!enemy->IsAlive())
        {
            enemy->Respawn(true);
            enemy->Respawn(false, 0);
        }
        KillIxLarEnemy(rider, *enemy, count % 2 == 0);
    }
    std::cout << "Ix'lar native boss=" << rider.GetQuestObjectiveData(Underlord,45744)
        << " minions=" << rider.GetQuestObjectiveData(Underlord,45743) << '\n';
    Move(rider, fiona->GetPosition());
    Reward(rider, *fiona, Underlord);
    Require(rider.GetQuestRewardStatus(Underlord), "The Underlord and ten real minion deaths did not reach Fiona's reward");

    Move(rider, tarenar->GetPosition());
    Accept(rider, *tarenar, PrayerBook);
    Require(rider.GetQuestStatus(PrayerBook) == QUEST_STATUS_INCOMPLETE, "Tarenar did not accept the post-Ix'lar handoff");
    CollectPrayerBook(rider,map);
    Move(rider, tarenar->GetPosition());
    if (race == RACE_HUMAN)
    {
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = rider.FindQuestSlot(PrayerBook);
        rider.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(rider.GetQuestStatus(PrayerBook) == QUEST_STATUS_NONE, "The original prayer book quest could not be abandoned");
        std::cout << "Book after abandoning=" << rider.GetItemCount(BookItem, true) << '\n';
        Require(!rider.HasItemCount(BookItem, 1, true) && !rider.HasQuestForItem(BookItem),
            "An abandoned attempt kept the old quest-only prayer book");
        Accept(rider, *tarenar, PrayerBook);
        Require(rider.GetQuestStatus(PrayerBook) == QUEST_STATUS_INCOMPLETE,
            "The second attempt completed without genuinely receiving the book again");
        CollectPrayerBook(rider,map);
        Move(rider, tarenar->GetPosition());
    }
    Reward(rider, *tarenar, PrayerBook);
    Require(rider.GetQuestRewardStatus(PrayerBook) && !rider.HasItemCount(BookItem, 1, true),
        "Tarenar could not receive and consume the genuine book");
    Accept(rider, *tarenar, Ride);
    Require(rider.GetQuestStatus(Ride) == QUEST_STATUS_INCOMPLETE, "Eastwall Tarenar did not offer the actual ride");

    auto otherTrip = sQuestDataStore->GetQuestTemplate(27373);
    rider.AddQuestAndCheckCompletion(otherTrip, nullptr);
    rider.KilledMonsterCredit(PlaguelandsCaravan::Credit);
    Require(rider.GetQuestObjectiveData(27373, PlaguelandsCaravan::Credit) == 1 &&
        !rider.GetQuestObjectiveData(Ride, PlaguelandsCaravan::Credit), "Shared legacy credit completed the wrong leg or stopped working");

    Move(rider, otherWagon->GetPosition());
    Board(rider, *otherWagon);
    TickCaravan(rider, 1000);
    Require(!PersonalActor(rider,Harness), "Another caravan stop started the Eastwall ride");
    Board(rider, *eastwall);
    TickCaravan(rider, 1000);
    Require(!PersonalActor(rider,Harness), "An out-of-range click started the Eastwall ride");

    Move(rider, eastwall->GetPosition());
    rider.CombatStop();
    Require(CanBoard(rider,*eastwall) && eastwall->HasFlag(UNIT_FIELD_NPC_FLAGS,UNIT_NPC_FLAG_SPELLCLICK),
        "The Eastwall carrier was unavailable for a genuine spell click");
    Board(rider,*eastwall);
    TickCaravan(rider, 4700);
    auto harness = PersonalActor(rider,Harness);
    auto wagon = rider.GetVehicleCreatureBase();
    std::cout << "Native caravan harness=" << (harness ? harness->GetEntry() : 0) << " rider seat=" << (wagon ? wagon->GetEntry() : 0) << '\n';
    Require(harness && harness->HasQuestObjectScope() && wagon && wagon->GetEntry() == Wagon && wagon->GetVehicleBase() == harness,
        "The native spell did not seat the owner on the original nested caravan");
    auto scope = harness->GetQuestObjectScope().lock();
    Require(scope && scope->Owner == rider.GetGUID(), "The accepted ride lost personal ownership");
    LootPlayer observer(KeepSession(map, "Northpass nearby non-owner"), map, 2748980 + race, harness->GetPosition());
    PrepareVisitor(observer, race);
    Require(!observer.canSeeOrDetect(harness) && !observer.canSeeOrDetect(wagon),
        "A nearby outsider could see another player's personal expedition");
    Board(observer,*wagon);
    TickCaravan(rider,500);
    Require(!observer.GetVehicle() && rider.GetVehicleBase() == wagon, "An outsider displaced the original rider");
    rider.KilledMonsterCredit(PlaguelandsCaravan::Credit, harness->GetGUID(), Summon);
    Require(!rider.GetQuestObjectiveData(Ride, PlaguelandsCaravan::Credit), "A real but unarrived caravan awarded its objective");

    if (race == RACE_ORC)
    {
        TickCaravan(rider,16000);
        sScriptMgr->OnPlayerBeforeLogout(&rider);
        TickCaravan(rider,1000);
        Require(!rider.GetVehicle() && rider.GetSummonList(Harness)->empty() && !rider.GetQuestObjectiveData(Ride,PlaguelandsCaravan::Credit),
            "Logout did not dismount and clear the incomplete attempt");
        Move(rider, eastwall->GetPosition());
        // The socketless return jumps back to Eastwall immediately. Let the
        // native vehicle exit and movement state finish before the next click.
        for (uint8 tick = 0; tick < 60 && !CanBoard(rider,*eastwall); ++tick)
            TickCaravan(rider,100);
        Require(CanBoard(rider,*eastwall), "Eastwall never reopened boarding after the interrupted ride");
        Board(rider,*eastwall);
        TickCaravan(rider,4700);
        Require(rider.GetVehicleCreatureBase(), "An interrupted rider could not get back on the real wagon");
    }
    TickCaravan(rider,101000);
    auto remaining = PersonalActor(rider,Harness);
    std::cout << "Northpass arrival status=" << unsigned(rider.GetQuestStatus(Ride)) << " credit="
        << rider.GetQuestObjectiveData(Ride,PlaguelandsCaravan::Credit) << " mounted=" << bool(rider.GetVehicle())
        << " active=" << bool(remaining) << " riderDist=" << rider.GetExactDist(&Exit)
        << " routeDist=" << (remaining ? remaining->GetExactDist(&Arrival) : -1.0f) << '\n';
    Require(!rider.GetVehicle() && !PersonalActor(rider,Harness) && rider.GetQuestStatus(Ride) == QUEST_STATUS_COMPLETE &&
        rider.GetExactDist(&Exit) < 3.0f, "The native ride failed to arrive once and dismount at Northpass safely");
    Move(rider,northpass->GetPosition());
    Reward(rider,*northpass,Ride);
    Require(rider.GetQuestRewardStatus(Ride), "Northpass Tarenar did not receive the completed ride");
    Accept(rider,*northpass,Interrogation);
    Require(rider.GetQuestStatus(Interrogation) == QUEST_STATUS_INCOMPLETE, "The real arrival did not unlock Beat it Out of Them");
    std::cout << "PASS Eastwall combat, book, actual personal caravan and Northpass handoff, race=" << unsigned(race) << '\n';
}

void CheckCaravan()
{
    HashMapHolder<Creature>::SetSize(25190080);
    HashMapHolder<GameObject>::SetSize(100000);
    HashMapHolder<Pet>::SetSize(1000);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
    LoadCaravan();
    CheckJourney(RACE_HUMAN);
    CheckJourney(RACE_ORC);
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckCaravan);
}

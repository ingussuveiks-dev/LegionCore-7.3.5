#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GameTime.h"
#include "SmartScriptMgr.h"
#include "Vehicle.h"
#include "VehiclePackets.h"
#include <fstream>

void AddSC_zone_vashjir();

namespace
{
constexpr uint32 Wake = 25887;
constexpr uint32 Breathstone = 56169;
constexpr uint32 BreathstoneCast = 77671;
constexpr uint32 Orb = 56576;
constexpr uint32 Dominate = 78287;
constexpr uint32 DominatedShark = 42013;
constexpr uint32 HighWater = 25884;

struct ClutchPet : LootPet
{
    ClutchPet(LootPlayer& owner, Map& map) : LootPet(owner, map)
    {
        m_ControlledByPlayer = true;
        SetLevel(owner.getLevel());
        setFaction(owner.getFaction());
    }
};

void ApplyFixtureMigration(char const* migration, int repetitions = 2)
{
    Require(migration, "The Clutch fixture migration is missing");
    for (int pass = 0; pass < repetitions; ++pass)
    {
        std::ifstream contents(migration);
        Require(bool(contents), "The Clutch fixture migration could not be opened");
        for (std::string statement; std::getline(contents, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
}

void LoadClutch(bool repaired)
{
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(25824,25884,25885,25887,25888,26007,26008,26040,27708)");
    LoadBarrensQuests(query.c_str(), 9);
    for (uint32 id : {Wake, 25888u, 26008u})
    {
        auto* quest = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(id));
        auto addon = WorldDatabase.PQuery("SELECT ProvidedItemCount FROM quest_template_addon WHERE ID=%u", id);
        Require(addon && addon->Fetch()[0].GetUInt32() == 1, "A Clutch quest lacks its native provided item count");
        quest->SourceItemIdCount = 1;
        auto inverse = WorldDatabase.PQuery("SELECT ID FROM quest_template_addon WHERE NextQuestID=%u", id);
        if (inverse)
            do
            {
                int32 const prior = inverse->Fetch()[0].GetInt32();
                if (std::find(quest->prevQuests.begin(), quest->prevQuests.end(), prior) == quest->prevQuests.end())
                    quest->prevQuests.push_back(prior);
            } while (inverse->NextRow());
    }

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE "
        "id IN(41324,41340,41341,41344,41347,41863,41885) OR guid IN(161369,163802) OR "
        "(id IN(41477,41481,41548,41549,41955,41996) AND map=0 AND areaId=5059)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template "
        "WHERE entry IN(41324,41340,41341,41344,41347,41477,41481,41533,41548,41549,41863,41885,41955,41996,41997,41998,42013)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(25884,25885,25887,25888,26008,26040,27708)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(25884,25885,25887,25888,26008,26040,27708)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts "
        "WHERE source_type=0 AND entryorguid IN(41548,41955,41996,41998,42013)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(77671,78287,78288,78290,78296,78301,78302,78303)) "
        "OR (SourceTypeOrReferenceId=19 AND SourceEntry IN(25884,25885,25887,25888,26008,26040,27708))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names "
        "WHERE spell_id IN(78287,78296,78297)");
    if (std::getenv("LEGION_CLUTCH_OFFERS"))
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template "
            "WHERE Entry IN(41477,41481,41549)");
    char const* offerMigration = std::getenv("LEGION_CLUTCH_OFFER_MIGRATION");
    if (repaired || offerMigration)
    {
        for (char const* table : {"creature_template", "smart_scripts", "conditions", "spell_script_names"})
        {
            auto result = WorldDatabase.Query(("SHOW CREATE TABLE " + std::string(table)).c_str());
            Require(result && result->Fetch()[1].GetString().find("CREATE TEMPORARY TABLE") == 0,
                "The Clutch shark test must update connection-local fixture tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,"
            "ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
        if (repaired)
            ApplyFixtureMigration(std::getenv("LEGION_CLUTCH_SHARK_MIGRATION"));
        if (offerMigration)
            ApplyFixtureMigration(offerMigration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 250000);
    sObjectMgr->LoadCreatures();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (std::getenv("LEGION_CLUTCH_OFFERS"))
    {
        LootIdSet loaded;
        LootTemplates_Creature.LoadAndCollectLootIds(loaded);
        Require(loaded.count(41477) && loaded.count(41481) && loaded.count(41549), "The Clutch combat fixture omitted native loot");
    }
    if (repaired)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_zone_vashjir();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "A native Clutch actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor, "A native Clutch actor did not publish");
    return *actor;
}

Creature& FirstPlacedClutchActor(Map& map, uint32 entry)
{
    auto placement = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND id=%u ORDER BY guid LIMIT 1", entry);
    Require(bool(placement), "The original Clutch questgiver is missing");
    return Actor(map, entry, placement->Fetch()[0].GetUInt64());
}

void CheckLegacyHighWater(Map& map, LootPlayer& player)
{
    // The old database admitted this quest while Wake was unrewarded.
    player.RemoveRewardedQuest(Wake);
    Require(player.IsActiveQuest(HighWater) && !player.GetQuestRewardStatus(Wake), "A legacy active log is required");
    ClutchPet pet(player, map);
    uint32 count = 0;
    for (uint32 entry : {41481u, 41477u, 41549u})
    {
        auto placements = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND areaId=5059 AND id=%u ORDER BY guid LIMIT 4", entry);
        Require(placements && placements->GetRowCount() == 4, "Four original placements of each Clutch combat target are required");
        do
        {
            auto& target = Actor(map, entry, placements->Fetch()[0].GetUInt64());
            Move(player, target.GetPosition());
            map.CreatureRelocation(&pet, target.GetPositionX(), target.GetPositionY(), target.GetPositionZ(), target.GetOrientation());
            map.MoveAllCreaturesInMoveList();
            Unit& killer = count % 2 ? static_cast<Unit&>(pet) : player;
            killer.DealDamage(&target, uint32(std::ceil(double(target.GetHealth(&killer)) * target.GetHealthMultiplierForTarget(&killer))) + 1);
            player.Unit::Update(200);
            ++count;
            std::cout << "KILL " << entry << ' ' << count << ' ' << target.IsAlive() << ' '
                << player.GetQuestObjectiveData(HighWater, 41481) << '\n';
            Require(!target.IsAlive() && player.GetQuestObjectiveData(HighWater, 41481) == count,
                "A real player or pet kill did not credit the original Guardian, Pearlbinder or Overseer once");
        } while (placements->NextRow());
    }
    Require(player.GetQuestStatus(HighWater) == QUEST_STATUS_COMPLETE, "The mixed native kill route did not complete High Water");
    Reward(player, player, HighWater);
    Require(player.GetQuestRewardStatus(HighWater) && player.IsActiveQuest(27708),
        "The existing High Water quest did not reward remotely and auto-accept The Warden's Time");
    std::cout << "PASS legacy High Water accepts player and pet kills from all three original targets, rewards remotely and opens The Warden's Time\n";
}

void CheckFollowupOffers(Map& map, bool horde)
{
    auto& erunak = Actor(map, 41341, 161402);
    auto& moanah = Actor(map, 41347, 161126);
    auto& rendel = FirstPlacedClutchActor(map, 41344);
    auto& gatherer = FirstPlacedClutchActor(map, horde ? 41863 : 41324);
    LootPlayer player(KeepSession(map, "Vashj'ir follow-up admission"), map, horde ? 6601976 : 6601975, erunak.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    player.SetClientControl(&player, true);
    player.SetRewardedQuest(horde ? 26007 : 25824);
    Accept(player, erunak, Wake);
    Require(player.IsActiveQuest(Wake), "The Debriefing path did not open Wake");

    uint32 const rescue = horde ? 26008 : 25888;
    uint32 const sprouts = horde ? 26040 : 25885;
    bool const fixed = std::getenv("LEGION_CLUTCH_OFFER_MIGRATION") != nullptr;
    std::array<std::pair<Creature*, uint32>, 3> const offers{{{&moanah, rescue}, {&gatherer, sprouts}, {&rendel, HighWater}}};
    auto acceptOffers = [&]()
    {
        for (auto const& [giver, quest] : offers)
        {
            Move(player, giver->GetPosition());
            Accept(player, *giver, quest);
        }
    };
    acceptOffers();
    if (!fixed)
    {
        for (auto const& [giver, quest] : offers)
            Require(player.IsActiveQuest(quest), "An original follow-up was already correctly blocked before Wake");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL all three " << (horde ? "Horde" : "Alliance") << " follow-ups started before Wake was rewarded\n";
        return;
    }
    for (auto const& [giver, quest] : offers)
        Require(!player.IsActiveQuest(quest), "A follow-up was offered before Wake was complete");
    player.CompleteQuest(Wake);
    Require(player.GetQuestStatus(Wake) == QUEST_STATUS_COMPLETE && !player.GetQuestRewardStatus(Wake),
        "The fixture needs an unrewarded completion for the admission boundary");
    acceptOffers();
    for (auto const& [giver, quest] : offers)
        Require(!player.IsActiveQuest(quest), "A follow-up was offered at completion without the Wake reward");

    // The full Wake probe exercises real rider kills and Erunak's reward in a separate run.
    player.SetQuestSlot(player.FindQuestSlot(Wake), 0);
    player.RemoveActiveQuest(Wake);
    player.SetRewardedQuest(Wake);
    acceptOffers();
    for (auto const& [giver, quest] : offers)
        Require(player.IsActiveQuest(quest), "A legitimate follow-up failed to open after the Wake reward");
    Move(player, moanah.GetPosition());
    uint32 const oppositeRescue = horde ? 25888 : 26008;
    Accept(player, moanah, oppositeRescue);
    Require(!player.IsActiveQuest(oppositeRescue), "The opposite faction's rescue became available");
    if (!horde)
        CheckLegacyHighWater(map, player);
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS " << (horde ? "Horde" : "Alliance") << " three follow-up offers require the rewarded Wake and retain faction admission\n";
}

void UseQuestItem(LootPlayer& player, uint32 itemId, uint32 spell, WorldObject& target)
{
    auto* item = player.GetItemByEntry(itemId);
    Require(item, "The native questgiver did not place the action item in the bags");
    auto const cooldown = player.GetSpellCooldownDelay(spell);
    if (cooldown > 0)
    {
        Require(cooldown < 26.0, "An unexpected Clutch item cooldown prevented the test");
        std::this_thread::sleep_for(std::chrono::milliseconds(uint32(1000 * cooldown) + 10));
        GameTime::UpdateGameTimers();
    }
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.itemGUID = item->GetGUID();
    use.Cast.SpellID = spell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, spell, target.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = target.GetGUID();
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spell));
    player.GetSession()->HandleUseItemOpcode(use);
}

void CastSharkAction(LootPlayer& player, Creature& shark, uint32 spell)
{
    Require(player.GetUnitBeingMoved() == &shark && shark.HasSpell(spell), "The controlling player lacks the native shark action");
    WorldPackets::Spells::CastSpell use{WorldPacket(CMSG_CAST_SPELL)};
    use.Cast.SpellID = spell;
    use.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(0, spell, shark.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    player.GetSession()->HandleCastSpellOpcode(use);
    for (uint32 elapsed = 0; elapsed < 500; elapsed += 100)
    {
        shark.Update(100);
        player.Unit::Update(100);
    }
}

void CheckBreathstone(Map& map, Creature& moanah, bool horde)
{
    uint32 const quest = horde ? 26008 : 25888;
    uint32 const prisonerEntry = horde ? 41955 : 41548;
    LootPlayer player(KeepSession(map, "Vashj'ir prisoner rescue"), map, horde ? 6601971 : 6601970, moanah.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    player.SetClientControl(&player, true);
    Accept(player, moanah, quest);
    if (player.IsActiveQuest(quest))
        std::cout << "ADMISSION " << quest << " is available before the Wake reward\n";
    else
    {
        player.SetRewardedQuest(Wake);
        Accept(player, moanah, quest);
    }
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Breathstone),
        "Moanah did not offer the native faction rescue and its Breathstone");

    auto placements = WorldDatabase.PQuery("SELECT guid FROM creature WHERE map=0 AND areaId=5059 AND id=%u ORDER BY guid LIMIT 10", prisonerEntry);
    Require(placements && placements->GetRowCount() == 10, "The original faction prisoners are missing");
    uint32 count = 0;
    do
    {
        Creature& prisoner = Actor(map, prisonerEntry, placements->Fetch()[0].GetUInt64());
        Position approach = prisoner.GetPosition();
        approach.RelocateOffset(Position(1.f, 0.f, 1.f));
        Move(player, approach);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        player.UpdateZone(zone, area);
        UseQuestItem(player, Breathstone, BreathstoneCast, prisoner);
        for (uint32 elapsed = 0; elapsed < 5000; elapsed += 100)
            player.Unit::Update(100);
        std::cout << "RELEASE " << quest << ' ' << ++count << ' ' << player.GetQuestObjectiveData(quest, 41533) << '\n';
        if (player.GetQuestObjectiveData(quest, 41533) != count)
            std::cout << "BREATHSTONE DIAGNOSTIC " << prisoner.GetDBTableGUIDLow() << ' '
                << unsigned(player.CastSpell(&prisoner, BreathstoneCast, false, player.GetItemByEntry(Breathstone))) << '\n';
        Require(player.GetQuestObjectiveData(quest, 41533) == count, "The real Breathstone did not credit the original prisoner");
        if (count == 1)
        {
            UseQuestItem(player, Breathstone, BreathstoneCast, prisoner);
            for (uint32 elapsed = 0; elapsed < 5000; elapsed += 100)
                player.Unit::Update(100);
            Require(player.GetQuestObjectiveData(quest, 41533) == 1, "The same prisoner produced repeat rescue credit");
        }
    } while (placements->NextRow());
    Require(player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The ten actual rescues did not complete the faction quest");
    Move(player, moanah.GetPosition());
    Reward(player, moanah, quest);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(Breathstone), "Moanah did not issue the rescue reward and reclaim the Breathstone");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS " << quest << " ten distinct native prisoner releases and Moanah reward\n";
}

void CheckShark(Map& map, bool repaired, bool horde)
{
    auto& erunak = Actor(map, 41341, 161402);
    LootPlayer player(KeepSession(map, "Vashj'ir shark domination"), map, 6601972, erunak.GetPosition());
    PrepareVisitor(player, horde ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(80);
    player.SetClientControl(&player, true);
    Accept(player, erunak, Wake);
    Require(!player.IsActiveQuest(Wake), "Erunak opened Wake without Debriefing");
    player.SetRewardedQuest(horde ? 26007 : 25824);
    Accept(player, erunak, Wake);
    Require(player.GetQuestStatus(Wake) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Orb), "Erunak did not issue the native Orb");

    auto board = [&player](Creature& wild, uint32 duration)
    {
        Move(player, wild.GetPosition());
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        player.UpdateZone(zone, area);
        UseQuestItem(player, Orb, Dominate, wild);
        for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
        {
            player.Unit::Update(100);
            wild.Unit::Update(100);
            if (auto* summon = Owned(player, DominatedShark))
                summon->Update(100);
        }
    };
    auto& wild = horde ? Actor(map, 41997, 161369) : Actor(map, 41998, 163802);
    if (repaired && horde)
    {
        board(wild, 100);
        Require(wild.HasAura(Dominate, player.GetGUID()) && !player.GetVehicle(), "The Orb did not start a pending native periodic cast");
        Move(player, erunak.GetPosition());
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(Wake);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        Require(!player.HasItemCount(Orb) && !player.IsActiveQuest(Wake), "Abandoning Wake did not withdraw its Orb");
        Accept(player, erunak, Wake);
        Move(player, wild.GetPosition());
        for (uint32 elapsed = 0; elapsed < 7000; elapsed += 100)
            wild.Unit::Update(100);
        Require(player.IsActiveQuest(Wake) && !Owned(player, DominatedShark), "An abandoned Orb cast boarded the next quest attempt");
        std::cout << "PASS cancelled Orb application could not start a later quest attempt\n";
    }

    board(wild, 7000);
    if (!repaired)
    {
        auto* summoned = Owned(player, DominatedShark);
        auto const* properties = sSummonPropertiesStore.LookupEntry(2999);
        std::cout << "DOMINATE " << wild.GetEntry() << " aura " << wild.HasAura(Dominate, player.GetGUID()) << " owned " << bool(summoned)
            << " vehicle kit " << bool(summoned && summoned->GetVehicleKit()) << " boarded " << bool(player.GetVehicle())
            << " properties " << (properties ? properties->Control : -1) << ' ' << (properties ? properties->Title : -1) << '\n';
        Require(summoned && !summoned->GetVehicleKit() && !player.GetVehicle(), "The original cast already controls a shark or never summoned it");
        player.GetSession()->SetPlayer(nullptr);
        std::cout << "EXPECTED COUNTERFACTUAL the native Orb could not put a qualified player in control of the shark\n";
        return;
    }

    auto* ride = Owned(player, DominatedShark);
    Require(ride && ride->GetVehicleKit() && ride->GetVehicleKit()->GetPassenger(0) == &player &&
        player.GetVehicleBase() == ride && player.GetUnitBeingMoved() == ride && ride->HasQuestObjectScope(),
        "The Orb did not board the controlling seat in a real scoped native shark summon");
    if (horde)
    {
        ObjectGuid const abandonedRide = ride->GetGUID();
        WorldPackets::Vehicle::RequestVehicleExit leave{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
        player.GetSession()->HandleRequestVehicleExit(leave);
        ride->Update(300);
        map.RemoveAllObjectsInRemoveList();
        Require(!player.GetVehicle() && !map.GetCreature(abandonedRide) && !player.GetQuestObjectiveData(Wake, DominatedShark),
            "Manual dismount retained a vehicle or advanced an unfinished quest");
        board(wild, 7000);
        ride = Owned(player, DominatedShark);
        Require(ride && ride->GetGUID() != abandonedRide && player.GetVehicleBase() == ride,
            "The same quest could not board a new shark after manual dismount");
        std::cout << "PASS manual dismount and another native Orb use\n";
    }
    CastSharkAction(player, *ride, 78297);
    Require(!ride->HasAura(78308) && player.GetVehicleBase() == ride && !player.GetQuestObjectiveData(Wake, DominatedShark),
        "Return to Safety activated before the first genuine guardian defeat");
    auto guardians = WorldDatabase.Query("SELECT guid FROM creature WHERE map=0 AND areaId=5059 AND id=41996 ORDER BY guid LIMIT 12");
    Require(guardians && guardians->GetRowCount() == 12, "The twelve original guardian placements are missing");
    Group group;
    LootPlayer member(KeepSession(map, "Vashj'ir shark group member"), map, 6601973, erunak.GetPosition());
    LootPlayer outsider(KeepSession(map, "Vashj'ir shark bystander"), map, 6601974, erunak.GetPosition());
    if (!horde)
    {
        for (LootPlayer* companion : {&member, &outsider})
        {
            PrepareVisitor(*companion, RACE_HUMAN);
            companion->SetLevel(80);
            companion->SetRewardedQuest(25824);
            Accept(*companion, erunak, Wake);
            Require(companion->IsActiveQuest(Wake), "A companion without an accepted quest cannot test group eligibility");
        }
        group.*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(Wake, 0);
        for (LootPlayer* grouped : {&player, &member})
        {
            Group::MemberSlot slot;
            slot.Guid = grouped->GetGUID();
            slot.Class = grouped->getClass();
            const_cast<Group::MemberSlotList&>(group.GetMemberSlots()).push_back(slot);
            grouped->SetGroup(&group, 0);
        }
        sGroupMgr->AddGroup(&group);
        Require(!ride->IsInPersonnalVisibilityList(member.GetGUID()) && !ride->IsInPersonnalVisibilityList(outsider.GetGUID()),
            "The controlled shark leaked into another player's personal visibility");
    }

    uint32 count = 0;
    do
    {
        auto& naga = Actor(map, 41996, guardians->Fetch()[0].GetUInt64());
        map.CreatureRelocation(ride, naga.GetPositionX() + 2.0f, naga.GetPositionY(), naga.GetPositionZ(), naga.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        Require(ride->GetExactDist(&naga) < 3.0f, "The native movement queue did not place the shark beside its target");
        if (!horde && count == 0)
        {
            Move(member, ride->GetPosition());
            Move(outsider, ride->GetPosition());
        }
        else if (!horde && count == 1)
        {
            Move(member, erunak.GetPosition());
            Move(outsider, erunak.GetPosition());
        }
        CastSharkAction(player, *ride, 78296);
        bool const died = !naga.IsAlive();
        auto const credit = player.GetQuestObjectiveData(Wake, DominatedShark);
        std::cout << "EAT " << ++count << " naga=" << naga.GetDBTableGUIDLow() << " alive=" << !died << " credit=" << credit
            << " sharkArea=" << ride->GetAreaId() << " distance=" << ride->GetExactDist(&naga) << " los=" << ride->IsWithinLOSInMap(&naga) << '\n';
        Require(died && credit == count,
            "Eat Naga did not defeat the original guardian and credit the real rider once");
    } while (guardians->NextRow());
    if (!horde)
    {
        Require(member.GetQuestObjectiveData(Wake, DominatedShark) == 1 && !outsider.GetQuestObjectiveData(Wake, DominatedShark),
            "Native passenger credit did not select the nearby eligible group member only");
        player.SetGroup(nullptr);
        member.SetGroup(nullptr);
        sGroupMgr->RemoveGroup(&group);
        std::cout << "PASS native nearby eligible group credit and private shark visibility\n";
    }
    member.GetSession()->SetPlayer(nullptr);
    outsider.GetSession()->SetPlayer(nullptr);
    Require(player.GetQuestStatus(Wake) == QUEST_STATUS_COMPLETE && player.GetVehicleBase() == ride,
        "Twelve shark actions did not complete the quest while leaving the player on the vehicle");

    Require(ride->HasAura(78308), "The completed objective did not activate the native Return to Safety aura");
    CastSharkAction(player, *ride, 78297);
    for (uint32 elapsed = 0; player.GetVehicleBase() == ride && elapsed < 22000; elapsed += 100)
    {
        ride->Update(100);
        player.Unit::Update(100);
        map.MoveAllCreaturesInMoveList();
        if (elapsed % 2000 == 0)
            std::cout << "POINT " << elapsed << ' ' << ride->GetPositionX() << ' ' << ride->GetPositionY() << ' '
                << ride->GetPositionZ() << ' ' << unsigned(ride->GetMotionMaster()->GetCurrentMovementGeneratorType()) << ' '
                << ride->GetAreaId() << ' ' << player.GetExactDist(&erunak) << '\n';
    }
    std::cout << "POINT finish " << ride->GetPositionX() << ' ' << ride->GetPositionY() << ' ' << ride->GetPositionZ() << " rider "
        << player.GetPositionX() << ' ' << player.GetPositionY() << ' ' << player.GetPositionZ() << " vehicle=" << bool(player.GetVehicle()) << '\n';
    for (uint32 elapsed = 0; elapsed < 1500; elapsed += 100)
        player.Unit::Update(100);
    Require(!player.GetVehicle() && player.GetExactDist(-5146.0f, 3342.0f, -87.5f) <= 3.f &&
        player.GetUnitBeingMoved() == &player && map.IsInWater(player.GetPositionX(), player.GetPositionY(), player.GetPositionZ()),
        "Return to Safety did not release control and dismount in the water outside Deepmist Grotto");
    Move(player, erunak.GetPosition());
    Reward(player, erunak, Wake);
    Require(player.GetQuestRewardStatus(Wake) && !player.HasItemCount(Orb), "Erunak did not reward the quest and reclaim the Orb");
    player.GetSession()->SetPlayer(nullptr);
    std::cout << "PASS " << (horde ? "Horde" : "Alliance") << " native Orb, controlled shark, twelve actual guardian deaths, return and Erunak reward\n";
}

void CheckClutch()
{
    bool const repaired = std::getenv("LEGION_CLUTCH_SHARK_MIGRATION") != nullptr;
    LoadClutch(repaired);
    Map map(0, 0, 0, DIFFICULTY_NONE);
    if (std::getenv("LEGION_CLUTCH_SHARK"))
        CheckShark(map, repaired, std::getenv("LEGION_CLUTCH_SHARK_HORDE") != nullptr);
    else if (std::getenv("LEGION_CLUTCH_OFFERS"))
    {
        CheckFollowupOffers(map, false);
        CheckFollowupOffers(map, true);
    }
    else
    {
        auto& moanah = Actor(map, 41347, 161126);
        CheckBreathstone(map, moanah, false);
        CheckBreathstone(map, moanah, true);
    }
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckClutch, false); }

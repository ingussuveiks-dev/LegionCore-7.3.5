#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartScriptMgr.h"
#include "SpellPackets.h"
#include "Vehicle.h"

void AddSC_darkshore();
void AddSC_ashenvale();
void AddSC_quest_spell_scripts();

namespace
{
struct QuestActor : Creature
{
    QuestActor(Map& map, uint32 spawn) : Creature(false)
    {
        CreatureData const* data = sObjectMgr->GetCreatureData(spawn);
        Require(data && data->mapid == map.GetId(), "Missing a native quest actor position");
        map.LoadGrid(data->posX, data->posY);
        Require(LoadCreatureFromDB(spawn, &map, true), "Could not load the native quest actor");
    }

    ~QuestActor()
    {
        if (IsInWorld())
        {
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

void LoadQuestFixtures(bool repaired)
{
    auto rows = WorldDatabase.Query(
#include "NativeEarlyQuestRepairs.inc"
    );
    Require(rows && rows->GetRowCount() == 11, "Missing a quest template");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    do
    {
        auto* quest = new Quest(rows->Fetch());
        quests[quest->GetQuestId()] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->GetQuestId(), quest);
    } while (rows->NextRow());
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(13545,11117,11431,1783,1786,14046,13646,13899) ORDER BY QuestID,StorageIndex");
    Require(bool(objectives), "Missing quest objectives");
    do
    {
        Field* fields = objectives->Fetch();
        Quest* quest = quests[fields[1].GetUInt32()];
        quest->LoadQuestObjective(fields);
        quest->SetSpecialFlag(fields[2].GetUInt8() == QUEST_OBJECTIVE_MONSTER ?
            QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST : QUEST_SPECIAL_FLAGS_DELIVER);
    } while (objectives->NextRow());
    for (uint32 id : {1783u,1786u,14046u})
        quests[id]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature "
        "WHERE guid IN(121623,121595,200755,200787,101712,82629,87371,111878,146731858,122587)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(33000,33043,33044,23487,6172,6177,3467,33445,34423,-146731858)) "
        "OR (source_type=9 AND entryorguid IN(617200,617700))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId IN(13,17) AND SourceEntry IN(8593,62092,41621)) "
        "OR (SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(10339,10567))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuId IN(10339,10567)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuId IN(10339,10567)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextId FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(33043,33044,6172,6177,3467,34423)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(8593,62092,41621,66176)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=33451");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    for (uint32 spawn : {121623u,121595u,200755u,200787u,101712u,82629u,87371u,111878u,146731858u,122587u})
        if (auto* data = sObjectMgr->GetCreatureData(spawn))
            sObjectMgr->RemoveCreatureFromGrid(spawn, data);
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (repaired)
    {
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_darkshore();
        AddSC_ashenvale();
        AddSC_quest_spell_scripts();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

struct QuestPlayer : LootPlayer
{
    QuestPlayer(Map& map, uint32 guid, WorldObject& actor, uint8 race = RACE_NIGHTELF)
        : LootPlayer(new WorldSession(0, "Early quest native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}),
            map, guid, actor.GetNearPosition(1.5f, 0.0f))
    {
        SetLevel(23);
        SetRace(race);
        setFactionForRace(race);
        InitDisplayIds();
        UpdateZone(GetZoneId(), GetAreaId());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            SetFloatValue(field, 1.0f);
    }

    void AcceptQuest(uint32 id) { AddQuestAndCheckCompletion(sQuestDataStore->GetQuestTemplate(id), nullptr); }
    bool CanTurnIn(uint32 id) { return CanRewardQuest(sQuestDataStore->GetQuestTemplate(id), false); }
};

struct QuestParty : Group
{
    explicit QuestParty(uint32 id)
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(id, 0);
        sGroupMgr->AddGroup(this);
    }

    ~QuestParty() { sGroupMgr->RemoveGroup(this); }

    void Join(Player& player)
    {
        MemberSlot slot;
        slot.Guid = player.GetGUID();
        slot.Class = player.getClass();
        const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
        player.SetGroup(this, 0);
    }
};

void CastQuestItem(QuestPlayer& player, uint32 itemId, uint32 spell, Creature& target)
{
    Item* item = player.GetItemByEntry(itemId);
    Require(item && item->IsInWorld() && player.CanUseItem(item) == EQUIP_ERR_OK, "Missing the real usable quest item");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.itemGUID = item->GetGUID();
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.Cast.SpellID = spell;
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = target.GetGUID();
    player.SetOrientation(player.GetAngle(&target));
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 1800);
}

bool ChooseGossip(QuestPlayer& player, Creature& npc, uint32 menu, uint32 option)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = npc.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    bool const shown = player.PlayerTalkClass->GetGossipMenu().GetItem(option) &&
        player.PlayerTalkClass->GetGossipMenu().GetMenuId() == menu;
    WorldPackets::NPC::GossipSelectOption selection{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    selection.GossipUnit = npc.GetGUID();
    selection.GossipID = menu;
    selection.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(selection);
    return shown;
}

void VerifyBlackwood(bool repaired)
{
    Map map(1, 500, 0, DIFFICULTY_NONE);
    QuestActor host(map, 121623), neighbor(map, 121595);
    Position const closeToHost = host.GetNearPosition(1.0f, 0.0f);
    map.CreatureRelocation(&neighbor, closeToHost.GetPositionX(), closeToHost.GetPositionY(), closeToHost.GetPositionZ(), closeToHost.GetOrientation());
    map.MoveAllCreaturesInMoveList();
    QuestParty party(13545);
    QuestPlayer owner(map, 1354501, host), outsider(map, 1354502, host), member(map, 1354503, host);
    owner.AcceptQuest(13545);
    member.AcceptQuest(13545);
    outsider.AcceptQuest(13545);
    party.Join(owner);
    party.Join(member);
    CastQuestItem(owner, 44889, 62092, host);
    std::list<Creature*> spirits;
    owner.GetCreatureListWithEntryInGrid(spirits, 33000, 20.0f);
    unsigned const expected = repaired ? 1 : 2;
    Require(spirits.size() == expected, ("The authentic herb cast produced " + std::to_string(spirits.size()) + " spirits").c_str());
    Creature* spirit = spirits.front();
    if (repaired)
    {
        outsider.DealDamage(spirit, 1000000);
        Require(spirit->IsAlive(), "An unrelated player could damage the personal spirit");
        LootPet pet(member, map);
        pet.SetOwnerGUID(ObjectGuid::Empty);
        member.SetMinion(&pet, true);
        pet.SetOwnerGUID(member.GetGUID());
        Require(pet.IsControlledByPlayer() && pet.GetCharmerOrOwnerPlayerOrPlayerItself() == &member &&
            spirit->IsInPersonnalVisibilityList(member.GetGUID()), "Pet control or real group visibility was not established");
        pet.DealDamage(spirit, 1000000);
        member.SetMinion(&pet, false);
        Tick(owner, 600);
        Tick(member, 600);
        Require(!spirit->IsAlive() && owner.GetQuestObjectiveData(13545, 33000) == 1 &&
            member.GetQuestObjectiveData(13545, 33000) == 1 && outsider.GetQuestObjectiveData(13545, 33000) == 0 &&
            host.getFaction() == 35 && neighbor.getFaction() != 35,
            "A pet's actual kill did not credit and cleanse only the bound host");
        std::cout << "PASS Blackwood one native item cast, pet kill, exact host and unrelated player\n";
    }
    else
        std::cout << "EXPECTED_BROKEN Blackwood one herb cast creates two spirits\n";
}

void VerifyWolpertinger(bool repaired, bool horde)
{
    Map map(horde ? 1 : 0, 500, 0, DIFFICULTY_NONE);
    QuestActor target(map, horde ? 200755 : 200787);
    uint32 const quest = horde ? 11431 : 11117;
    QuestPlayer player(map, 1111701 + horde, target, horde ? RACE_ORC : RACE_DWARF);
    player.AcceptQuest(quest);
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < player.GetInventoryEndSlot(); ++slot)
    {
        if (player.GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            continue;
        ItemPosCountVec destination;
        Require(player.CanStoreNewItem(INVENTORY_SLOT_BAG_0, slot, destination, 25, 1) == EQUIP_ERR_OK &&
            player.StoreNewItem(destination, 25, true), "Could not fill the backpack");
    }
    CastQuestItem(player, 32907, 41621, target);
    for (unsigned tick = 0; tick < 120 && !target.IsDespawn(); ++tick)
        target.Update(50);
    Require(!player.GetItemCount(32906) && target.IsDespawn() != repaired, "Full bag capture did not match expected consumption");
    if (repaired)
    {
        Require(!target.HasAura(41621, player.GetGUID()), "A rejected catch left the source netted");
        Item* filler = player.GetItemByEntry(25);
        player.DestroyItem(filler->GetBagSlot(), filler->GetSlot(), true);
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(41621);
        auto const ready = [&] { return !player.GetGlobalCooldownMgr().HasGlobalCooldown(spell) && !player.HasSpellCooldown(41621); };
        for (unsigned pulse = 0; pulse < 150 && !ready(); ++pulse)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            GameTime::UpdateGameTimers();
            Tick(player, 100);
        }
        Require(ready(), "The original Wolpertinger net cooldown did not finish");
        CastQuestItem(player, 32907, 41621, target);
        Require(player.GetItemCount(32906) == 1 && target.IsDespawn(), "Retry did not store the catch and consume its real source");
        std::cout << "PASS Wolpertinger full-bag recovery quest " << quest << '\n';
    }
    else
        std::cout << "EXPECTED_BROKEN Wolpertinger despawns on full bag quest " << quest << '\n';
}

void VerifyTome(bool repaired, bool dwarf)
{
    Map map(0, 500, 0, DIFFICULTY_NONE);
    QuestActor casualty(map, dwarf ? 82629 : 101712);
    uint32 const quest = dwarf ? 1783 : 1786;
    QuestPlayer first(map, 1783001, casualty, dwarf ? RACE_DWARF : RACE_HUMAN);
    QuestPlayer second(map, 1783002, casualty, dwarf ? RACE_DWARF : RACE_HUMAN);
    QuestPlayer visitor(map, 1783003, casualty);
    first.AcceptQuest(quest);
    second.AcceptQuest(quest);
    casualty.Unit::Update(100);
    Require(casualty.HasAura(29266), "Native feign death missing on load");
    visitor.CastSpell(&casualty, 8593, true);
    Require(casualty.HasAura(29266),
        "Unaccepted Symbol of Life resurrected an unrelated casualty");
    Require(first.CastSpell(&casualty, 8593, true) == SPELL_CAST_OK, "First native resurrection failed");
    for (unsigned tick = 0; tick < 1260; ++tick)
        casualty.Update(100);
    Require(first.CanTurnIn(quest) && casualty.HasAura(29266) == repaired, "The authored resurrection cycle did not match reset behavior");
    if (repaired)
    {
        Require(second.CastSpell(&casualty, 8593, true) == SPELL_CAST_OK && second.CanTurnIn(quest),
            "A second player could not perform the native resurrection");
        std::cout << "PASS Tome repeat resurrection quest " << quest << '\n';
    }
    else
        std::cout << "EXPECTED_BROKEN Tome actor did not return to feign death quest " << quest << '\n';
}

void VerifyBaron(bool repaired)
{
    if (!repaired)
        return;
    Map map(1, 500, 0, DIFFICULTY_NONE);
    QuestActor baron(map, 87371);
    QuestPlayer player(map, 1404601, baron, RACE_ORC);
    QuestPlayer visitor(map, 1404602, baron, RACE_ORC);
    player.AcceptQuest(14046);
    Require(!ChooseGossip(visitor, baron, 10567, 1) && visitor.GetQuestStatus(14046) == QUEST_STATUS_NONE,
        "An unrelated visitor could strike the deal");
    Require(ChooseGossip(player, baron, 10567, 1), "Native manacle choice is missing");
    Tick(player, 1000);
    Require(player.GetQuestObjectiveData(14046, 34769) == 1 && player.CanTurnIn(14046), "The real Baron selection did not complete the deal");
    std::cout << "PASS Baron native deal credit and Break Manacles\n";
}

void VerifyAvana(bool repaired)
{
    Map map(1, 500, 0, DIFFICULTY_NONE);
    QuestActor avana(map, 111878), staticSaber(map, 146731858);
    QuestPlayer player(map, 1364601, avana), visitor(map, 1364602, avana);
    Require(ChooseGossip(visitor, avana, 10339, 0) != repaired && !visitor.GetVehicle(), "Unscoped Avana offering did not match the fixture");
    if (!repaired)
    {
        Require(!staticSaber.GetVehicleKit(), "The old shared Nightsaber unexpectedly had a seat");
        std::cout << "EXPECTED_BROKEN Avana offers a shared Nightsaber without a vehicle to visitors\n";
        return;
    }
    player.AcceptQuest(13646);
    Require(ChooseGossip(player, avana, 10339, 0), "The actual Astranaar gossip is missing");
    Tick(player, 1000);
    Creature* saber = player.GetVehicleCreatureBase();
    Require(saber && saber != &staticSaber && saber->GetVehicleKit()->GetPassenger(0) == &player,
        "Avana did not admit the real passenger on a distinct Nightsaber");
    ObjectGuid guid = saber->GetGUID();
    for (unsigned tick = 0; tick < 1750 && player.GetVehicle(); ++tick)
    {
        Creature* actor = map.GetCreature(guid);
        Require(actor, "Private ride disappeared before dismount");
        actor->Update(100);
        map.MoveAllCreaturesInMoveList();
        Tick(player, 100);
    }
    Require(!player.GetVehicle() && player.GetExactDist(2803.39f, -297.907f, 107.687f) < 10.0f && player.CanTurnIn(13646),
        "The ride did not return control at the seventeenth waypoint");
    std::cout << "PASS Avana native gossip, private seat and full 17-waypoint arrival\n";
}

void VerifyWarlord(bool repaired)
{
    Map map(1, 500, 0, DIFFICULTY_NONE);
    QuestActor warlord(map, 122587);
    QuestParty party(13899);
    QuestPlayer owner(map, 1389901, warlord), outsider(map, 1389902, warlord), member(map, 1389903, warlord);
    owner.AcceptQuest(13899);
    outsider.AcceptQuest(13899);
    outsider.CompleteQuest(13899); // An old saved COMPLETE slot without a defeat.
    Require(outsider.CanTurnIn(13899) != repaired, "Legacy completion gate differs from the fixture");
    if (!repaired)
    {
        std::cout << "EXPECTED_BROKEN Wrathspine accepts an old defeat-free completion\n";
        return;
    }
    member.AcceptQuest(13899);
    party.Join(owner);
    party.Join(member);
    LootPet pet(owner, map);
    pet.DealDamage(&warlord, 1000000);
    Require(warlord.IsAlive() && warlord.getStandState() == UNIT_STAND_STATE_DEAD &&
        owner.GetQuestObjectiveData(13899, 34423) == 1 && owner.CanTurnIn(13899) &&
        member.GetQuestObjectiveData(13899, 34423) == 1 && member.CanTurnIn(13899) && !outsider.CanTurnIn(13899),
        "The pet's one-hit surrender did not gate the real quest reward");
    for (unsigned tick = 0; tick < 640; ++tick)
        warlord.Update(100);
    Require(warlord.getStandState() == UNIT_STAND_STATE_STAND && warlord.getFaction() != 35,
        "Wrathspine did not reset his appearance and faction");
    std::cout << "PASS Wrathspine pet one-hit, surrender pose, exact reward admission and reset\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int result = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto characters = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            characters.substr(characters.find_last_of(';') + 1) == "fixture_char", "Expected a disposable database");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        CharacterDatabase.SetConnectionInfo(characters, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{0,{}},{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{0,{}},{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<Pet>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const repaired = sObjectMgr->GetScriptId("spell_darkshore_blessed_herb_bundle") != 0;
        LoadQuestFixtures(repaired);
        auto run = [&](auto action)
        {
            try
            {
                action();
            }
            catch (std::exception const& error)
            {
                std::cerr << error.what() << '\n';
                result = 1;
            }
        };
        run([&] { VerifyBlackwood(repaired); });
        run([&] { VerifyWolpertinger(repaired, false); });
        run([&] { VerifyWolpertinger(repaired, true); });
        if (repaired)
        {
            run([&] { VerifyTome(repaired, false); });
            run([&] { VerifyTome(repaired, true); });
        }
        run([&] { VerifyBaron(repaired); });
        run([&] { VerifyAvana(repaired); });
        run([&] { VerifyWarlord(repaired); });
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return result;
}

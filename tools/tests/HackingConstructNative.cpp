#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GossipData.h"
#include "GossipDef.h"
#include "NPCPackets.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_azshara();

namespace
{
constexpr uint32 HackingQuest = 14430;
constexpr uint32 Construct = 36599;
constexpr uint32 Chaos = 68998;
constexpr uint32 Spawns[] = {99403, 99394, 99404, 99406, 99407};

struct Actor : Creature
{
    Actor() : Creature(false) { }
    ~Actor()
    {
        if (IsInWorld())
        {
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

struct Party : Group
{
    Party()
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(14430, 0);
        sGroupMgr->AddGroup(this);
    }

    ~Party() { sGroupMgr->RemoveGroup(this); }

    void Join(Player& player)
    {
        MemberSlot slot;
        slot.Guid = player.GetGUID();
        slot.Class = player.getClass();
        const_cast<MemberSlotList&>(GetMemberSlots()).push_back(slot);
        player.SetGroup(this, 0);
    }
};

Quest const* LoadConstruct()
{
    auto row = WorldDatabase.Query(
#include "NativeHackingConstruct.inc"
    );
    auto addon = WorldDatabase.Query("SELECT SpecialFlags FROM quest_template_addon WHERE ID=14430");
    Require(row && addon && (addon->Fetch()[0].GetUInt32() & QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT) &&
        !WorldDatabase.Query("SELECT ID FROM quest_objectives WHERE QuestID=14430"), "Native event-quest schema changed");
    auto* quest = new Quest(row->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[HackingQuest] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(HackingQuest, quest);

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(99403,99394,99404,99406,99407)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option AS SELECT * FROM legion_world.gossip_menu_option WHERE MenuId=36599");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu AS SELECT * FROM legion_world.gossip_menu WHERE MenuId=36599");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text AS SELECT * FROM legion_world.npc_text WHERE ID IN(SELECT TextId FROM gossip_menu)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=36599");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE source_type=0 AND entryorguid IN(36599,36592,36593)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=36599");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(36599,36592,36593)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCText();
    sCreatureTextMgr->LoadCreatureTexts();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    if (WorldDatabase.Query("SELECT 1 FROM conditions LIMIT 1"))
        sConditionMgr->LoadConditions();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto path = sSmartWaypointMgr->GetPath(Construct);
    Require(path && path->size() == 4, "The four native construct waypoints changed");
    return quest;
}

void CheckConstruct(Quest const* quest, bool migrated)
{
    Map map(1, 300, 0, DIFFICULTY_NONE);
    for (uint32 guid : Spawns)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        Require(spawn, "Missing a native construct/investigator spawn");
        sObjectMgr->RemoveCreatureFromGrid(guid, spawn);
    }
    for (uint32 guid : Spawns)
    {
        auto spawn = sObjectMgr->GetCreatureData(guid);
        map.LoadGrid(spawn->posX, spawn->posY);
    }
    Actor construct, first, firstOther, secondOther, second;
    Actor* actors[] = {&construct, &first, &firstOther, &secondOther, &second};
    for (std::size_t index = 0; index < std::size(Spawns); ++index)
        Require(actors[index]->LoadCreatureFromDB(Spawns[index], &map, true), "A native scene actor did not load");
    auto ai = CAST_AI(SmartAI, construct.AI());
    auto effect = sSpellMgr->GetSpellInfo(Chaos)->GetEffect(EFFECT_0);
    Require(ai && effect && effect->Effect == SPELL_EFFECT_DUMMY && effect->TargetA.GetTarget() == TARGET_DEST_CASTER &&
        effect->TargetB.GetTarget() == TARGET_UNIT_DEST_AREA_ENTRY, "Native Arcane Chaos targeting changed");
    std::cout << "Native Arcane Chaos radius " << effect->CalcRadius(&construct) << '\n';

    auto session = [] { return new WorldSession(0, "Construct native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = construct.GetNearPosition(2.0f, 0.0f);
    Position const distant{start.GetPositionX() - 150.0f, start.GetPositionY(), start.GetPositionZ(), 0.0f};
    Party party;
    LootPlayer owner(session(), map, 1443001, start), nearby(session(), map, 1443002, start),
        outsider(session(), map, 1443003, start), remote(session(), map, 1443004, distant);
    for (auto player : {&owner, &nearby, &outsider, &remote})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(16);
        player->InitDisplayIds();
        player->UpdateZone(player->GetZoneId(), player->GetAreaId());
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }

    auto hello = [&](Player& player)
    {
        WorldPackets::NPC::Hello packet{WorldPacket(CMSG_TALK_TO_GOSSIP)};
        packet.Unit = construct.GetGUID();
        player.GetSession()->HandleGossipHelloOpcode(packet);
        GossipMenu const& shown = player.PlayerTalkClass->GetGossipMenu();
        return shown.GetMenuId() == Construct && shown.GetItem(0);
    };
    auto select = [&](Player& player)
    {
        WorldPackets::NPC::GossipSelectOption packet{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
        packet.GossipUnit = construct.GetGUID();
        packet.GossipID = Construct;
        packet.GossipIndex = 0;
        player.GetSession()->HandleGossipSelectOption(packet);
    };
    auto pending = [](Player const& player) { return player.GetQuestStatus(HackingQuest) == QUEST_STATUS_INCOMPLETE; };
    auto move = [&](Player& player, Position const& pos)
    {
        map.PlayerRelocation(&player, pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());
    };
    auto tick = [&](uint32 elapsed)
    {
        for (uint32 time = 0; time < elapsed; time += 50)
        {
            construct.Update(50);
            map.MoveAllCreaturesInMoveList();
        }
    };
    auto follow = [&]
    {
        bool firstDeathBeforeFinish = false;
        for (uint32 time = 0; time < 40000 && construct.IsAlive(); time += 50)
        {
            auto pos = construct.GetNearPosition(2.0f, 0.0f);
            for (auto player : {&owner, &nearby, &outsider})
                move(*player, pos);
            tick(50);
            if (!first.IsAlive() && !firstOther.IsAlive() && second.IsAlive() && construct.IsAlive())
                firstDeathBeforeFinish = true;
        }
        return firstDeathBeforeFinish;
    };

    bool const unacceptedOption = hello(owner);
    select(owner);
    nearby.AddQuestAndCheckCompletion(quest, nullptr);
    outsider.AddQuestAndCheckCompletion(quest, nullptr);
    if (!migrated)
    {
        follow();
        Require(unacceptedOption && !construct.IsAlive(), "The old unaccepted route did not reproduce");
        if (pending(nearby) && pending(outsider))
        {
            // The earlier casts can prevent their link from running. Exercise
            // the exact archived credit row independently of those casts.
            std::cout << "Original route reached the end but did not dispatch its linked credit.\n";
            for (auto& row : sSmartScriptMgr->GetScript(Construct, SMART_SCRIPT_TYPE_CREATURE))
                if (row.event_id == 9 && row.GetActionType() == SMART_ACTION_CALL_AREAEXPLOREDOREVENTHAPPENS)
                    ai->GetScript()->ProcessAction(row);
        }
        Require(!pending(nearby) && !pending(outsider), "The old range action did not reproduce unrelated credit");
        throw std::runtime_error("COUNTERFACTUAL: an unaccepted player started the route and unrelated players got credit");
    }

    tick(3500);
    Require(!unacceptedOption && construct.IsAlive() && !ai->HasEscortState(SMART_ESCORT_ESCORTING) && pending(nearby) && pending(outsider),
        "A player without the quest could start the original route");
    Require(construct.CastSpell(&construct, Chaos, false) == SPELL_FAILED_NOT_READY && first.IsAlive() && second.IsAlive(),
        "Arcane Chaos was allowed outside its authored pause");

    owner.AddQuestAndCheckCompletion(quest, nullptr);
    Require(hello(owner), "The active quest does not show the construct option");
    select(owner);
    Require(!construct.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP), "The shared construct remained open during an active attempt");
    owner.SetQuestSlot(owner.FindQuestSlot(HackingQuest), 0);
    owner.RemoveActiveQuest(HackingQuest);
    owner.AddQuestAndCheckCompletion(quest, nullptr);
    tick(500);
    Require(!construct.IsAlive() && pending(owner) && pending(nearby) && pending(outsider), "A canceled acceptance kept the active route");
    construct.Respawn(false);
    tick(500);
    move(owner, start);
    move(outsider, start);

    party.Join(owner);
    party.Join(nearby);
    party.Join(remote);
    remote.AddQuestAndCheckCompletion(quest, nullptr);
    Require(hello(outsider) && hello(owner), "A fresh attempt after cancellation did not restore native gossip");
    select(owner);
    select(outsider);
    Require(pending(owner) && pending(nearby) && pending(outsider) && first.IsAlive() && second.IsAlive(),
        "Starting or replaying gossip completed the quest before the native scene");
    bool const firstVolley = follow();
    Require(!construct.IsAlive() && firstVolley && !second.IsAlive() && !secondOther.IsAlive(),
        "The actual route did not perform the two native attacks against both types and final death");
    Require(nearby.IsAtGroupRewardDistance(&construct) && !remote.IsAtGroupRewardDistance(&construct),
        "Nearby and distant fixtures did not straddle group reward distance");
    Require(owner.CanRewardQuest(quest, false) && nearby.CanRewardQuest(quest, false) && pending(outsider) && pending(remote),
        "Final credit did not stay with the accepted owner and eligible nearby party member");
    select(outsider);
    tick(100);
    Require(pending(outsider) && pending(remote), "Replaying the completed route awarded extra credit");

    construct.RemoveCorpse(false);
    construct.Respawn(false);
    tick(500);
    move(outsider, start);
    Require(hello(outsider), "The next eligible player could not open the construct after its native respawn");
    select(outsider);
    follow();
    Require(!construct.IsAlive() && outsider.CanRewardQuest(quest, false) && pending(remote),
        "The independent attempt could not complete the native event with the camp already cleared");
    std::cout << "PASS native gossip, cancellation/reaccept, both attacks, finish and party-only credit with distance and replay guards.\n";
    std::cout << "PASS independent retry through the native route with an already cleared camp.\n";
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
            characters.substr(characters.find_last_of(';') + 1) == "fixture_char", "Expected a disposable realm");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        LoginDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
        CharacterDatabase.SetConnectionInfo(characters, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        bool const migrated = sObjectMgr->GetScriptId("npc_hacking_arcane_construct") != 0;
        if (migrated)
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_azshara();
            sScriptMgr->SwapScriptContext(true);
        }
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        CheckConstruct(LoadConstruct(), migrated);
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

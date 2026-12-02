#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"

void AddSC_icecrown();
struct BattlescarGroupGuidTag { using Type = ObjectGuid Group::*; friend Type Access(BattlescarGroupGuidTag); };
template struct FixtureAccess<BattlescarGroupGuidTag, &Group::m_guid>;

namespace
{
constexpr uint32 IcecrownMap = 571;
constexpr uint32 QuestIskalder = 13137, Prerequisite = 13133;
constexpr uint32 SignalFire = 193024, Opening = 6477, Iskalder = 30924;
constexpr uint32 Vardmadra = 30945, Nightswood = 30955, MoveBunny = 30959;

void LoadBattlescar(bool original)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(13133,13137,13142,13143,13145,13146,13147,13160,13161,13162,13163,13164,13213,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(13133,13137,13142,13143,13145,13146,13147,13160,13161,13162,13163,13164,13213,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid=64495");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=571 AND guid IN(19173,26951)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE event_scripts AS SELECT * FROM legion_world.event_scripts WHERE id IN(20069,20108)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13137,13142)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(13137,13142)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(13137,13142,13164) OR SourceTypeOrReferenceId=13 AND SourceEntry IN(25715,25727,25745)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid IN(30924,30945,30955,30959,31016)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(30924,30945,30955,30959,31016)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID IN(13133,13143)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sScriptDataStore->LoadEventScripts();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    if (!original)
        AddSC_icecrown();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sCreatureTextMgr->LoadCreatureTexts();
    sConditionMgr->LoadConditions();
}

void Ignite(LootPlayer& player, GameObject& fire)
{
    MovePlayer(player, fire);
    Require(player.CastSpell(&fire, Opening, false) == SPELL_CAST_OK, "Native Opening could not target the genuine signal fire");
    Tick(player, 4000);
}

void WaitForBattlescarEvent(Map& map)
{
    for (unsigned elapsed = 0; elapsed < 5600; elapsed += 40)
    {
        Sleep(40);
        GameTime::UpdateGameTimers();
        (map.*Access(BoreanQueueTag{}))();
    }
}

void CheckBattlescar(bool original)
{
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& baron = PlacedCreature(map, 30232, 64495);
    LootPlayer player(Session(), map, 13137001, baron.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(75);
    Accept(player, baron, QuestIskalder);
    Require(player.GetQuestStatus(QuestIskalder) == QUEST_STATUS_NONE, "The Baron must require the preceding quest");
    player.SetRewardedQuest(Prerequisite);
    Accept(player, baron, QuestIskalder);
    Require(player.GetQuestStatus(QuestIskalder) == QUEST_STATUS_INCOMPLETE, "The Baron must admit the original quest");
    auto& fire = PlacedObject(map, 19173);
    Require(fire.GetEntry() == SignalFire && fire.GetGOInfo()->goober.eventID == 20069 && fire.GetGOInfo()->GetLockId() == 93,
        "The original signal fire and Opening event must load");
    Ignite(player, fire);
    WaitForBattlescarEvent(map);
    Creature* hero = fire.FindNearestCreature(Iskalder, 60.0f);
    if (original)
    {
        Require(!hero && !sEventScripts.count(20069) && player.GetQuestStatus(QuestIskalder) == QUEST_STATUS_INCOMPLETE,
            "The original Opening must reach an unbound signal fire event");
        std::cout << "EXPECTED_BROKEN 13137 the actual Battlescar Signal Fire has no event 20069 or Iskalder\n";
        return;
    }
    Require(hero && hero->ToTempSummon() && hero->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "Authentic Opening must summon Iskalder");
    Require(hero->HasAura(58102) && hero->getVictim() == &player && player.GetQuestStatus(QuestIskalder) == QUEST_STATUS_INCOMPLETE,
        "The original aura and actual fight must begin without objective credit");

    Group party;
    LootPlayer member(Session(), map, 13137002, baron.GetPosition());
    InitializePlayer(member, RACE_HUMAN);
    member.SetLevel(75);
    Accept(member, baron, 13142);
    Require(member.GetQuestStatus(13142) == QUEST_STATUS_NONE, "Banshee's Revenge must wait for the real Iskalder reward");
    member.SetRewardedQuest(Prerequisite);
    Accept(member, baron, QuestIskalder);
    Require(member.GetQuestStatus(QuestIskalder) == QUEST_STATUS_INCOMPLETE, "The second player must be eligible");
    party.*Access(BattlescarGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1000, 13137);
    for (LootPlayer* participant : {&player, &member})
    {
        Group::MemberSlot slot;
        slot.Guid = participant->GetGUID();
        slot.Class = participant->getClass();
        const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
        participant->SetGroup(&party, 0);
        MovePlayer(*participant, *hero);
        participant->SetMaxHealth(10000000);
        participant->SetFullHealth();
    }
    player.DealDamage(hero, uint32(hero->GetHealth(&player) * 55 / 100));
    hero->Update(100);
    Creature* vardmadra = hero->FindNearestCreature(Vardmadra, 100.0f);
    Require(vardmadra && vardmadra->ToTempSummon() && vardmadra->ToTempSummon()->GetSummonerGUID() == hero->GetGUID(),
        "Iskalder's combat must actually summon Vardmadra under half health");
    ResearchPet pet(member, map);
    pet.setFaction(member.getFaction());
    pet.DealDamage(hero, std::max(hero->GetHealth(), hero->GetHealth(&pet)));
    Tick(player, 150);
    Tick(member, 150);
    Require(!hero->IsAlive(), "The member's pet must actually defeat Iskalder");
    for (LootPlayer* participant : {&player, &member})
    {
        Require(participant->GetQuestStatus(QuestIskalder) == QUEST_STATUS_COMPLETE &&
            participant->GetQuestObjectiveData(QuestIskalder, Iskalder) == 1,
            Trinity::StringFormat("Native group kill for member %u: status=%u count=%u", participant->GetGUIDLow(),
                participant->GetQuestStatus(QuestIskalder), participant->GetQuestObjectiveData(QuestIskalder, Iskalder)).c_str());
        participant->SetGroup(nullptr);
    }

    ObjectGuid const vardmadraGuid = vardmadra->GetGUID();
    ObjectGuid bunnyGuid, nightswoodGuid;
    bool possessed = false;
    for (unsigned elapsed = 0; elapsed < 55000 && !vardmadra->IsDespawn(); elapsed += 100)
    {
        vardmadra->Update(100);
        if (Creature* bunny = vardmadra->FindNearestCreature(MoveBunny, 100.0f))
        {
            bunnyGuid = bunny->GetGUID();
            bunny->Update(100);
            if (Creature* nightswood = bunny->FindNearestCreature(Nightswood, 100.0f))
            {
                nightswoodGuid = nightswood->GetGUID();
                nightswood->Update(100);
                possessed |= vardmadra->HasAura(25745, nightswoodGuid);
            }
        }
    }
    map.RemoveAllObjectsInRemoveList();
    Require(bunnyGuid && nightswoodGuid && possessed, "The original two summons and real possession aura must all occur");
    Require(!map.GetCreature(vardmadraGuid) && !map.GetCreature(bunnyGuid) && !map.GetCreature(nightswoodGuid),
        "The possession scene must remove all three actors");
    for (LootPlayer* participant : {&player, &member})
    {
        Reward(*participant, baron, QuestIskalder);
        Accept(*participant, baron, 13142);
        Require(participant->GetQuestStatus(13142) == QUEST_STATUS_INCOMPLETE, "The Baron must now admit Banshee's Revenge");
    }
    std::cout << "PASS 13137 native fire, Iskalder fight, two party credits from a pet, possession, cleanup and successor offer\n";
}

void CheckBattlescarRetry()
{
    Map map(IcecrownMap, 300, 0, DIFFICULTY_NONE);
    auto& baron = PlacedCreature(map, 30232, 64495);
    auto& fire = PlacedObject(map, 19173);
    LootPlayer player(Session(), map, 13137003, baron.GetPosition());
    InitializePlayer(player, RACE_ORC);
    player.SetLevel(75);
    MovePlayer(player, fire);
    fire.Use(&player);
    WaitForBattlescarEvent(map);
    Require(!fire.FindNearestCreature(Iskalder, 60.0f), "An unqualified player cannot start a real fire encounter");

    player.SetRewardedQuest(Prerequisite);
    Accept(player, baron, QuestIskalder);
    Ignite(player, fire);
    Abandon(player, QuestIskalder);
    Accept(player, baron, QuestIskalder);
    MovePlayer(player, fire);
    WaitForBattlescarEvent(map);
    Require(!fire.FindNearestCreature(Iskalder, 60.0f), "Reaccepting cannot revive the canceled scheduled attempt");
    fire.ResetDoorOrButton();
    RespawnManual(fire);

    Ignite(player, fire);
    fire.Use(&player);
    WaitForBattlescarEvent(map);
    std::list<Creature*> heroes;
    fire.GetCreatureListWithEntryInGrid(heroes, Iskalder, 60.0f);
    Require(heroes.size() == 1 && heroes.front()->IsAlive(), "Retrying or using the fire twice must publish one actual opponent");
    Creature* hero = heroes.front();
    MovePlayer(player, *hero);
    player.DealDamage(hero, std::max(hero->GetHealth(), hero->GetHealth(&player)));
    Tick(player, 150);
    Creature* vardmadra = hero->FindNearestCreature(Vardmadra, 100.0f);
    Require(!hero->IsAlive() && vardmadra && player.GetQuestStatus(QuestIskalder) == QUEST_STATUS_COMPLETE,
        "A direct one-hit kill must create Vardmadra and grant the same native objective once");
    std::cout << "PASS 13137 unqualified use, canceled pending use, reacceptance, repeated use and direct one-hit death\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    bool loginOpen = false, charOpen = false;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Battlescar fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{IcecrownMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{IcecrownMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(1024);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeIcecrownBattlescar.Original", false);
        LoadBattlescar(original);
        CheckBattlescar(original);
        if (!original)
            CheckBattlescarRetry();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    if (charOpen)
        CharacterDatabase.Close();
    if (loginOpen)
        LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}

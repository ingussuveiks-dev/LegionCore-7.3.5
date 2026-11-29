#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "GuardAI.h"
#include "SmartScriptMgr.h"

void AddSC_guards();

struct TextRepeatTag
{
    using Type = CreatureTextRepeatIds (CreatureTextMgr::*)(Creature*, uint8);
    friend Type Access(TextRepeatTag);
};
template struct FixtureAccess<TextRepeatTag, &CreatureTextMgr::GetRepeatGroup>;

namespace
{
constexpr uint32 Guard = 35190;
constexpr uint32 Spawn = 146768267;
constexpr uint32 Enrage = 8599;

struct Gatekeeper : Creature
{
    Gatekeeper() : Creature(false) { }
    ~Gatekeeper()
    {
        if (IsInWorld())
        {
            CombatStop(true);
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        }
        ResetMap();
    }
};

void LoadGatekeeper()
{
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=146768267");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(35190,36147)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE entryorguid=35190 AND source_type=0");
    auto chance = WorldDatabase.Query("SELECT event_chance FROM smart_scripts WHERE id=0 AND link=0 AND event_type=4 AND action_type=1 AND action_param1=0");
    Require(chance && chance->Fetch()[0].GetUInt32() == 30, "Original gatekeeper aggro chance or action changed");
    WorldDatabase.DirectExecute("UPDATE smart_scripts SET event_chance=100 WHERE id=0");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
}

void CheckGatekeeper()
{
    auto spawn = sObjectMgr->GetCreatureData(Spawn);
    Require(spawn && spawn->id == Guard, "Missing the gatekeeper's registered placement");
    sObjectMgr->RemoveCreatureFromGrid(Spawn, spawn);
    Map map(1, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    Gatekeeper guard;
    Require(guard.LoadCreatureFromDB(Spawn, &map, true) && dynamic_cast<GuardAI*>(guard.AI()), "The native guard policy did not load");
    bool const migrated = sObjectMgr->GetScriptId("npc_orgrimmar_gatekeeper") == guard.GetScriptId();
    auto* session = new WorldSession(0, "Gatekeeper native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer attacker(session, map, 3519001, guard.GetNearPosition(2.0f, 0.0f));
    attacker.SetLevel(16);
    attacker.InitDisplayIds();
    attacker.UpdateZone(attacker.GetZoneId(), attacker.GetAreaId());
    auto usedText = [&](uint8 group) { return (sCreatureTextMgr->*Access(TextRepeatTag{}))(&guard, group); };
    auto tick = [&](uint32 duration)
    {
        for (uint32 time = 0; time < duration; time += 50)
        {
            guard.Update(50);
            attacker.Unit::Update(50);
            map.MoveAllCreaturesInMoveList();
        }
    };
    auto engage = [&]
    {
        guard.AI()->AttackStart(&attacker);
        guard.SetInCombatWith(&attacker);
        Require(guard.isInCombat(), "Native guard did not engage the Alliance target");
    };
    auto const& texts = sCreatureTextMgr->GetTextMap();
    auto guardText = texts.find(Guard);

    guard.SetMaxHealth(10000);
    guard.SetHealth(10000);
    engage();
    tick(700);
    if (migrated)
        Require(!guard.HasAura(Enrage) && usedText(1).empty(), "Enrage or its emote ran above the threshold");
    guard.SetHealth(2900);
    if (migrated)
    {
        guard.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
        Require(guard.CastSpell(&guard, Enrage, false) == SPELL_FAILED_STUNNED, "The test stun did not reject the native spell");
        tick(800);
        Require(!guard.HasAura(Enrage) && usedText(1).empty(), "A rejected Enrage published its emote");
        guard.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
    }
    tick(800);
    if (!migrated)
    {
        Require(guardText == texts.end() && usedText(0).empty() && usedText(1).empty(), "Unexpected original gatekeeper dialogue");
        throw std::runtime_error("COUNTERFACTUAL: native guard acquired combat without either authored dialogue group");
    }

    Require(guardText != texts.end(), "The native loader did not resolve the gatekeeper's dialogue");
    auto const& aggro = guardText->second.at(0);
    auto const& enrage = guardText->second.at(1);
    std::set<uint32> broadcasts;
    for (auto const& line : aggro)
        broadcasts.insert(line.BroadcastTextID);
    Require(aggro.size() == 3 && broadcasts == std::set<uint32>{2104, 4921, 35437} && enrage.size() == 1 &&
        enrage.front().BroadcastTextID == 10677 && enrage.front().type == CHAT_MSG_MONSTER_EMOTE,
        "The native loader did not resolve the four Legion broadcast references");
    Require(usedText(0).size() == 1 && usedText(1).size() == 1 && guard.HasAura(Enrage),
        "Native aggro and the landed Enrage did not publish their dialogue");
    guard.RemoveAurasDueToSpell(Enrage);
    tick(1000);
    Require(!guard.HasAura(Enrage), "The one-shot Enrage fired twice in the same fight");

    guard.AI()->EnterEvadeMode();
    attacker.CombatStop(true);
    guard.SetHealth(10000);
    engage();
    tick(700);
    Require(usedText(0).size() == 2 && !guard.HasAura(Enrage), "Fresh aggro did not rearm its text or incorrectly cast Enrage above the threshold");
    guard.SetHealth(2900);
    tick(800);
    Require(guard.HasAura(Enrage), "Re-entering combat did not rearm the original threshold");
    std::cout << "PASS original guard policy, native aggro/Enrage broadcasts, rejected-cast retry, one-shot threshold and evade/re-entry.\n";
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
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_guards();
        sScriptMgr->SwapScriptContext(true);
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadGatekeeper();
        CheckGatekeeper();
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

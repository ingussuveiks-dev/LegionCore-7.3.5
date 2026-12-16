#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 29754, Giver = 55614, Escort = 55963, Attacker = 55902, Credit = 55964;
constexpr uint64 GiverSpawn = 372223;

void LoadRitual(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(29754,29755) ORDER BY ID");
    LoadBarrensQuests(query.c_str(), 2);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=372223");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=29754");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template WHERE entry IN(55614,55963,55902,56017,56095,56116,56175) OR ScriptName LIKE 'npc_arboretum_%' OR ScriptName LIKE 'npc_jade_forest_%'");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(104364,104464,104527,105120,130373) OR ScriptName LIKE 'spell_arboretum_%'");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "Expected the actual Tan-Chao migration");
        std::string sql, line;
        while (std::getline(input, line))
            if (line.rfind("--", 0) != 0)
                sql += line + '\n';
        for (unsigned pass = 0; pass < 2; ++pass)
        {
            std::istringstream commands(sql);
            for (std::string command; std::getline(commands, command, ';');)
                if (command.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(command.c_str());
        }
        using ScriptNames = std::remove_const_t<std::remove_reference_t<decltype(sObjectMgr->GetAllScriptNames())>>;
        const_cast<ScriptNames&>(sObjectMgr->GetAllScriptNames()).clear();
        sObjectMgr->LoadScriptNames();
        sObjectMgr->LoadCreatureTemplates();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_jade_forest();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sSpellMgr->LoadSpellTriggered();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

Creature* FindActor(LootPlayer& owner, uint32 entry)
{
    for (auto const& guid : *owner.GetSummonList(entry))
        if (auto actor = owner.GetMap()->GetCreature(guid); actor && actor->IsAlive() && !actor->IsQuestObjectExpired() && !actor->IsDespawn())
            return actor;
    return nullptr;
}

void CheckRitual()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadRitual(baseline);
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetCreatureData(GiverSpawn);
    Require(placement && placement->id == Giver, "The original Pei-Zhi placement did not load");
    map.LoadGrid(placement->posX, placement->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(Pandaria, Giver, GiverSpawn));
    Require(giver && giver->IsAlive(), "The original Pei-Zhi did not load");

    auto session = new WorldSession(0, "Tan-Chao probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2877131, giver->GetPosition());
    player.GetMotionMaster()->Initialize();
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(85);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());

    Accept(player, *giver, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Pei-Zhi's original quest offer failed");
    auto escort = FindActor(player, Escort);
    if (baseline)
    {
        Require(!escort, "The original quest unexpectedly started a scoped ritual escort");
        std::cout << "EXPECTED COUNTERFACTUAL: the original Pei-Zhi did not start an escort or a ritual.\n";
        return;
    }
    Require(escort && escort->HasQuestObjectScope(), "The original quest offer did not summon the real ritual actor");
    auto oldEscort = escort->GetGUID();
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    session->HandleQuestLogRemoveQuest(abandon);
    Require(!FindActor(player, Escort) && !player.HasAura(105015), "Abandoning left a ritual running");
    Accept(player, *giver, QuestId);
    escort = FindActor(player, Escort);
    Require(escort && escort->GetGUID() != oldEscort, "A new attempt reused the abandoned ritual");
    bool sawBar = false, sawBlood = false, sawOutro = false;
    unsigned waves = 0;
    int32 maxPower = 0;
    for (unsigned tick = 0; tick != 4000 && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; ++tick)
    {
        escort->AI()->UpdateAI(50);
        escort->Unit::Update(50);
        escort->GetMotionMaster()->UpdateMotion(50);
        map.MoveAllCreaturesInMoveList();
        Move(player, escort->GetPosition());
        player.Unit::Update(50);
        sawBar |= player.HasAura(105015);
        maxPower = std::max(maxPower, player.GetPower(POWER_ALTERNATE));
        if (auto attacker = FindActor(player, Attacker))
        {
            Require(attacker->HasQuestObjectScope(), "An attacker was published without private scope");
            sawBlood |= attacker->getVictim() == escort;
            player.DealDamage(attacker, attacker->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            ++waves;
        }
        if (auto captive = FindActor(player, 56095))
        {
            sawOutro |= captive->HasAura(105304);
            captive->Unit::Update(50);
            map.MoveAllCreaturesInMoveList();
        }
        Require(!escort->IsDespawn() || player.GetQuestObjectiveData(QuestId, Credit) == 1, "The ritual stopped before its real objective");
    }
    if (!sawBar || !sawBlood || !sawOutro || maxPower != 100 || player.GetQuestStatus(QuestId) != QUEST_STATUS_COMPLETE)
        std::cerr << "Ritual bar=" << sawBar << " hostile=" << sawBlood << " outro=" << sawOutro << " waves=" << waves << " progress=" << maxPower << '\n';
    Require(sawBar && sawBlood && sawOutro && waves > 1 && maxPower == 100 &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The actual ritual, waves and captivity did not complete the quest");
    Require(!player.HasAura(105015) && player.GetQuestObjectiveData(QuestId, Credit) == 1, "The ritual did not remove the bar or awarded an incorrect count");
    Reward(player, player, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The quest log did not issue the ordinary self reward");
    std::cout << "PASS Tan-Chao: native escort, alternative power, real attacks, captivity and automatic reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckRitual, false); }

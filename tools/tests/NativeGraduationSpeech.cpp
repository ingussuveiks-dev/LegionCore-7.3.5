#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"
#include "../../src/server/scripts/Spells/GraduationSpeech.h"
#include "GameObjectModel.h"
#include "MovementPackets.h"

void AddSC_quest_spell_scripts();

namespace
{
using namespace GraduationSpeech;
constexpr uint32 Predecessor = 25601;
constexpr uint32 Mylva = 39413, MylvaSpawn = 147847;
constexpr uint32 Jarod = 40619, JarodSpawn = 147709;
constexpr uint32 StepDown = 74947;

void LoadGraduationInputs(bool original)
{
    auto quests = WorldDatabase.Query(
#include "NativeGraduationSpeech.inc"
    );
    Require(quests && quests->GetRowCount() == 2, "Missing original offer or predecessor");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(Predecessor + 1);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new ::Quest(quests->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (quests->NextRow());
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=25315");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Credit &&
        objective->Fetch()[5].GetUInt32() == 10, "The original ten responses are required");
    indexed[GraduationSpeech::Quest]->LoadQuestObjective(objective->Fetch());
    indexed[GraduationSpeech::Quest]->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    auto prior = WorldDatabase.Query("SELECT PrevQuestID FROM quest_template_addon WHERE ID=25315");
    Require(prior && prior->Fetch()[0].GetUInt32() == Predecessor, "The original Head of the Class predecessor is required");
    indexed[GraduationSpeech::Quest]->prevQuests.push_back(Predecessor);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(147847,147709)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=202996 OR guid=26224");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=25315");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=25315");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_summon_groups AS SELECT * FROM legion_world.creature_summon_groups WHERE summonerId=202996 AND summonerType=1");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id=74948");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadTempSummons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    if (!original)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_quest_spell_scripts();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
}

void CastButton(LootPlayer& player, uint32 spell)
{
    WorldPackets::Spells::CastSpell input{WorldPacket(CMSG_CAST_SPELL)};
    input.Cast.SpellID = spell;
    player.GetSession()->HandleCastSpellOpcode(input);
    Tick(player, 200);
}

void AckLanding(LootPlayer& player)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
}

void ReadyButton(LootPlayer& player, uint32 spell)
{
    auto info = sSpellMgr->GetSpellInfo(spell);
    for (uint32 step = 0; step < 220 && (player.GetGlobalCooldownMgr().HasGlobalCooldown(info) || player.HasSpellCooldown(spell)); ++step)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        GameTime::UpdateGameTimers();
    }
    Require(!player.GetGlobalCooldownMgr().HasGlobalCooldown(info) && !player.HasSpellCooldown(spell), "The actual speech button cooldown did not expire");
}

void CheckGraduation(bool original)
{
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    Creature& giver = PlacedCreature(map, Mylva, MylvaSpawn);
    Creature& receiver = PlacedCreature(map, Jarod, JarodSpawn);
    LootPlayer player(Session(), map, 25315, giver.GetPosition());
    InitializePlayer(player, RACE_HUMAN);
    player.SetLevel(85);
    Accept(player, giver, GraduationSpeech::Quest);
    Require(player.GetQuestStatus(GraduationSpeech::Quest) == QUEST_STATUS_NONE, "Mylva must enforce the prerequisite");
    player.SetRewardedQuest(Predecessor);
    Accept(player, giver, GraduationSpeech::Quest);
    Require(player.GetQuestStatus(GraduationSpeech::Quest) == QUEST_STATUS_INCOMPLETE, "The original offer must be available");
    if (original)
    {
        Require(!sObjectMgr->GetGOData(PodiumSpawn) && !sSpellMgr->GetSpellTargetPosition(Speech), "The original control must lack the podium and landing");
        std::cout << "EXPECTED_BROKEN: accepted Graduation Speech has no original podium or native destination.\n";
        return;
    }

    auto& podium = PlacedObject(map, PodiumSpawn);
    auto ai = dynamic_cast<go_q25315_initiation_podium*>(podium.AI());
    Require(ai && podium.GetEntry() == Podium, "The canonical type-22 podium and script must load");
    LootPlayer visitor(Session(), map, 25316, podium.GetPosition());
    InitializePlayer(visitor, RACE_ORC);
    OpenManual(visitor, podium);
    Require(!visitor.HasAura(Speech), "An unaccepted player used the podium");
    Require(player.CastSpell(&player, Speech, false) != SPELL_CAST_OK, "The podium cast must come from the placed object's use");

    auto start = [&]
    {
        ReadyButton(player, Speech);
        MovePlayer(player, podium);
        OpenManual(player, podium);
        Tick(player, 200);
        Require(player.HasAura(Speech) && player.GetOverrideSpellsValue() != 0, "The native spell did not apply its override bar");
        Require(player.IsBeingTeleportedNear(), "The native spell did not request its podium landing");
        podium.Update(1000);
        auto pending = ai->Find(player);
        Require(pending && pending->Audience.empty(), "The scene began before the native landing acknowledgement");
        AckLanding(player);
        podium.Update(1100);
        auto attempt = ai->Find(player);
        Require(attempt && attempt->Answer && attempt->Audience.size() == 10, "The real landing did not start the private audience");
        return attempt;
    };

    auto attempt = start();
    Creature* speaker = ObjectAccessor::GetCreature(player, attempt->Speaker);
    Require(speaker && speaker->HasQuestObjectScope() && !speaker->CanTargetQuestObject(&visitor),
        "The prompt must belong to a real private audience actor");
    auto wrong = attempt->Answer == Responses[0].Spell ? Responses[1].Spell : Responses[0].Spell;
    CastButton(player, wrong);
    Require(!attempt->Answer && !player.GetQuestObjectiveData(GraduationSpeech::Quest, Credit), "An incorrect answer must consume only its prompt");
    CastButton(player, StepDown);
    podium.Update(10);
    Require(!player.HasAura(Speech) && player.GetOverrideSpellsValue() == 0 && !ai->Find(player), "Native Step Down did not release the session");

    start();
    Abandon(player, GraduationSpeech::Quest);
    Accept(player, giver, GraduationSpeech::Quest);
    podium.Update(10);
    Require(!player.HasAura(Speech) && !ai->Find(player) && !player.GetQuestObjectiveData(GraduationSpeech::Quest, Credit),
        "Reacceptance must not inherit the canceled podium session");

    attempt = start();
    for (int32 count = 1; count <= 10; ++count)
    {
        if (count <= int32(Responses.size()))
        {
            uint32 expected = Responses[count - 1].Spell;
            for (uint32 prompt = 0; attempt->Answer != expected && prompt < 40; ++prompt)
                podium.Update(10000);
            Require(attempt->Answer == expected, "The audience did not publish the requested mood in forty prompts");
        }
        uint32 spell = attempt->Answer;
        Require(spell != 0, "Missing real published prompt");
        ReadyButton(player, spell);
        CastButton(player, spell);
        Require(player.GetQuestObjectiveData(GraduationSpeech::Quest, Credit) == count, "A correct native button must award exactly one response");
        if (count < 10)
        {
            CastButton(player, spell);
            Require(player.GetQuestObjectiveData(GraduationSpeech::Quest, Credit) == count, "Repeating the same response duplicated a credit");
            Require(player.GetQuestStatus(GraduationSpeech::Quest) == QUEST_STATUS_INCOMPLETE, "Quest completed before ten correct answers");
            podium.Update(10000);
        }
    }
    Require(!player.HasAura(Speech) && player.GetOverrideSpellsValue() == 0 && attempt->Finished && attempt->Enforcers.size() == 4,
        "The tenth response must release the bar and publish the private riot");
    Require(std::any_of(attempt->Enforcers.begin(), attempt->Enforcers.end(), [&](ObjectGuid const& guid)
    {
        auto enforcer = ObjectAccessor::GetCreature(player, guid);
        return enforcer && enforcer->getVictim() && enforcer->getVictim()->GetEntry() == Initiate;
    }), "At least one original enforcer must actually engage an owned initiate");
    Reward(player, receiver, GraduationSpeech::Quest);
    podium.Update(RiotDuration + 1);
    std::cout << "PASS Mylva gate, actual podium landing, private prompts, wrong/repeated replies, Step Down, retry, ten correct answers, riot and Jarod's reward.\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        LoadGameObjectModelList(argv[2]);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Graduation Speech database fixtures");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeGraduationSpeech.Original", false);
        LoadGraduationInputs(original);
        CheckGraduation(original);
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    CharacterDatabase.Close();
    LoginDatabase.Close();
    HotfixDatabase.Close();
    WorldDatabase.Close();
    return status;
}

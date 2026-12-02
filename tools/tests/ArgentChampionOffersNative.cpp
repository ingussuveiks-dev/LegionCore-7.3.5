#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

namespace
{
constexpr uint32 TournamentMap = 571, EadricQuest = 13794, ScourgebaneQuest = 13795;
constexpr char QuestIds[] = "10190,13700,13701,13702,13732,13733,13734,13735,13736,13737,13738,13739,13740,"
    "13789,13790,13791,13793,13794,13795,13810,13811,13813,13814,13861,13862,13863,13864,30052";

struct Offer
{
    uint32 Quest, Actor, Spawn;
};

constexpr Offer AllianceDailies[] = {{13789,33763,36167}, {13790,33771,36181}, {13861,33759,36159}};
constexpr Offer HordeDailies[] = {{13810,33763,36167}, {13811,33771,36181}, {13862,33759,36159}};
constexpr Offer HordeDeathKnight[] = {{13813,33769,36177}, {13814,33770,36179}, {13863,33762,36164}};

void LoadTournament()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(%s)", table, table, QuestIds).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(%s)", QuestIds).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 "
        "AND guid IN(25622,36159,36164,36167,36177,36179,36181)");
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(%s)", QuestIds).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(%s)", QuestIds).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE SourceTypeOrReferenceId IN(19,20) AND SourceEntry IN(13794,13795)");
    // The test starts immediately after a genuine city qualification receipt.
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID IN(13702,13732,13733,13734,13735,13736,13737,13738,13739,13740)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sConditionMgr->LoadConditions();
}

void CheckOffers(Map& map, LootPlayer& player, Offer const (&offers)[3], bool eligible)
{
    for (auto const& offer : offers)
    {
        auto& giver = PlacedCreature(map, offer.Actor, offer.Spawn);
        auto quest = sQuestDataStore->GetQuestTemplate(offer.Quest);
        Require(quest && quest->IsDaily() && giver.hasQuest(offer.Quest), "The original daily relation must remain");
        auto available = player.CanTakeQuest(quest, false);
        Accept(player, giver, offer.Quest);
        std::cout << "CASE daily=" << offer.Quest << " class=" << unsigned(player.getClass()) <<
            " race=" << unsigned(player.getRace()) << " eligible=" << eligible << " available=" << available <<
            " final-status=" << player.GetQuestStatus(offer.Quest) << std::endl;
        Require(player.GetQuestStatus(offer.Quest) == (eligible ? QUEST_STATUS_INCOMPLETE : QUEST_STATUS_NONE),
            "The original daily must enforce the class, faction, and correct contact");
    }
}

void CheckTournament(bool original)
{
    Map map(TournamentMap, 300, 0, DIFFICULTY_NONE);
    auto& justicar = PlacedCreature(map, 33817, 25622);
    auto& eadric = PlacedCreature(map, 33759, 36159);
    auto& crok = PlacedCreature(map, 33762, 36164);
    LootPlayer human(Session(), map, 13794001, justicar.GetPosition());
    InitializePlayer(human, RACE_HUMAN);
    human.SetLevel(75);
    Accept(human, justicar, EadricQuest);
    Require(human.GetQuestStatus(EadricQuest) == QUEST_STATUS_NONE, "Eadric requires city qualification");
    human.SetRewardedQuest(13702);
    Accept(human, justicar, EadricQuest);
    Require(human.GetQuestStatus(EadricQuest) == QUEST_STATUS_COMPLETE, "The original city qualifier must open the Eadric introduction");
    CheckOffers(map, human, AllianceDailies, false);
    Reward(human, eadric, EadricQuest);
    CheckOffers(map, human, AllianceDailies, !original);
    CheckOffers(map, human, HordeDailies, false);

    LootPlayer orc(Session(), map, 13794002, justicar.GetPosition());
    InitializePlayer(orc, RACE_ORC);
    orc.SetLevel(75);
    orc.SetRewardedQuest(13736);
    Accept(orc, justicar, EadricQuest);
    Require(orc.GetQuestStatus(EadricQuest) == QUEST_STATUS_COMPLETE, "The original Horde city qualifier must open Eadric");
    Reward(orc, eadric, EadricQuest);
    CheckOffers(map, orc, HordeDailies, !original);
    CheckOffers(map, orc, AllianceDailies, false);

    LootPlayer deathKnight(Session(), map, 13795001, justicar.GetPosition());
    InitializePlayer(deathKnight, RACE_ORC);
    deathKnight.SetClass(CLASS_DEATH_KNIGHT);
    deathKnight.SetLevel(75);
    deathKnight.SetRewardedQuest(13736);
    Accept(deathKnight, justicar, EadricQuest);
    Require(deathKnight.GetQuestStatus(EadricQuest) == QUEST_STATUS_NONE, "Death knights must retain their own contact");
    Accept(deathKnight, justicar, ScourgebaneQuest);
    if (original)
    {
        Require(deathKnight.GetQuestStatus(ScourgebaneQuest) == QUEST_STATUS_NONE, "The original single-city predecessor must reject this qualified death knight");
        std::cout << "EXPECTED_BROKEN 13789/13790/13810/13811/13861/13862 deprecated markers block six dailies and 13795 rejects another city\n";
        return;
    }
    Require(deathKnight.GetQuestStatus(ScourgebaneQuest) == QUEST_STATUS_COMPLETE, "Any actual city qualification must open Scourgebane");
    Reward(deathKnight, crok, ScourgebaneQuest);
    CheckOffers(map, deathKnight, HordeDeathKnight, true);
    CheckOffers(map, deathKnight, HordeDailies, false);

    LootPlayer monk(Session(), map, 13794003, justicar.GetPosition());
    InitializePlayer(monk, RACE_HUMAN);
    monk.SetClass(CLASS_MONK);
    monk.SetLevel(75);
    monk.SetRewardedQuest(13702);
    Accept(monk, justicar, EadricQuest);
    Require(monk.GetQuestStatus(EadricQuest) == QUEST_STATUS_COMPLETE, "Eadric must admit the original Legion monk class");
    std::cout << "PASS 13794/13795 faction and city prerequisites, six Eadric dailies, Death Knight separation and Legion class admission\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Argent Tournament fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{TournamentMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{TournamentMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        LoadTournament();
        CheckTournament(sConfigMgr->GetBoolDefault("NativeArgentChampionOffers.Original", false));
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

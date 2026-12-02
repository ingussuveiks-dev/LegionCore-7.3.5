#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "MapManager.h"
#include "OutdoorPvPMgr.h"
#include "../../src/server/scripts/OutdoorPvP/OutdoorPvPNA.h"

#ifdef NATIVE_HALAA_BASELINE
#include "HalaaOriginal.cpp"
#endif

struct HalaaCaptureTag { using Type = OPvPCapturePointNA* OutdoorPvPNA::*; friend Type Access(HalaaCaptureTag); };
template struct FixtureAccess<HalaaCaptureTag, &OutdoorPvPNA::m_obj>;

namespace
{
constexpr uint32 MapId = 530, AllianceQuest = 11502, HordeQuest = 11503, Banner = 182210;
Position const Halaa{-1572.57f, 7945.3f, -22.475f, 2.05949f};

void LoadHalaa()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(11502,11503,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives WHERE QuestID IN(11502,11503,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=530 AND guid IN(42738,42739)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(11502,11503)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(11502,11503)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
}

void EnterBattle(LootPlayer& player, Races race)
{
    InitializePlayer(player, race);
    player.SetLevel(70);
    player.SetMaxHealth(1000);
    player.SetHealth(1000);
    player.UpdatePvP(true, true);
    player.UpdateZone(NA_BUFF_ZONE, player.GetAreaId());
}

void FinishAtHalaa(LootPlayer& player, LootPlayer& victim, bool petKill)
{
    Require(victim.IsAlive(), "The enemy must be alive before the actual kill");
    if (petKill)
    {
        ResearchPet pet(player, *player.GetMap());
        pet.setFaction(player.getFaction());
        pet.DealDamage(&victim, std::max(victim.GetHealth(), victim.GetHealth(&pet)));
    }
    else
        player.DealDamage(&victim, std::max(victim.GetHealth(), victim.GetHealth(&player)));
    Tick(player, 150);
    Require(!victim.IsAlive(), "The native player death must occur");
}

void CheckHalaa(bool original)
{
    auto* pvp = new OutdoorPvPNA();
    Require(pvp->SetupOutdoorPvP() && pvp->GetMap(), "The actual Halaa controller must register Nagrand and create its capture point");
    sOutdoorPvPMgr->AddOutdoorPvP(pvp);
    Map& map = *pvp->GetMap();
    map.LoadGrid(Halaa.GetPositionX(), Halaa.GetPositionY());
    Creature& lakoor = PlacedCreature(map, 24866, 42738);
    Creature& karrtog = PlacedCreature(map, 24881, 42739);
    LootPlayer alliance(Session(), map, 11502001, Halaa);
    LootPlayer horde(Session(), map, 11503001, Halaa);
    EnterBattle(alliance, RACE_HUMAN);
    EnterBattle(horde, RACE_ORC);
    alliance.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(978), 3000);
    horde.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(941), 3000);
    Accept(alliance, lakoor, AllianceQuest);
    Accept(horde, karrtog, HordeQuest);
    Require(alliance.GetQuestStatus(AllianceQuest) == QUEST_STATUS_INCOMPLETE &&
        horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_INCOMPLETE,
        Trinity::StringFormat("Halaa offers: Alliance status=%u interaction=%u race=%u; Horde status=%u interaction=%u race=%u",
            unsigned(alliance.GetQuestStatus(AllianceQuest)), unsigned(alliance.CanInteractWithQuestGiver(&lakoor)), unsigned(alliance.getRace()),
            unsigned(horde.GetQuestStatus(HordeQuest)), unsigned(horde.CanInteractWithQuestGiver(&karrtog)), unsigned(horde.getRace())).c_str());

    pvp->Update(100);
    Require(!pvp->IsInsideObjective(&alliance) && !pvp->IsInsideObjective(&horde),
        "The actual capture point must exclude the two distant villages");
    {
        LootPlayer outside(Session(), map, 11502002, alliance.GetPosition());
        EnterBattle(outside, RACE_ORC);
        FinishAtHalaa(alliance, outside, false);
        Require(!alliance.GetQuestObjectiveData(AllianceQuest, NA_CREDIT_MARKER),
            "An actual enemy death outside the capture circle cannot award Halaa credit");
    }

    GameObject* banner = nullptr;
    for (LootPlayer* player : {&alliance, &horde})
    {
        map.PlayerRelocation(player, Halaa.GetPositionX(), Halaa.GetPositionY(), Halaa.GetPositionZ(), Halaa.GetOrientation());
        player->UpdateZone(NA_BUFF_ZONE, player->GetAreaId());
        banner = player->FindNearestGameObject(Banner, 20.0f);
    }
    Require(banner && banner->GetGoType() == GAMEOBJECT_TYPE_CONTROL_ZONE, "The original runtime Halaa capture object must exist");
    pvp->Update(100);
    auto* capture = pvp->*Access(HalaaCaptureTag{});
    std::cout << "CASE Halaa banner zone=" << banner->GetZoneId() << " area=" << banner->GetAreaId()
        << " controller=" << (banner->GetZoneScript() == pvp) << " guid=" << (capture->m_capturePointGUID == banner->GetGUID())
        << " bound=" << (capture->m_capturePoint == banner) << " inside="
        << pvp->IsInsideObjective(&alliance) << pvp->IsInsideObjective(&horde) << std::endl;
    if (original)
    {
        Require(capture->m_capturePointGUID == banner->GetGUID() && !capture->m_capturePoint &&
            !pvp->IsInsideObjective(&alliance) && !pvp->IsInsideObjective(&horde),
            "The original banner must exist without admitting either player to the capture point");
        std::cout << "EXPECTED_BROKEN 11502/11503 the real banner is unbound, so neither faction can earn capture credit\n";
        return;
    }
    Require(pvp->IsInsideObjective(&alliance) && pvp->IsInsideObjective(&horde),
        "Native capture-point membership must admit both players inside Halaa");
    ObjectGuid const bannerGuid = banner->GetGUID();
    map.RemoveFromMap(banner, true);
    pvp->Update(100);
    Require(!capture->m_capturePoint && !pvp->IsInsideObjective(&alliance) && !pvp->IsInsideObjective(&horde),
        "Unloading the exact capture object must clear its pointer and both memberships");
    auto replacement = std::make_unique<GameObject>();
    Require(replacement->LoadGameObjectFromDB(bannerGuid.GetCounter(), &map), "The original banner must reload through its dynamic placement");
    replacement.release();
    pvp->Update(100);
    Require(capture->m_capturePoint == map.GetGameObject(bannerGuid) &&
        pvp->IsInsideObjective(&alliance) && pvp->IsInsideObjective(&horde), "Reloading the same banner must restore native membership");
    {
        LootPlayer friendly(Session(), map, 11502003, Halaa);
        EnterBattle(friendly, RACE_HUMAN);
        FinishAtHalaa(alliance, friendly, false);
        Require(!alliance.GetQuestObjectiveData(AllianceQuest, NA_CREDIT_MARKER),
            "A same-faction death inside Halaa cannot award enemy credit");
    }

    for (uint32 count = 0; count < 10; ++count)
    {
        LootPlayer hordeVictim(Session(), map, 11502100 + count, Halaa);
        LootPlayer allianceVictim(Session(), map, 11503100 + count, Halaa);
        EnterBattle(hordeVictim, RACE_ORC);
        EnterBattle(allianceVictim, RACE_HUMAN);
        FinishAtHalaa(alliance, hordeVictim, count == 0);
        FinishAtHalaa(horde, allianceVictim, count == 0);
        Require(alliance.GetQuestObjectiveData(AllianceQuest, NA_CREDIT_MARKER) == count + 1 &&
            horde.GetQuestObjectiveData(HordeQuest, NA_CREDIT_MARKER) == count + 1,
            "Each native enemy death inside Halaa must award exactly one faction quest objective, including pet kills");
    }

    Require(alliance.GetQuestStatus(AllianceQuest) == QUEST_STATUS_COMPLETE && horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_COMPLETE,
        "Ten actual objectives must complete each Halaa daily");
    ChooseReward(alliance, lakoor, AllianceQuest);
    ChooseReward(horde, karrtog, HordeQuest);
    Require(alliance.IsQuestDailyRewarded(AllianceQuest) && horde.IsQuestDailyRewarded(HordeQuest),
        "Both original receivers must record their faction daily");
    pvp->Update(100);
    Require(!pvp->IsInsideObjective(&alliance) && !pvp->IsInsideObjective(&horde),
        "Return to the faction villages must remove both capture memberships");
    std::cout << "PASS 11502/11503 native Halaa capture membership, outside/same-faction denial, ten enemy deaths each with pet credit, both turn-ins\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    bool loginOpen = false, charOpen = false;
    int status = 0;
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        Require(sObjectMgr->LoadTrinityStrings(), "Native messages did not load");
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Halaa fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
        HashMapHolder<Player>::SetSize(64);
        HashMapHolder<GameObject>::SetSize(64);
        GameTime::UpdateGameTimers();
        LoadHalaa();
        CheckHalaa(sConfigMgr->GetBoolDefault("NativeHalaaDefense.Original", false));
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

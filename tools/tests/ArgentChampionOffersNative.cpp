#define BOREAN_RESEARCH_NATIVE_SUPPORT_ONLY
#include "BoreanResearchQuestsNative.cpp"

#include "SmartScriptMgr.h"
#include "Vehicle.h"

void AddSC_SmartScripts();
void AddSC_icecrown();

struct ChillmawMoveQueueTag { using Type = void (Map::*)(); friend Type Access(ChillmawMoveQueueTag); };
template struct FixtureAccess<ChillmawMoveQueueTag, &Map::MoveAllCreaturesInMoveList>;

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
constexpr Offer ThreatOffers[] = {{13682,33759,36159}, {13788,33762,36164}, {13809,33759,36159}, {13812,33762,36164}};

void LoadChillmaw(bool original)
{
    constexpr char ids[] = "13664,13682,13788,13794,13795,13809,13812,30052";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(%s)", table, table, ids).c_str());
    WorldDatabase.DirectExecute(Trinity::StringFormat("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(%s)", ids).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 AND guid IN(36159,36164,131990)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template_addon AS SELECT * FROM legion_world.creature_template_addon WHERE entry=33687");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(13682,13788,13809,13812)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(13682,13788,13809,13812)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN(13682,13788,13809,13812)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=33687");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=33687");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(33687,33695,-131990)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(60603,62539,52205)");
    if (original)
        WorldDatabase.DirectExecute("UPDATE vehicle_template_accessory SET minion=1,summontimer=30000");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (original)
        const_cast<CreatureTemplate*>(sObjectMgr->GetCreatureTemplate(33687))->ScriptID = 0;
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    bool const spellScripts = bool(WorldDatabase.Query("SELECT 1 FROM spell_script_names LIMIT 1"));
    if (spellScripts)
        sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_icecrown();
    sScriptMgr->SwapScriptContext(true);
    if (spellScripts)
        sScriptDataStore->ValidateSpellScripts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

void CheckChillmaw(Offer const& offer, bool original)
{
    constexpr uint32 Dragon = 33687, Rider = 33695;
    Map map(TournamentMap, 300, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, offer.Actor, offer.Spawn);
    auto& boss = PlacedCreature(map, Dragon, 131990);
    auto* vehicle = boss.GetVehicleKit();
    Require(vehicle != nullptr, "Chillmaw must have the original vehicle");
    auto seatedRiders = [&]()
    {
        std::list<Creature*> nearby;
        boss.GetCreatureListWithEntryInGrid(nearby, Rider, 100.0f);
        for (Creature* actor : nearby)
            if (!actor->IsDespawn())
                actor->Update(500);
        std::array<Creature*, 3> result;
        for (int8 seat = 0; seat < int8(result.size()); ++seat)
        {
            Unit* passenger = vehicle->GetPassenger(seat);
            result[seat] = passenger ? passenger->ToCreature() : nullptr;
            Require(result[seat] && result[seat]->GetEntry() == Rider, "All three native riders must occupy their original seats");
        }
        return result;
    };
    auto seats = seatedRiders();

    LootPlayer player(Session(), map, offer.Quest * 1000 + 1, giver.GetPosition());
    InitializePlayer(player, offer.Quest == 13682 || offer.Quest == 13788 ? RACE_HUMAN : RACE_ORC);
    if (offer.Actor == 33762)
        player.SetClass(CLASS_DEATH_KNIGHT);
    player.SetLevel(75);
    Accept(player, giver, offer.Quest);
    Require(player.GetQuestStatus(offer.Quest) == QUEST_STATUS_NONE, "The original daily requires the Black Knight and correct contact");
    player.SetRewardedQuest(13664);
    Accept(player, giver, offer.Quest);
    Require(player.GetQuestStatus(offer.Quest) == QUEST_STATUS_NONE, "The Black Knight alone cannot replace the original champion introduction");
    player.SetRewardedQuest(offer.Actor == 33759 ? EadricQuest : ScourgebaneQuest);
    Accept(player, giver, offer.Quest);
    Require(player.GetQuestStatus(offer.Quest) == QUEST_STATUS_INCOMPLETE, "The original faction contact must admit Chillmaw");
    MovePlayer(player, boss);
    boss.AI()->AttackStart(&player);
    Require(boss.isInCombat() && boss.getVictim() == &player, "The actual Chillmaw combat must start before health thresholds");

    auto advance = [&](uint32 duration)
    {
        for (uint32 time = 0; time < duration; time += 100)
        {
            boss.Update(100);
            for (Creature* rider : seats)
                rider->Update(100);
            (map.*Access(ChillmawMoveQueueTag{}))();
            Tick(player, 100);
        }
    };
    if (!original && offer.Quest == 13682)
    {
        player.DealDamage(&boss, boss.GetHealth(&player) / 3);
        advance(1500);
        Require(!vehicle->GetPassenger(2), "The first fight must genuinely drop a Bombardier before resetting");
        player.CombatStopWithPets(true);
        MovePlayer(player, giver);
        boss.AI()->EnterEvadeMode();
        for (uint32 elapsed = 0; elapsed < 10000 && !vehicle->GetPassenger(2); elapsed += 100)
        {
            boss.Update(100);
            (map.*Access(ChillmawMoveQueueTag{}))();
            std::list<Creature*> nearby;
            boss.GetCreatureListWithEntryInGrid(nearby, Rider, 40.0f);
            for (Creature* actor : nearby)
                if (!actor->IsDespawn())
                    actor->Update(100);
        }
        auto const replacement = seatedRiders();
        for (std::size_t seat = 0; seat < seats.size(); ++seat)
            Require(replacement[seat]->GetGUID() != seats[seat]->GetGUID() && seats[seat]->IsDespawn(),
                "The genuine reset must replace only the drake's previous three riders");
        seats = replacement;
        MovePlayer(player, boss);
        boss.AI()->AttackStart(&player);
        Require(boss.isInCombat() && boss.getVictim() == &player, "The reset drake must reenter actual combat");
    }
    bool const oneHit = offer.Quest == 13812;
    if (!oneHit)
        for (auto const [seat, percent] : {std::pair{2, 70u}, std::pair{1, 45u}, std::pair{0, 20u}})
        {
            uint32 const health = boss.GetHealth(&player);
            uint32 const goal = boss.GetMaxHealth(&player) * percent / 100;
            Require(health > goal, "The actual drake must survive to reach the next health threshold");
            player.DealDamage(&boss, health - goal);
            advance(1500);
            std::cout << "CASE Chillmaw health=" << uint32(boss.GetHealthPct()) << " seat " << seat
                << " occupied=" << bool(vehicle->GetPassenger(seat)) << " script=" << boss.GetScriptName() << '\n';
            if (original)
            {
                Require(vehicle->GetPassenger(seat) && !player.GetQuestObjectiveData(offer.Quest, Rider),
                    "The old first eject spell must leave its real passenger in the vehicle");
                std::cout << "EXPECTED_BROKEN 13682 Chillmaw cannot eject seat 2 at the first native threshold\n";
                return;
            }
            Require(boss.IsAlive() && !vehicle->GetPassenger(seat) && seats[seat]->IsAlive() && !seats[seat]->GetVehicle(),
                "Each real threshold must eject its original living Bombardier");
        }

    {
        ResearchPet pet(player, map);
        pet.setFaction(player.getFaction());
        pet.DealDamage(&boss, std::max(boss.GetHealth(), boss.GetHealth(&pet)));
    }
    advance(8000);
    Require(!boss.IsAlive() && player.GetQuestObjectiveData(offer.Quest, Dragon) == 1 &&
        !player.GetQuestObjectiveData(offer.Quest, Rider), "Chillmaw's real death must credit only the drake");
    uint32 killed = 0;
    for (Creature* rider : seats)
    {
        Require(rider->IsAlive() && !rider->IsDespawn() && !rider->GetVehicle(), "The real Bombardier must survive ejection and remain attackable");
        auto const ground = map.GetHeight(rider->GetPositionX(), rider->GetPositionY(), rider->GetPositionZ() + 1.0f, true, 80.0f);
        std::cout << "CASE Bombardier z=" << rider->GetPositionZ() << " ground=" << ground
            << " home=" << rider->GetHomePosition().GetPositionZ() << " flags=" << rider->GetUInt32Value(UNIT_FIELD_FLAGS) << '\n';
        Require(ground > INVALID_HEIGHT && std::abs(rider->GetPositionZ() - ground) < 3.0f &&
            !rider->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE),
            "The original Bombardier must land on ground and remain selectable");
        MovePlayer(player, *rider);
        player.DealDamage(rider, std::max(rider->GetHealth(), rider->GetHealth(&player)));
        Tick(player, 150);
        Require(!rider->IsAlive() && player.GetQuestObjectiveData(offer.Quest, Rider) == ++killed,
            "Only the actual death of each ejected rider must add its objective");
    }
    ChooseReward(player, giver, offer.Quest);
    Require(player.IsQuestDailyRewarded(offer.Quest), "The matching contact must accept the completed daily");
    std::cout << "PASS " << offer.Quest << " three real riders, drake and Bombardier deaths, correct daily reward\n";
}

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
        if (sConfigMgr->GetBoolDefault("NativeArgentChillmaw.Test", false))
        {
            bool const original = sConfigMgr->GetBoolDefault("NativeArgentChillmaw.Original", false);
            LoadChillmaw(original);
            if (original)
                CheckChillmaw(ThreatOffers[0], true);
            else
                for (auto const& offer : ThreatOffers)
                    CheckChillmaw(offer, false);
        }
        else
        {
            LoadTournament();
            CheckTournament(sConfigMgr->GetBoolDefault("NativeArgentChampionOffers.Original", false));
        }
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

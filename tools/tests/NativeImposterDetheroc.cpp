// Real deployed spawns, scaled damage, periodic teleport, native tap and death.
#define main UnusedInnFixtureMain
#include "NativeDraenorInnGuests.cpp"
#undef main
#include "AreaTriggerData.h"
#include "ConversationData.h"
#include "MapManager.h"
#include "PlayerDefines.h"
#include "SmartScriptMgr.h"
#include <fstream>

void AddSC_stormwind_city();
void AddSC_SmartScripts();

namespace
{
constexpr uint32 Imposter = 37689;
constexpr uint32 Disguise = 111307;
constexpr uint32 Revealed = 111192;
constexpr uint32 Credit = 114369;
constexpr uint32 Phase = 7434;
constexpr uint32 UpperSpawn = 11711850;
constexpr uint32 ShawSpawn = 11711851;
constexpr uint32 LegionAegis = 221754;
constexpr uint32 DemonicTeleport = 221758;
constexpr uint32 Transport = 221760;
constexpr uint32 DetherocDisplay = 71569;
constexpr uint32 ShieldWindup = 3500;
constexpr uint32 ArrivalCheckWait = 3150;

void ShadowTable(char const* name, char const* filter)
{
    std::string const table = name;
    std::string const seed = "detheroc_seed_" + table;
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + seed + " LIKE " + table).c_str());
    WorldDatabase.DirectExecute(("INSERT INTO " + seed + " SELECT * FROM " + table + " WHERE " + filter).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE " + table + " LIKE " + seed).c_str());
    auto const definition = WorldDatabase.Query(("SHOW CREATE TABLE " + table).c_str());
    Require(definition && definition->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"),
        "Expected an established temporary table before applying fixture changes");
    WorldDatabase.DirectExecute(("INSERT INTO " + table + " SELECT * FROM " + seed).c_str());
}

void LoadScope(std::filesystem::path const& released = {}, std::initializer_list<std::filesystem::path> sceneMigrations = {})
{
    auto const* candidate = std::getenv("LEGION_IMPOSTER_COURTYARD_MIGRATION");
    Require(candidate, "Missing the staged Detheroc migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("creature_template", released.empty() ? "entry IN(111307,111192,111313,111321)" :
        "entry IN(1325,1326,6946,13283,51998,86442,98100,102585,106000,106040,106075,109134,111046,111048,111049,"
        "111183,111189,111192,111248,111249,111307,111313,111321,111322)");
    ShadowTable("creature", released.empty() ? "guid IN(11711849,11711850,11711851)" :
        "guid IN(265946,265949,265957,265972,265996,272985,272999,273028,273049,378799,11711846,11711847,11711848,"
        "11711849,11711850,11711851,11711852,11711853,11711854)");
    ShadowTable("creature_text", released.empty() ? "CreatureID IN(111307,111192)" : "CreatureID IN(98100,111048,111049,111307,111192)");
    ShadowTable("smart_scripts", released.empty() ? "source_type=0 AND entryorguid IN(111307,111192,111313)" :
        "source_type=0 AND entryorguid IN(98100,111048,111049,111183,111189,111307,111192,111313)");
    ShadowTable("spell_target_position", "id IN(221088,221316,221506,221758,221760,221776)");
    ShadowTable("spell_script_names", released.empty() ? "spell_id=221311" : "spell_id IN(217003,221311,221448,221479,221481,221482,221776)");
    // The disposable snapshot predates the already released grapple registration.
    WorldDatabase.DirectExecute("INSERT IGNORE INTO spell_script_names (spell_id,ScriptName) VALUES (221311,'spell_stormwind_imposter_grapple')");
    ShadowTable("conversation_creature", released.empty() ? "entry=3183" : "entry IN(3178,3179,3180,3183,3186)");
    ShadowTable("conversation_actor", released.empty() ? "entry=3183" : "entry IN(3178,3179,3180,3183,3186)");
    ShadowTable("conversation_data", released.empty() ? "entry=3183" : "entry IN(3178,3179,3180,3183,3186)");
    ShadowTable("areatrigger_template", released.empty() ? "entry=2104" : "entry IN(2104,7520)");
    ShadowTable("areatrigger_data", released.empty() ? "entry=2104" : "entry IN(2104,7520)");
    ShadowTable("areatrigger_actions", released.empty() ? "entry=2104" : "entry IN(2104,7520)");
    ShadowTable("areatrigger_scripts", released.empty() ? "entry=2104" : "entry IN(2104,12350)");
    auto apply = [](std::filesystem::path const& path)
    {
        std::ifstream input(path);
        Require(bool(input), "Cannot open the staged Detheroc migration");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \r\n\t") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    };
    apply(candidate);
    apply(candidate);
    if (!released.empty())
    {
        ShadowTable("creature_action", "entry IN(111307,111313,111321,111322)");
        ShadowTable("conditions", "(SourceTypeOrReferenceId=18 AND SourceGroup IN(111183,111189,111249)) OR "
            "(SourceTypeOrReferenceId IN(14,15) AND SourceGroup IN(20090,20161)) OR "
            "(SourceTypeOrReferenceId=23 AND SourceGroup=1519 AND SourceEntry IN(100,101))");
        ShadowTable("npc_spellclick_spells", "npc_entry IN(111183,111189,111249)");
        ShadowTable("phase_definitions", "zoneId=1519 AND entry IN(100,101)");
        ShadowTable("creature_addon", "guid IN(265946,265972,265996,272999,273028,378799,11711849,11712101,11712102,11712104)");
        ShadowTable("creature_template_addon", "entry IN(1326,6946,13283,51998,86442,106040,106075)");
        ShadowTable("waypoint_data", "id IN(11711849,111321)");
        for (auto const* name : {"2026_12_21_99s_stormwind_imposter_grapples.sql",
            "2026_12_21_99v_stormwind_imposter_return.sql", "2026_12_21_99w_stormwind_imposter_combat.sql",
            "2026_12_22_01_stormwind_imposter_slumber.sql", "2026_12_22_02_stormwind_imposter_deadly_poison.sql",
            "2026_12_22_03_stormwind_imposter_hay_bales.sql", "2026_12_26_06_stormwind_imposter_snipers.sql",
            "2026_12_26_08_stormwind_imposter_taoshi_romano.sql"})
            apply(released / name);
        for (auto const& migration : sceneMigrations)
            if (!migration.empty())
            {
                apply(migration);
                apply(migration);
            }
    }
    auto const rows = WorldDatabase.Query("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=111307 AND source_type=0 "
        "AND ((id=2 AND action_type=3) OR (id=4 AND action_type=33))");
    Require(rows && !rows->Fetch()[0].GetUInt32(), "The old template or unqualified death action survived");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    AddSC_stormwind_city();
    sScriptMgr->SwapScriptContext(true);
    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    sSpellMgr->LoadSpellTargetPositions();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::AreaTrigger, 100000);
    sAreaTriggerDataStore->LoadAreaTriggerActionsAndData();
    sAreaTriggerDataStore->LoadAreaTriggerScripts();
    sConversationDataStore->LoadConversationData();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    if (!released.empty())
    {
        sObjectMgr->LoadEquipmentTemplates();
        sObjectMgr->LoadCreatureActionData();
        sObjectMgr->LoadCreatureTemplateAddons();
    }
    sObjectMgr->LoadCreatures();
    if (!released.empty())
        sObjectMgr->LoadCreatureAddons();
}

struct RolePlayer final : NativePlayer
{
    RolePlayer(WorldSession& session, Map& map, uint32 low, Position const& start, uint8 race)
        : NativePlayer(&session, map, low, start)
    {
        SetRace(race);
        SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
        setFactionForRace(race);
        SetLevel(100);
        InitDisplayIds();
        GetMotionMaster()->Initialize();
        SetPhaseId({Phase}, false);
        SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        session.SetMap(&map);
    }

    ~RolePlayer() override
    {
        for (uint16 slot = 0; slot < PLAYER_SLOTS_COUNT; ++slot)
            if (Item* item = GetItemByPos(INVENTORY_SLOT_BAG_0, slot); item && item->IsInWorld())
                item->RemoveFromWorld();
        GetSession()->SetPlayer(nullptr);
    }

    void Accept(bool staged)
    {
        Quest const* quest = sQuestDataStore->GetQuestTemplate(Imposter);
        Require(quest, "The original Imposter quest is missing");
        AddQuest(quest, nullptr);
        if (staged)
        {
            KilledMonsterCredit(111189);
            KilledMonsterCredit(111190);
        }
    }

    void Move(Position const& position)
    {
        GetMap()->PlayerRelocation(this, position.GetPositionX(), position.GetPositionY(),
            position.GetPositionZ(), position.GetOrientation());
    }
};

struct ScopedParty
{
    explicit ScopedParty(std::initializer_list<Player*> players) : Members(players)
    {
        Party.*Access(InnGroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(361458, 0);
        for (auto* member : Members)
        {
            member->SetGroup(&Party, 0);
            Group::MemberSlot slot;
            slot.Guid = member->GetGUID();
            slot.Class = member->getClass();
            const_cast<Group::MemberSlotList&>(Party.GetMemberSlots()).push_back(slot);
        }
    }

    ~ScopedParty()
    {
        for (auto* member : Members)
            member->SetGroup(nullptr);
    }

    Group Party;
    std::vector<Player*> Members;
};

void Pump(Creature& actor, uint32 milliseconds)
{
    for (uint32 step = 0; step < milliseconds; step += 50)
    {
        actor.Unit::Update(50);
        actor.AI()->UpdateAI(50);
        actor.GetMap()->MoveAllCreaturesInMoveList();
    }
}

enum class Finisher { Player, Pet, Guardian };

void CheckDefeat(uint8 race, Finisher finisher)
{
    Map map(0, 0, 0, DIFFICULTY_NONE);
    map.LoadGrid(-8729.74f, 309.946f);
    map.LoadGrid(-8702.96f, 314.622f);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, Disguise, UpperSpawn));
    auto* shaw = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(0, 111313, ShawSpawn));
    Require(actor && actor->IsAlive() && actor->AI() && shaw && actor->HasPhaseId(Phase),
        "The original scoped Stormwind actors did not load");
    Position const origin = actor->GetPosition();
    Position const shawOrigin = shaw->GetHomePosition();
    uint32 const disguiseDisplay = actor->GetNativeDisplayId();
    Require(disguiseDisplay && disguiseDisplay != DetherocDisplay, "The disguised actor did not load his own display");
    WorldSession playerSession(0, "Detheroc fixture owner", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession memberSession(0, "Detheroc fixture member", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    WorldSession visitorSession(0, "Detheroc fixture visitor", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    RolePlayer player(playerSession, map, 361458, actor->GetNearPosition(1.0f, 0), race);
    RolePlayer member(memberSession, map, 361459, actor->GetNearPosition(2.0f, 0), race);
    RolePlayer visitor(visitorSession, map, 361460, actor->GetNearPosition(3.0f, 0), race);
    auto const maximum = actor->GetMaxHealth();
    Require(actor->getLevel() == 110 && maximum > 1, "The live disguise's combat stats are unavailable");
    Require(player.DealDamage(actor, 100, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0,
        "An unaccepted player could damage the actor");
    player.Accept(false);
    Require(player.DealDamage(actor, 100, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0,
        "The fight accepted an attempt without the grapple and courtyard");
    player.KilledMonsterCredit(111189);
    player.KilledMonsterCredit(111190);
    member.Accept(true);
    visitor.Accept(true);
    Require(player.GetQuestObjectiveData(Imposter, 111190) == 1, "Native prerequisite credit was not recorded");
    player.SetPhaseId({1}, false);
    Require(player.DealDamage(actor, 100, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0,
        "The fight accepted the correct quest in a foreign phase");
    player.SetPhaseId({Phase}, false);
    if (finisher == Finisher::Player)
        member.SetPhaseId({1}, false);

    ScopedParty party({&player, &member});
    if (finisher == Finisher::Player)
    {
        for (bool afterWindup : {false, true})
        {
            Require(player.Attack(actor, true), "Cannot start the abandon-and-retry attempt");
            actor->AI()->AttackStart(&player);
            player.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            Pump(*actor, 50);
            Require(actor->HasAura(LegionAegis) && actor->GetAreaObject(LegionAegis) && !actor->HasAura(DemonicTeleport),
                "The abandoned attempt never published the native shield");
            if (afterWindup)
            {
                Pump(*actor, ShieldWindup);
                Require(actor->HasAura(DemonicTeleport) && actor->GetDisplayId() == DetherocDisplay &&
                    actor->GetNativeDisplayId() == disguiseDisplay && actor->GetEntry() == Disguise && actor->GetExactDist(&origin) < 1.f,
                    "Native preparation did not show Detheroc upstairs before moving or switching the combat entry");
            }
            player.RemoveActiveQuest(Imposter);
            Pump(*actor, ArrivalCheckWait);
            Require(!actor->HasAura(LegionAegis) && !actor->GetAreaObject(LegionAegis) &&
                !actor->HasAura(DemonicTeleport) && !actor->HasAura(Transport) &&
                actor->GetEntry() == Disguise && actor->GetDisplayId() == disguiseDisplay &&
                actor->GetExactDist(&origin) < 1.f && actor->IsFullHealth(),
                "Abandonment left the shield, defeated disguise, stale cast or displaced actor in the barracks");
            player.Accept(true);
        }
    }

    Require(player.Attack(actor, true), "The eligible Rogue could not engage the original disguised actor");
    actor->AI()->AttackStart(&player);
    player.DealDamage(actor, 100, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Pump(*actor, 50);
    Require(actor->GetEntry() == Disguise && actor->GetDisplayId() == disguiseDisplay &&
        !actor->HasAura(DemonicTeleport) && actor->GetHealth() > actor->CountPctFromMaxHealth(70),
        "A hit above the reveal boundary started the transition");
    player.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    uint64 const atReveal = actor->GetHealth();
    Require(actor->IsAlive() && actor->GetEntry() == Disguise && atReveal == actor->CountPctFromMaxHealth(70) &&
        !player.GetQuestObjectiveData(Imposter, Credit), "Opening burst skipped the actual transformation");
    Pump(*actor, 50);
    Require(actor->HasAura(LegionAegis) && actor->GetAreaObject(LegionAegis) && !actor->HasAura(DemonicTeleport),
        "The native shield was not the first part of the reveal");
    Pump(*actor, 1500);
    Require(actor->GetEntry() == Disguise && actor->GetDisplayId() == disguiseDisplay && !actor->HasAura(DemonicTeleport) &&
        player.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0 &&
        actor->GetHealth() == atReveal && !player.GetQuestObjectiveData(Imposter, Credit),
        "A hit during the shield windup damaged the actor or advanced the transition");
    Pump(*actor, ShieldWindup - 1500);
    Require(actor->HasAura(DemonicTeleport) && actor->GetDisplayId() == DetherocDisplay &&
        actor->GetNativeDisplayId() == disguiseDisplay && actor->GetEntry() == Disguise && actor->GetExactDist(&origin) < 1.f,
        "The native preparatory display did not precede the real lower-floor transition");
    player.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    Require(actor->GetHealth() == atReveal && actor->IsAlive() && !player.GetQuestObjectiveData(Imposter, Credit),
        "The native transition admitted a lethal hit or early credit");
    Pump(*actor, ArrivalCheckWait);
    auto const* landing = sSpellMgr->GetSpellTargetPosition(Transport);
    Require(landing && actor->GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 0.75f &&
        actor->GetEntry() == Revealed && actor->GetNativeDisplayId() == DetherocDisplay && actor->GetDisplayId() == DetherocDisplay &&
        actor->getFaction() == 2074 && !actor->HasAura(LegionAegis) && !actor->GetAreaObject(LegionAegis) &&
        actor->GetHealth() == atReveal && actor->GetMaxHealth() == maximum && actor->isInCombat() &&
        actor->IsDamageEnoughForLootingAndReward() && actor->GetLootRecipient() == &player,
        "Real transport did not retain the hostile actor, health, combat, and tap");
    Require(shaw->GetExactDist(landing->target_X - 1.0f, landing->target_Y + 1.0f, landing->target_Z) < 0.75f &&
        shaw->GetExactDist(&shawOrigin) > 5.0f, "The existing friendly Shaw did not follow to the real lower floor");

    if (finisher == Finisher::Player)
    {
        player.RemoveActiveQuest(Imposter);
        Pump(*actor, 50);
        Require(actor->IsInEvadeMode() &&
            visitor.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false) == 0 &&
            actor->IsAlive() && !visitor.GetQuestObjectiveData(Imposter, Credit),
            "An eligible bystander's delayed hit killed or credited the resetting encounter");
        visitor.SetPhaseId({1}, false);
        Pump(*actor, 12000);
        std::cout << "Evade reset: entry=" << actor->GetEntry() << " distance=" << actor->GetExactDist(&origin)
            << " Shaw distance=" << shaw->GetExactDist(&shawOrigin) << " evading=" << actor->IsInEvadeMode()
            << " health=" << actor->GetHealth() << '/' << actor->GetMaxHealth() << '\n';
        Require(!actor->IsInEvadeMode() && !actor->isInCombat() && actor->GetExactDist(&origin) < 1.f &&
            actor->IsFullHealth() && actor->GetEntry() == Disguise && shaw->GetExactDist(&shawOrigin) < 1.f &&
            !actor->HasAura(LegionAegis) && !actor->GetAreaObject(LegionAegis) &&
            !actor->HasAura(DemonicTeleport) && !actor->HasAura(Transport) && !actor->GetLootRecipient(),
            "After the lower-floor fight evaded, the original disguise, Shaw or tap did not reset");

        visitor.SetPhaseId({Phase}, false);
        player.Accept(true);
        Require(player.Attack(actor, true), "Cannot pull again after the lower-floor fight evaded");
        actor->AI()->AttackStart(&player);
        player.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        Pump(*actor, 50 + ShieldWindup);
        Require(actor->HasAura(DemonicTeleport), "The retry did not begin its native preparation aura");

        if (std::getenv("LEGION_IMPOSTER_REJECT_TRANSFER"))
        {
            // Force just the native teleport effect's in-flight rejection during the periodic cast.
            actor->AddUnitState(UNIT_STATE_IN_FLIGHT);
            bool castObserved = false;
            for (unsigned elapsed = 0; elapsed < 3100; elapsed += 50)
            {
                Pump(*actor, 50);
                castObserved |= actor->HasAura(Transport);
            }
            actor->ClearUnitState(UNIT_STATE_IN_FLIGHT);
            Require(castObserved && actor->GetEntry() == Disguise && actor->GetDisplayId() == disguiseDisplay && actor->GetExactDist(&origin) < 1.f &&
                !player.GetQuestObjectiveData(Imposter, Credit), "The native spell did not reach its refused teleport case");
            Pump(*actor, 3000);
            Require(!actor->IsInEvadeMode() && !actor->isInCombat() && actor->IsFullHealth() &&
                !actor->HasAura(LegionAegis) && !actor->GetAreaObject(LegionAegis) &&
                !actor->HasAura(DemonicTeleport) && !actor->HasAura(Transport) && !actor->GetLootRecipient() &&
                shaw->GetExactDist(&shawOrigin) < 1.f,
                "A refused teleport left the fight stuck or moved the friendly Shaw");

            Require(player.Attack(actor, true), "Cannot pull again after native teleport refusal");
            actor->AI()->AttackStart(&player);
            player.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            Pump(*actor, 50 + ShieldWindup);
            std::cout << "PASS refused native transfer left the disguise ready for another attempt\n";
        }
        Pump(*actor, ArrivalCheckWait);
        Require(actor->GetEntry() == Revealed && actor->GetLootRecipient() == &player &&
            actor->GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 0.75f,
            "The next ordinary attempt could not complete its native reveal");
        std::cout << "PASS abandon after reveal and full retry\n";
    }

    player.Move(actor->GetNearPosition(1.0f, 0));
    member.Move(actor->GetNearPosition(2.0f, 0));
    visitor.Move(actor->GetNearPosition(3.0f, 0));
    if (finisher == Finisher::Pet)
    {
        DungeonPet pet(member, map);
        pet.SetPhaseId({Phase}, false);
        pet.*Access(InnPetControlTag{}) = true;
        pet.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else if (finisher == Finisher::Guardian)
    {
        DungeonGuardian guardian(member, map);
        guardian.SetPhaseId({Phase}, false);
        guardian.*Access(InnPetControlTag{}) = true;
        guardian.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }
    else
        player.DealDamage(actor, uint32(maximum), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

    Require(!actor->IsAlive() && player.GetQuestObjectiveData(Imposter, Credit) == 1 &&
        member.GetQuestObjectiveData(Imposter, Credit) == unsigned(finisher != Finisher::Player) &&
        !visitor.GetQuestObjectiveData(Imposter, Credit),
        "Actual death did not credit exactly the eligible tap group");
    actor->AI()->JustDied(&player);
    Require(player.GetQuestObjectiveData(Imposter, Credit) == 1 && !visitor.GetQuestObjectiveData(Imposter, Credit),
        "A repeated death event duplicated or leaked native credit");
    Require(origin.GetPositionZ() - actor->GetPositionZ() > 5.0f, "The corpse did not remain downstairs");
    std::cout << "PASS actual Detheroc transformation, preserved health and tap, and "
        << (finisher == Finisher::Pet ? "pet/group" : finisher == Finisher::Guardian ? "guardian/group" : "player/foreign phase")
        << " death credit\n";
}

void InitializePrivateImposterFixture(int argc, char** argv)
{
    auto const* config = std::getenv("LEGION_DIALOGUE_CONFIG");
    Require(config, "The private Imposter config is missing");
    std::string error;
    Require(sConfigMgr->LoadInitial(config, {}, error), "Could not read the private Imposter config");
    for (auto const* key : {"WorldDatabaseInfo","HotfixDatabaseInfo","CharacterDatabaseInfo","LoginDatabaseInfo"})
    {
        std::string const info = sConfigMgr->GetStringDefault(key, "");
        auto const delimiter = info.find(';', 10);
        Require(info.starts_with("127.0.0.1;") && delimiter != info.npos && info.substr(10, delimiter - 10) != "3306",
            "The world, hotfix, character and auth databases must use the private fixture port");
    }
    InitializeDungeon(argc, argv);
    Require(sObjectMgr->LoadTrinityStrings(), "Native system messages did not load");
    auto fixture = CharacterDatabase.Query("SELECT DATABASE()");
    Require(fixture && fixture->Fetch()[0].GetString() == "fixture_char", "Use an isolated character schema");
    auto const worldIdentity = WorldDatabase.Query("SELECT @@port,@@datadir");
    auto const characterIdentity = CharacterDatabase.Query("SELECT @@port,@@datadir");
    Require(worldIdentity && characterIdentity && worldIdentity->Fetch()[0].GetUInt32() != 3306 &&
        worldIdentity->Fetch()[0].GetUInt32() == characterIdentity->Fetch()[0].GetUInt32() &&
        worldIdentity->Fetch()[1].GetString() == characterIdentity->Fetch()[1].GetString(),
        "The world schema and disposable character fixture must share the same private database process");
}
}

#ifndef IMPOSTER_DETHEROC_NATIVE_SUPPORT_ONLY
int main(int argc, char** argv)
{
    int result = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        LoadScope();
        sWorld->setFloatConfig(CONFIG_GROUP_XP_DISTANCE, 100.f);
        ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
        HashMapHolder<Conversation>::SetSize(20000);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        CheckDefeat(RACE_HUMAN, Finisher::Player);
        CheckDefeat(RACE_ORC, Finisher::Pet);
        CheckDefeat(RACE_HUMAN, Finisher::Guardian);
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; result = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close();
    LoginDatabase.Close();
    WorldDatabase.Close();
    HotfixDatabase.Close();
    MySQL::Library_End();
    return result;
}
#endif

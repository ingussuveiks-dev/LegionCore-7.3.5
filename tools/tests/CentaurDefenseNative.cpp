#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "CreatureTextMgr.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"

void AddSC_the_barrens();

namespace
{
constexpr uint32 Defense = 13995;
constexpr uint32 Gorgal = 34634;
constexpr uint32 GorgalSpawn = 87547;
constexpr uint32 Kurak = 34635;
constexpr uint32 Kolkar = 3272;
constexpr uint32 Banner = 195148;

struct Defender : Creature
{
    Defender() : Creature(false) { }
    ~Defender()
    {
        CombatStop(true);
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<Creature*>(this), false);
        ResetMap();
    }
};

struct DefenseGroup : Group
{
    DefenseGroup()
    {
        this->*Access(GroupGuidTag{}) = ObjectGuid::Create<HighGuid::Party>(1002, 0);
        sGroupMgr->AddGroup(this);
    }

    ~DefenseGroup() { sGroupMgr->RemoveGroup(this); }
};

struct DefensePet : LootPet
{
    DefensePet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

Quest const* LoadDefense()
{
    auto row = WorldDatabase.Query(
#include "NativeCentaurDefense.inc"
    );
    Require(row && row->GetRowCount() == 1, "Missing the defense quest");
    auto* quest = new Quest(row->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(45089);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    quests[quest->GetQuestId()] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->GetQuestId(), quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=13995");
    Require(objective && objective->GetRowCount() == 1, "Missing the sole native defense objective");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    Require(quest->GetObjectives().front().ObjectID == Kurak && quest->GetObjectives().front().Amount == 1,
        "Unexpected native defense objective");

    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    auto& lootTable = LootTemplates_Creature.*Access(LootTableNameTag{});
    auto const originalLootTable = lootTable;
    lootTable += " WHERE Entry=34635";
    auto const lootRows = (LootTemplates_Creature.*Access(LoadLootTableTag{}))();
    lootTable = originalLootTable;
    Require(lootRows && LootTemplates_Creature.HaveLootFor(Kurak), "Native Kurak loot did not load");
    sObjectMgr->LoadPlayerInfo();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellThreats();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=87547");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN (3272,34634,34635)) OR (source_type=9 AND entryorguid IN (3463400,3463401))");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN (34634,34635)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE waypoints AS SELECT * FROM legion_world.waypoints WHERE entry=34634");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry=195148");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameObjectTemplate();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartWaypointMgr->LoadFromDB();
    sSmartScriptMgr->LoadSmartAIFromDB();
    auto* path = sSmartWaypointMgr->GetPath(Gorgal);
    Require(path && path->size() == 5, "The five native waypoints changed");
    return quest;
}

std::vector<Creature*> Attackers(Creature& gorgal, uint32 entry)
{
    std::list<Creature*> nearby;
    gorgal.GetCreatureListWithEntryInGrid(nearby, entry, 60.0f);
    std::vector<Creature*> living;
    for (Creature* creature : nearby)
        if (auto* summon = creature->ToTempSummon(); summon && summon->GetSummonerGUID() == gorgal.GetGUID() &&
            summon->IsAlive() && !summon->IsDespawn())
            living.push_back(summon);
    return living;
}

void CheckDefense(Quest const* quest)
{
    auto spawn = sObjectMgr->GetCreatureData(GorgalSpawn);
    Require(spawn, "Missing Gorgal's registered placement");
    sObjectMgr->RemoveCreatureFromGrid(GorgalSpawn, spawn);
    Map map(1, 300, 0, DIFFICULTY_NONE);
    map.LoadGrid(spawn->posX, spawn->posY);
    Defender gorgal;
    Require(gorgal.LoadCreatureFromDB(GorgalSpawn, &map, true), "Could not load Gorgal");
    auto* ai = CAST_AI(SmartAI, gorgal.AI());
    Require(ai && gorgal.GetMaxHealth() > 0, "Gorgal's actual SmartAI or scaling did not load");
    std::cout << "CASE Gorgal loaded" << std::endl;
    auto const session = [] { return new WorldSession(0, "Centaur native probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {}); };
    Position const start = gorgal.GetPosition();
    Position const stand = gorgal.GetNearPosition(2.0f, 0.0f);
    DefenseGroup party;
    LootPlayer owner(session(), map, 1399501, stand), member(session(), map, 1399502, stand),
        bystander(session(), map, 1399503, stand), distant(session(), map, 1399504, stand);
    for (auto* player : {&owner, &member, &bystander, &distant})
    {
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);
        player->setFactionForRace(RACE_ORC);
        player->SetLevel(14);
        player->InitDisplayIds();
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
        if (player != &bystander)
        {
            Group::MemberSlot slot;
            slot.Guid = player->GetGUID();
            slot.Class = player->getClass();
            const_cast<Group::MemberSlotList&>(party.GetMemberSlots()).push_back(slot);
            player->SetGroup(&party, 0);
        }
    }
    map.PlayerRelocation(&distant, stand.GetPositionX(), stand.GetPositionY() + 175.0f, stand.GetPositionZ(), 0.0f);

    auto advance = [&](uint32 diff)
    {
        // Each enabled timed row sees the current update's diff. Keep ticks
        // small enough that one update cannot consume the next wave's delay.
        while (diff)
        {
            uint32 const step = std::min(diff, 100u);
            ai->UpdateAI(step);
            map.RemoveAllObjectsInRemoveList();
            diff -= step;
        }
    };
    auto const giver = [&] { return gorgal.HasFlag(UNIT_FIELD_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER); };
    auto const accepted = [&](Player& player) { player.AddQuestAndCheckCompletion(quest, nullptr); };
    auto const abandon = [&](Player& player)
    {
        player.SetQuestSlot(player.FindQuestSlot(Defense), 0);
        player.RemoveActiveQuest(Defense);
    };
    auto const incomplete = [&](Player& player)
    {
        return player.GetQuestStatus(Defense) == QUEST_STATUS_INCOMPLETE && !player.CanRewardQuest(quest, false);
    };
    auto const respawn = [&]
    {
        gorgal.RemoveCorpse(false);
        gorgal.Respawn();
        gorgal.Update(1);
        map.MoveAllCreaturesInMoveList();
        Require(gorgal.IsAlive() && giver() && gorgal.GetExactDist(&start) < 2.0f, "Gorgal did not restore the starting questgiver");
        map.PlayerRelocation(&owner, stand.GetPositionX(), stand.GetPositionY(), stand.GetPositionZ(), 0.0f);
    };
    auto const startPath = [&]
    {
        advance(1);
        advance(1001);
        Require(!giver() && ai->HasEscortState(SMART_ESCORT_ESCORTING) && ai->GetScript()->GetPathId() == Gorgal,
            "Accepted quest did not run the authored escort");
    };
    auto const reach = [&](uint32 point, bool tick)
    {
        // Drive the server's actual waypoint callback for each authored point.
        auto* path = sSmartWaypointMgr->GetPath(Gorgal);
        auto const* wp = path->at(point);
        map.CreatureRelocation(&gorgal, wp->x, wp->y, wp->z, start.GetOrientation());
        map.MoveAllCreaturesInMoveList();
        map.PlayerRelocation(&owner, wp->x + 1.0f, wp->y, wp->z, stand.GetOrientation());
        map.PlayerRelocation(&member, wp->x + 2.0f, wp->y, wp->z, stand.GetOrientation());
        ai->MovementInform(POINT_MOTION_TYPE, point);
        if (tick)
            advance(1);
    };
    auto const hills = [&]
    {
        for (uint32 point = 1; point <= 5; ++point)
        {
            Require(ai->HasEscortState(SMART_ESCORT_ESCORTING), "Escort ended before consuming the actual fifth waypoint");
            reach(point, true);
        }
        Require(!ai->HasEscortState(SMART_ESCORT_ESCORTING) && gorgal.FindNearestGameObject(Banner, 10.0f),
            "The fifth point did not plant the actual Horde banner");
    };
    auto const summonBoss = [&]
    {
        advance(2001);
        advance(1);
        Require(Attackers(gorgal, Kolkar).size() == 2 && Attackers(gorgal, Kurak).empty(), "Wrong native first wave");
        for (size_t count : {4u, 6u})
        {
            advance(25001);
            advance(1);
            Require(Attackers(gorgal, Kolkar).size() == count && Attackers(gorgal, Kurak).empty(), "Wrong later Kolkar wave");
        }
        advance(25001);
        advance(100);
        auto bosses = Attackers(gorgal, Kurak);
        Require(bosses.size() == 1 && bosses.front()->GetMaxHealth() > 0, "Missing the actual timed Kurak summon");
        Require(gorgal.IsVisible() && !gorgal.IsDespawn() && gorgal.IsAlive(), "Gorgal disappeared while Kurak was alive");
        return bosses.front();
    };

    ai->sGossipHello(&owner);
    advance(5000);
    Require(giver(), "Conversation without the quest consumed Gorgal");
    for (auto* player : {&owner, &member, &bystander, &distant})
        accepted(*player);
    ai->sQuestAccept(&owner, quest);
    startPath();
    std::cout << "CASE Native escort started" << std::endl;
    hills();
    std::cout << "CASE Native banner planted" << std::endl;
    Creature* boss = summonBoss();
    Require(boss->getVictim() == &gorgal && incomplete(owner), "Kurak did not engage Gorgal or gave early credit");
    ai->SetData(1, 1);
    ai->SummonedCreatureDies(boss, &owner);
    advance(2001);
    Require(!gorgal.IsDespawn() && incomplete(owner), "Untrusted DATA or a live boss callback caused departure");

    DefensePet pet(owner, map);
    auto const killBoss = [&](Unit& killer, Creature* target)
    {
        killer.DealDamage(target, std::numeric_limits<uint32>::max());
        Require(!target->IsAlive(), "The scaled one-hit test did not kill Kurak");
        for (auto* player : {&owner, &member, &bystander, &distant})
            Tick(*player, 150);
    };
    killBoss(pet, boss);
    Require(owner.CanRewardQuest(quest, false) && member.CanRewardQuest(quest, false) && incomplete(bystander) && incomplete(distant),
        "The real pet kill did not give native owner/group credit or leaked to another player");
    ai->SummonedCreatureDies(boss, &pet);
    advance(1999);
    Require(gorgal.IsAlive(), "Gorgal skipped the brief victory interval");
    advance(1);
    Require(gorgal.IsDespawn() && Attackers(gorgal, Kolkar).empty() && !boss->IsDespawn(),
        "Actual victory did not release Gorgal and the live waves while preserving Kurak's corpse");
    std::cout << "CASE Native pet and eligible group credit with victory cleanup" << std::endl;

    respawn();
    abandon(owner);
    accepted(owner);
    ai->sQuestAccept(&owner, quest);
    startPath();
    for (uint32 point = 1; point < 5; ++point)
        reach(point, true);
    reach(5, false);
    abandon(owner);
    accepted(owner);
    advance(1);
    advance(30000);
    Require(Attackers(gorgal, Kolkar).empty() && incomplete(owner), "A canceled last waypoint produced a fresh wave");

    respawn();
    ai->sGossipHello(&owner);
    startPath();
    advance(1);
    Require(ai->HasEscortState(SMART_ESCORT_ESCORTING), "Retry consumed the previous path's completion");
    hills();
    boss = summonBoss();
    boss->ToTempSummon()->UnSummon();
    advance(1);
    Require(gorgal.IsDespawn() && Attackers(gorgal, Kolkar).empty() && incomplete(owner),
        "A missing Kurak produced credit or left the actors around");

    respawn();
    ai->sGossipHello(&owner);
    startPath();
    hills();
    boss = summonBoss();
    boss->Kill(&gorgal);
    advance(1);
    Require(owner.GetQuestStatus(Defense) == QUEST_STATUS_FAILED && Attackers(gorgal, Kurak).empty() && Attackers(gorgal, Kolkar).empty(),
        "An actual Gorgal death did not fail the owner's defense and clear the attackers");

    respawn();
    abandon(owner);
    accepted(owner);
    ai->sQuestAccept(&owner, quest);
    startPath();
    hills();
    boss = summonBoss();
    killBoss(owner, boss);
    owner.Kill(boss, false);
    Tick(owner, 150);
    Require(owner.GetQuestObjectiveData(Defense, Kurak) == 1 && owner.CanRewardQuest(quest, false),
        "Player final blow or repeated kill changed the native single objective");
    advance(2000);
    Require(gorgal.IsDespawn() && Attackers(gorgal, Kolkar).empty(), "Player victory did not clean up the live waves");

    std::cout << "PASS native Gorgal admission, five waypoint callbacks, banner, three waves, Kurak spawn and authentic victory yield.\n";
    std::cout << "PASS native pet/group kill admission, stale path, talk retry, missing Kurak and actual Gorgal death.\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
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
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1, {}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1, {}}});
        if (sObjectMgr->GetScriptId("npc_gorgal_centaur_defense"))
        {
            sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
            AddSC_the_barrens();
            sScriptMgr->SwapScriptContext(true);
        }
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(32);
        GameTime::UpdateGameTimers();
        CheckDefense(LoadDefense());
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 1;
    }
}

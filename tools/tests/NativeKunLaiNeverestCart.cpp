#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MoveSpline.h"
#include "TemporarySummon.h"
#include <fstream>

void AddSC_kun_lai_neverest_cart();

namespace
{
constexpr uint32 MapId = 870, QuestId = 30487, Starter = 59696, Launcher = 60094, Cart = 60001, Receiver = 60175;
constexpr uint32 Boarding = 60094, Arrival = 60022, Attacker = 60138, Yeti = 59694;
constexpr uint64 StarterSpawn = 213827, LauncherSpawn = 202612185, ReceiverSpawn = 202612186;

void LoadNeverest()
{
    CharacterDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    CharacterDatabase.Execute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (auto statement : {
        "CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template",
        "CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=213827",
        "ALTER TABLE creature ADD PRIMARY KEY(guid)",
        "CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(30487,30683,30684)",
        "CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(30487,30683,30684)",
        "CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(60001,60094)",
        "CREATE TEMPORARY TABLE vehicle_template_accessory SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura IN(60001,60094)",
        "CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=18 AND SourceEntry=60094) OR (SourceTypeOrReferenceId=13 AND SourceEntry=115660)",
        "ALTER TABLE conditions ADD PRIMARY KEY(SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3)",
        "CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id=120741",
        "ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)",
        "CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE ID=120741",
        "ALTER TABLE spell_target_position ADD PRIMARY KEY(ID)"})
        WorldDatabase.DirectExecute(statement);

    char const* path = std::getenv("LEGION_NEVERREST_UPDATE");
    Require(path, "Missing staged Neverest cart migration");
    for (uint8 pass = 0; pass < 2; ++pass)
    {
        std::ifstream update(path);
        Require(bool(update), "Unreadable Neverest cart migration");
        for (std::string statement; std::getline(update, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    std::string query =
#include "NativeAshranReportingQuests.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(30487,30683,30684)");
    LoadBarrensQuests(query.c_str(), 3);
    sObjectMgr->LoadScriptNames();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_kun_lai_neverest_cart();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadCreatureScalingData();
    sObjectMgr->LoadCreatureDifficultyStat();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    auto* vmap = static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap->InitializeThreadUnsafe({{MapId, {}}});
    vmap->GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, ReceiverSpawn + 1);
    sObjectMgr->LoadCreatures();
}

void CartTick(LootPlayer& player, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        for (auto entry : {Cart, 62105u, 59697u, Attacker, Yeti})
        {
            auto const owned = *player.GetSummonList(entry);
            for (auto const& guid : owned)
                if (auto* creature = player.GetMap()->GetCreature(guid); creature && !creature->IsDespawn())
                    creature->Update(100);
        }
        player.GetMap()->MoveAllCreaturesInMoveList();
        player.GetMap()->RemoveAllObjectsInRemoveList();
    }
}

void Click(LootPlayer& player, Creature& launcher)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = launcher.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

void Route(uint8 race, bool leave)
{
    Map map(MapId, 0, 0, DIFFICULTY_NONE);
    auto* starter = Spawn(map, Starter, StarterSpawn);
    auto* launcher = Spawn(map, Launcher, LauncherSpawn);
    auto* receiver = Spawn(map, Receiver, ReceiverSpawn);
    Require(starter && launcher && receiver, "Missing actual Cloverleaf, Ji-Lu's Cart or Lucky Bluestring");
    LootPlayer traveler(KeepSession(map, "Neverest passenger"), map, 3048700 + race, starter->GetPosition());
    LootPlayer visitor(KeepSession(map, "Neverest visitor"), map, 3048710 + race, launcher->GetPosition());
    for (auto* player : {&traveler, &visitor})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(89);
        player->SetUInt32Value(PLAYER_FIELD_NEXT_LEVEL_XP, sObjectMgr->GetXPForLevel(player->getLevel()));
    }
    Click(visitor, *launcher);
    Require(!Owned(visitor, Cart), "The cart accepted a passenger without the quest");
    Accept(traveler, *starter, QuestId);
    Require(traveler.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Cloverleaf did not offer the original escort");
    Move(traveler, launcher->GetPosition());
    traveler.UpdateZone(traveler.GetZoneId(), traveler.GetAreaId());
    Click(traveler, *launcher);
    std::cout << "SITE click flags=" << launcher->GetUInt32Value(UNIT_FIELD_NPC_FLAGS) << " distance=" << traveler.GetExactDist(launcher)
        << " active=" << traveler.IsActiveQuest(QuestId) << " LOS=" << traveler.IsWithinLOSInMap(launcher) << " cart=" << bool(Owned(traveler, Cart)) << '\n';
    CartTick(traveler, 1200);
    auto* cart = Owned(traveler, Cart);
    std::cout << "SITE after click cart=" << bool(cart) << " vehicle=" << bool(traveler.GetVehicleBase()) << " boarding=" <<
        traveler.GetQuestObjectiveData(QuestId, Boarding) << " arrival=" << traveler.GetQuestObjectiveData(QuestId, Arrival) << '\n';
    Require(cart && traveler.GetVehicleBase() == cart && !visitor.canSeeOrDetect(cart) &&
        traveler.GetQuestObjectiveData(QuestId, Boarding) == 1 && traveler.GetQuestObjectiveData(QuestId, Arrival) == 0,
        "The real spellclick did not board the private cart and credit the actual seat");

    if (leave)
    {
        traveler.ExitVehicle();
        CartTick(traveler, 1000);
        Require(!Owned(traveler, Cart) && !traveler.GetVehicle() && !traveler.GetQuestObjectiveData(QuestId, Arrival),
            "Leaving the cart earned arrival or left an active vehicle");
        Move(traveler, launcher->GetPosition());
        auto const* clickSpell = sSpellMgr->GetSpellInfo(120741);
        for (uint32 elapsed = 0; elapsed < 3000 && (traveler.HasSpellCooldown(120741) ||
            traveler.GetGlobalCooldownMgr().HasGlobalCooldown(clickSpell)); elapsed += 50)
        {
            Sleep(50);
            GameTime::UpdateGameTimers();
        }
        Click(traveler, *launcher);
        CartTick(traveler, 1200);
        std::cout << "SITE retry vehicle=" << bool(traveler.GetVehicle()) << " alive=" << traveler.IsAlive() <<
            " combat=" << traveler.isInCombat() << " mounted=" << traveler.IsMounted() <<
            " cart list=" << traveler.GetSummonList(Cart)->size() << '\n';
        Require(traveler.GetVehicleBase() && traveler.GetVehicleBase() == Owned(traveler, Cart), "Ji-Lu's cart could not retry the active ride");
    }

    bool sawAttacker = false, sawYeti = false;
    for (uint32 elapsed = 0; elapsed < 170000 && traveler.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; elapsed += 100)
    {
        CartTick(traveler, 100);
        sawAttacker |= Owned(traveler, Attacker) != nullptr;
        sawYeti |= Owned(traveler, Yeti) != nullptr;
        if (elapsed % 20000 == 0)
            if (auto* moving = Owned(traveler, Cart))
                std::cout << "SITE moving t=" << elapsed << " idx=" << moving->movespline->currentPathIdx() << " x=" <<
                    moving->GetPositionX() << " y=" << moving->GetPositionY() << " z=" << moving->GetPositionZ() <<
                    " health=" << moving->GetHealth() << '/' << moving->GetMaxHealth() << '\n';
    }
    std::cout << "SITE finish hozen=" << sawAttacker << " yeti=" << sawYeti << " status=" << traveler.GetQuestStatus(QuestId) <<
        " arrived=" << traveler.GetQuestObjectiveData(QuestId, Arrival) << " vehicle=" << bool(traveler.GetVehicle()) <<
        " position=" << traveler.GetPositionX() << '/' << traveler.GetPositionY() << '/' << traveler.GetPositionZ() <<
        " distance=" << traveler.GetExactDist(receiver) << '\n';
    Require(sawAttacker && sawYeti && traveler.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        traveler.GetQuestObjectiveData(QuestId, Arrival) == 1 && !traveler.GetVehicle() &&
        traveler.GetExactDist(receiver) < 15.f && receiver->AI()->CanBeVisibleFor(&traveler),
        "The moving cart did not complete both encounters, arrive and release the passenger at Lucky Bluestring");
    Move(traveler, receiver->GetPosition());
    auto const money = traveler.GetMoney();
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetQuestRewardStatus(QuestId) && traveler.GetMoney() > money, "Lucky Bluestring did not award the cart quest");
    auto const paid = traveler.GetMoney();
    Reward(traveler, *receiver, QuestId);
    Require(traveler.GetMoney() == paid, "Lucky Bluestring paid the escort twice");
    Accept(traveler, *receiver, 30683);
    Require(traveler.IsActiveQuest(30683), "Lucky Bluestring lost the first follow-up");
    traveler.GetSession()->SetPlayer(nullptr);
    visitor.GetSession()->SetPlayer(nullptr);
    std::cout << "SITE race=" << unsigned(race) << " mounted cart, hozen, yeti, summit arrival, payment and next quest\n";
}

void TestNeverest()
{
    LoadNeverest();
    Route(RACE_HUMAN, false);
    Route(RACE_ORC, true);
    std::cout << "PASS Neverest cart escort for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, TestNeverest, false); }

#define NETHERSTORM_TRANSFORM_NATIVE_SUPPORT_ONLY
#include "NetherstormTransformsNative.cpp"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace
{
constexpr uint32 GrizzlyHillsMap = 571, Thane = 26405, Anvil = 26406, WarGolem = 29005, GolemItem = 36865;
constexpr uint32 ActivateGolem = 47910, Emp = 47911, Immunity = 47922, Stun = 47923;

struct DunArgolRoute
{
    uint32 Quest, Previous, Giver, GiverSpawn, Receiver, ReceiverSpawn;
    Races Race;
};

constexpr DunArgolRoute DunArgolRoutes[] = {
    {12153,12138,26883,42257,26883,42257,RACE_HUMAN},
    {12199,12198,27227,49377,27221,48693,RACE_ORC}
};

void LoadDunArgol()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    for (char const* table : {"quest_template", "quest_template_addon", "quest_details", "quest_request_items", "quest_offer_reward"})
        WorldDatabase.DirectExecute(Trinity::StringFormat(
            "CREATE TEMPORARY TABLE %s AS SELECT * FROM legion_world.%s WHERE ID IN(12138,12153,12198,12199,30052)", table, table).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_objectives AS SELECT * FROM legion_world.quest_objectives "
        "WHERE QuestID IN(12138,12153,12198,12199,30052)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_visual_effect AS SELECT * FROM legion_world.quest_visual_effect WHERE ID=251645");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE map=571 "
        "AND (guid IN(42257,49377,48693,44895) OR id=26405)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(12153,12199)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(12153,12199)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template AS SELECT * FROM legion_world.creature_loot_template "
        "WHERE Entry IN(26405,26406)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts AS SELECT * FROM legion_world.smart_scripts "
        "WHERE (source_type=0 AND entryorguid IN(26405,26406)) OR (source_type=9 AND entryorguid=2640600)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=29005) OR (SourceTypeOrReferenceId IN(13,17) AND SourceEntry=47911) "
        "OR (SourceTypeOrReferenceId=17 AND SourceEntry=34219)");
    WorldDatabase.DirectExecute("UPDATE quest_template_addon SET PrevQuestID=0 WHERE ID IN(12138,12198)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadItemTemplateAddon();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sQuestDataStore->LoadQuests();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "Furyhammer and The Anvil must retain their original loot");
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_SmartScripts();
    sScriptMgr->SwapScriptContext(true);
    sSmartScriptMgr->LoadSmartAIFromDB();
    sConditionMgr->LoadConditions();
}

Creature* DeployGolem(LootPlayer& player)
{
    auto item = player.GetItemByEntry(GolemItem);
    auto info = sSpellMgr->GetSpellInfo(ActivateGolem);
    Require(item && item->IsInWorld() && info, "The original charged war golem item must exist");
    auto location = info->CheckLocation(player.GetMapId(), player.GetZoneId(), player.GetAreaId(), &player);
    std::cout << "CASE war golem area=" << player.GetAreaId() << " result=" << unsigned(location) << std::endl;
    Require(location == SPELL_CAST_OK, "The original invocation must use its Dun Argol area gate");
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = ActivateGolem;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, info->CalcCastTime(&player) + 600);
    return player.FindNearestCreature(WarGolem, 25.0f);
}

void CheckDunArgol(DunArgolRoute const& route, bool original)
{
    Map map(GrizzlyHillsMap, route.Quest, 0, DIFFICULTY_NONE);
    auto& giver = PlacedCreature(map, route.Giver, route.GiverSpawn);
    auto& receiver = PlacedCreature(map, route.Receiver, route.ReceiverSpawn);
    auto& anvil = PlacedCreature(map, Anvil, 44895);
    LootPlayer player(Session(), map, route.Quest * 100, giver.GetPosition());
    InitializePlayer(player, route.Race);
    player.SetLevel(75);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_NONE, "The charged golem chain must gate the offer");
    player.SetRewardedQuest(route.Previous);
    Accept(player, giver, route.Quest);
    Require(player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(GolemItem),
        "The original faction giver must supply the charged golem");
    MovePlayer(player, anvil);
    auto golem = DeployGolem(player);
    Require(golem && golem->ToTempSummon() && golem->ToTempSummon()->GetSummonerGUID() == player.GetGUID(),
        "The original item must summon the player's actual vehicle");
    golem->Update(250);
    Tick(player, 250);
    if (original)
    {
        Require(!sObjectMgr->GetCreatureData(902405) && !anvil.FindNearestCreature(Thane, 50.0f) &&
            player.GetVehicleBase() == golem && !golem->GetCreatureTemplate()->spells[1],
            "The original golem must board normally but lack EMP while the Thane is absent");
        player.ExitVehicle();
        std::cout << "EXPECTED_BROKEN " << route.Quest << " the native boarded golem has no EMP and the Thane is absent\n";
        return;
    }

    auto& thane = PlacedCreature(map, Thane, 902405);
    Require(dynamic_cast<SmartAI*>(anvil.AI()) && dynamic_cast<SmartAI*>(thane.AI()), "Both native encounter actors must load their authored AI");
    thane.Update(1000);
    Require(player.GetVehicleBase() == golem && golem->GetCreatureTemplate()->spells[0] == 61380 &&
        golem->GetCreatureTemplate()->spells[1] == Emp, "The actual driver must receive the native combat and EMP spells");
    Require(thane.HasAura(Immunity) && !anvil.HasAura(Stun), "Furyhammer must start shielded by the active Anvil");
    auto empSpell = sSpellMgr->GetSpellInfo(Emp);
    std::cout << "CASE EMP native range=" << empSpell->GetMaxRange(empSpell->IsPositive(), golem) <<
        " vehicle-distance=" << golem->GetDistance(&anvil) << " same-phase=" << golem->InSamePhase(&anvil) <<
        " cast-ms=" << empSpell->CalcCastTime(golem) << std::endl;
    auto patrolTick = [&]
    {
        Tick(player, 100);
        golem->Update(100);
        anvil.Update(100);
        thane.Update(100);
        map.MoveAllCreaturesInMoveList();
    };
    auto disableAnvil = [&]
    {
        Require(golem->CastSpell(golem, Emp, false) == SPELL_CAST_OK, "The normal War Golem EMP must cast in Anvil range");
        for (uint32 elapsed = 0; elapsed < 3000 && thane.HasAura(Immunity); elapsed += 100)
            patrolTick();
        std::cout << "CASE EMP anvil-stunned=" << anvil.HasAura(Stun) << " thane-immunity=" << thane.HasAura(Immunity) << std::endl;
        Require(anvil.HasAura(Stun) && !thane.HasAura(Immunity) &&
            player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE && thane.IsAlive(),
            "The native EMP must disable the actual Anvil and lower the real Thane's shield before any quest credit");
    };
    disableAnvil();
    if (route.Race == RACE_HUMAN)
    {
        for (uint32 elapsed = 0; elapsed < 16000; elapsed += 100)
            patrolTick();
        Require(!anvil.HasAura(Stun) && thane.HasAura(Immunity) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_INCOMPLETE,
            "The actual recovery timer must rearm the living Anvil and its shield without giving credit");
        auto coolingDown = [&] { return golem->HasSpellCooldown(Emp) || golem->GetGlobalCooldownMgr().HasGlobalCooldown(empSpell); };
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(40);
        while (coolingDown() && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            GameTime::UpdateGameTimers();
        }
        Require(!coolingDown() && golem->IsAlive(), "The real War Golem cooldown must allow another EMP");
        disableAnvil();
    }
    golem->DealDamage(&thane, std::max(thane.GetHealth(), thane.GetHealth(golem)));
    Tick(player, 150);
    Require(!thane.IsAlive() && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The actual controlled golem kill must count for the driver");
    player.ExitVehicle();
    Reward(player, receiver, route.Quest);
    Require(!player.HasItemCount(GolemItem), "The original receiver must take the charged golem item");
    std::cout << "PASS " << route.Quest << " native golem summon, boarding, real Anvil EMP, vehicle kill and quest reward\n";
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
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Dun Argol fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open(), "Private login pool failed to open");
        loginOpen = true;
        Require(LoginDatabase.PrepareStatements(), "Private login statements failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open(), "Private character pool failed to open");
        charOpen = true;
        Require(CharacterDatabase.PrepareStatements(), "Private character statements failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{GrizzlyHillsMap,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{GrizzlyHillsMap,{}}});
        HashMapHolder<Player>::SetSize(32);
        GameTime::UpdateGameTimers();
        bool const original = sConfigMgr->GetBoolDefault("NativeDunArgolWarGolem.Original", false);
        LoadDunArgol();
        for (auto const& route : DunArgolRoutes)
            CheckDunArgol(route, original);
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

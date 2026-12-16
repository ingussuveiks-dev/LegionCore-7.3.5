#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "SpellPackets.h"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 31735, Rell = 54617, Flaregun = 89624, FlareSpell = 130546;
constexpr uint64 RellSpawn = 369643;

void LoadBarricades(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=31735");
    LoadBarrensQuests(query.c_str(), 1);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE barricade_creature LIKE legion_world.creature");
    WorldDatabase.DirectExecute("INSERT INTO barricade_creature SELECT * FROM legion_world.creature WHERE guid=369643");
    WorldDatabase.DirectExecute("ALTER TABLE barricade_creature RENAME TO creature");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31735");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31735");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template AS SELECT * FROM legion_world.creature_template WHERE entry IN(66383,66384,66396,66406) OR ScriptName LIKE 'npc_arboretum_%' OR ScriptName LIKE 'npc_jade_forest_%'");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(104364,104464,104527,105120,130373,130546) OR ScriptName LIKE 'spell_arboretum_%'");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE barricade_conditions LIKE legion_world.conditions");
        WorldDatabase.DirectExecute("INSERT INTO barricade_conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=13 AND SourceEntry=130546");
        WorldDatabase.DirectExecute("ALTER TABLE barricade_conditions RENAME TO conditions");
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "Expected the actual Barricades migration");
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
        sConditionMgr->LoadConditions();
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellScene();
    auto largestGuid = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(bool(largestGuid), "The barricade GUID range is missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largestGuid->Fetch()[0].GetUInt64() + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Wrong Garrosh'ar Point placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "A live Garrosh'ar Point actor did not load");
    return *actor;
}

void Fire(LootPlayer& player)
{
    auto item = player.GetItemByEntry(Flaregun);
    Require(item && player.CanUseItem(item) == EQUIP_ERR_OK, "The actual flaregun is missing or unusable");
    player.RemoveSpellCooldown(FlareSpell);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = FlareSpell;
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1500);
}

void CheckBarricades()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadBarricades(baseline);
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto& rell = Actor(map, Rell, RellSpawn);
    auto session = new WorldSession(0, "Barricades probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2877131, rell.GetPosition());
    player.GetMotionMaster()->Initialize();
    player.SetRace(RACE_HUMAN);
    player.setFactionForRace(RACE_HUMAN);
    player.SetLevel(85);
    player.InitDisplayIds();
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
    player.UpdateZone(player.GetZoneId(), player.GetAreaId());

    Accept(player, rell, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Flaregun, 1), "Rell's normal quest offer did not deliver the flaregun");
    if (baseline)
    {
        Fire(player);
        Require(!sObjectMgr->GetCreatureData(19616250) && !player.GetQuestObjectiveData(QuestId, 66383),
            "The original data unexpectedly supplied the restored barricade");
        std::cout << "EXPECTED COUNTERFACTUAL: Rell's flaregun cannot mark the original barricade objectives.\n";
        return;
    }

    auto& gatrulMarker = Actor(map, 66396, 19616252);
    Move(player, gatrulMarker.GetPosition());
    gatrulMarker.AI()->MoveInLineOfSight_Safe(&player);
    Require(!player.GetQuestObjectiveData(QuestId, 66396) && player.GetSummonList(66406)->empty(), "Ga'trul admitted the player before the barricades");
    for (uint32 offset = 0; offset != 2; ++offset)
    {
        uint32 const entry = 66383 + offset;
        auto& target = Actor(map, entry, 19616250 + offset);
        Move(player, target.GetNearPosition(3.f, target.GetOrientation()));
        Fire(player);
        Require(target.HasAura(130562) && player.GetQuestObjectiveData(QuestId, entry) == 1,
            "The native flaregun did not start the barricade's explosion and give its exact credit");
        Fire(player);
        Require(player.GetQuestObjectiveData(QuestId, entry) == 1, "A second flare duplicated barricade credit");
    }
    Move(player, gatrulMarker.GetPosition());
    gatrulMarker.AI()->MoveInLineOfSight_Safe(&player);
    Require(player.GetSummonList(66406)->size() == 1, "The correct Ga'trul actor did not appear");
    auto gatrul = map.GetCreature(*player.GetSummonList(66406)->begin());
    Require(gatrul && gatrul->HasQuestObjectScope(), "Ga'trul did not inherit the accepted quest attempt");
    gatrul->AI()->MoveInLineOfSight_Safe(&player);
    Tick(player, 1000);
    Require(player.GetQuestObjectiveData(QuestId, 66396) == 1 && player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE,
        "The actual confrontation did not complete the quest");
    Move(player, rell.GetPosition());
    Reward(player, rell, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original receiver did not issue the reward");
    std::cout << "PASS Barricades: two real flare shots, combat visuals, Ga'trul confrontation and Rell reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBarricades, false); }

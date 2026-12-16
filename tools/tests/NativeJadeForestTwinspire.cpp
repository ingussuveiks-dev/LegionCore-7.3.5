#define MARLEY_FLIGHT_NATIVE_SUPPORT_ONLY
#include "MarleyFlightNative.cpp"
#include "DynamicObject.h"
#include "SpellPackets.h"

#include <fstream>

void AddSC_the_jade_forest();

namespace
{
constexpr uint32 Pandaria = 870, QuestId = 31743, Flare = 89602, Airstrike = 130373;
constexpr uint64 RellSpawn = 369643, SullySpawn = 229359;

void LoadTwinspire(bool baseline)
{
    std::string query =
#include "NativeMarleyFlight.inc"
        ;
    query.replace(query.find(" WHERE ID IN"), std::string::npos, " WHERE ID=31743");
    LoadBarrensQuests(query.c_str(), 1);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE twinspire_creature LIKE legion_world.creature");
    WorldDatabase.DirectExecute("INSERT INTO twinspire_creature SELECT * FROM legion_world.creature WHERE guid IN(369643,229359)");
    WorldDatabase.DirectExecute("ALTER TABLE twinspire_creature RENAME TO creature");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=31743");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=31743");
    if (!baseline)
    {
        WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(130373,104364,104464,104527) OR ScriptName LIKE 'spell_arboretum_%'");
        WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
        std::ifstream input(sConfigMgr->GetStringDefault("NativeChoTea.Migration", ""));
        Require(input.good(), "Expected the actual Twinspire migration");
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
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_the_jade_forest();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "Client strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sSpellMgr->LoadSpellScene();
    auto largestGuid = WorldDatabase.Query("SELECT MAX(guid) FROM creature");
    Require(bool(largestGuid), "The Twinspire GUID range is missing");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, largestGuid->Fetch()[0].GetUInt64() + 1);
    ObjectAccessor::SetGuidSize(HighGuid::DynamicObject, 256);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{Pandaria,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{Pandaria,{}}});
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Wrong Twinspire placement");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, spawn));
    Require(actor && actor->IsAlive(), "A live Twinspire actor did not load");
    return *actor;
}

void UseFlare(LootPlayer& player, Position target)
{
    auto item = player.GetItemByEntry(Flare);
    Require(item && player.CanUseItem(item) == EQUIP_ERR_OK, "The actual flare is missing or unusable");
    player.RemoveSpellCooldown(Airstrike);
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Airstrike;
    use.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
    use.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    player.GetSession()->HandleUseItemOpcode(use);
    Tick(player, 1500);
}

void CheckTwinspire()
{
    bool const baseline = sConfigMgr->GetBoolDefault("NativeChoTea.Baseline", false);
    LoadTwinspire(baseline);
    Map map(Pandaria, 300, 0, DIFFICULTY_NONE);
    auto& rell = Actor(map, 54617, RellSpawn);
    auto& sully = Actor(map, 54616, SullySpawn);
    auto session = new WorldSession(0, "Twinspire probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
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
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Flare, 1), "Rell's normal quest offer did not deliver the flare");
    UseFlare(player, rell.GetPosition());
    Require(!player.GetQuestObjectiveData(QuestId, 66301), "A flare far from Twinspire gave an objective");
    if (baseline)
    {
        Require(!sObjectMgr->GetCreatureData(19616240) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE,
            "The original data unexpectedly supplied the restored flare anchors");
        std::cout << "EXPECTED COUNTERFACTUAL: Rell's flare does not have any of the restored Twinspire targets.\n";
        return;
    }
    for (uint32 offset = 0; offset != 4; ++offset)
    {
        uint32 const entry = 66301 + offset;
        auto& target = Actor(map, entry, 19616240 + offset);
        Move(player, target.GetNearPosition(5.f, target.GetOrientation()));
        if (offset == 0)
        {
            Require(player.CastSpell(target.GetPosition(), Airstrike, true) == SPELL_CAST_OK, "The direct spell baseline failed");
            Tick(player, 1500);
            Require(!player.GetQuestObjectiveData(QuestId, entry), "A ground effect without a flare item gave credit");
        }
        UseFlare(player, target.GetPosition());
        auto mark = player.GetDynObject(Airstrike);
        if (!player.GetQuestObjectiveData(QuestId, entry))
            std::cerr << "Missing airstrike credit for " << entry << " mark=" << bool(mark) << " radius=" << (mark ? mark->GetRadius() : 0.f) << '\n';
        Require(player.GetQuestObjectiveData(QuestId, entry) == 1, "A valid ordinary flare missed its matching objective");
        Require(player.HasSceneStatus(81 + offset, SCENE_LAUNCH), "The native Twinspire scene was not published");
        if (offset == 0)
        {
            UseFlare(player, target.GetPosition());
            Require(player.GetQuestObjectiveData(QuestId, entry) == 1, "Another flare gave the same objective twice");
        }
    }
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "The four strikes did not complete Smoke Before Fire");
    Move(player, sully.GetPosition());
    Reward(player, sully, QuestId);
    Require(player.GetQuestRewardStatus(QuestId), "The original receiver did not issue the reward");
    std::cout << "PASS Twinspire: four original flare casts, target credits, client scene packets and Sully reward.\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTwinspire, false); }

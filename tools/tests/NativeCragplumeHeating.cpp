#define NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "NativeNumismatics.cpp"
#undef NUMISMATICS_NATIVE_SUPPORT_ONLY
#include "SpellPackets.h"
#include "Spell.h"
#include <fstream>

void AddSC_cragplume_cauldron();

namespace
{
constexpr uint32 MapId = 1116, GiantCauldron = 34337, HeatingUp = 34340;
constexpr uint32 Aren = 74125, Geyser = 229060, Thermometer = 110288, Reading = 158033, TemperatureTaken = 78292;
constexpr uint64 ArenSpawn = 19616928, GeyserSpawn = 19616929;
Position const GeyserPoint{6549.f, 818.4f, 172.97f, 0.f};

void ApplyFixtureSql(char const* updatePath)
{
    Require(updatePath, "An original Cragplume migration path is required");
    std::ifstream update(updatePath);
    Require(bool(update), "The Cragplume migration could not be opened");
    for (std::string statement; std::getline(update, statement, ';');)
        if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
            WorldDatabase.DirectExecute(statement.c_str());
}

void LoadHeating(bool baseline)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid=19616928");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID BETWEEN 34337 AND 34340");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE map=1116 AND "
        "((id=229060 AND guid<>19616929) OR guid=(SELECT g.guid FROM legion_world.gameobject g "
        "INNER JOIN legion_world.gameobject_template t ON t.entry=g.id "
        "WHERE g.map=1116 AND g.guid<19616929 AND t.type=5 ORDER BY g.guid LIMIT 1))");
    WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY(guid)");
    ApplyFixtureSql(std::getenv("LEGION_CRAGPLUME_CAULDRON_UPDATE"));
    if (!baseline)
    {
        for (unsigned repeat = 0; repeat < 2; ++repeat)
        {
            ApplyFixtureSql(std::getenv("LEGION_CRAGPLUME_HEATING_UPDATE"));
            auto receipt = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE id=229060 AND map=1116 AND guid=19616929");
            Require(receipt && receipt->Fetch()[0].GetUInt32() == 1, "The original focus must have one cave placement after each apply");
        }
    }

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(34337,34340)");
    LoadBarrensQuests(sql.c_str(), 2);
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=34340");
    Require(bool(addons), "Missing the original thermometer quest addon");
    auto* heating = const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(HeatingUp));
    heating->LoadQuestTemplateAddon(addons->Fetch());
    Require(heating->GetObjectives().size() == 1 && heating->GetObjectives()[0].Type == QUEST_OBJECTIVE_MONSTER &&
        heating->GetObjectives()[0].ObjectID == TemperatureTaken && heating->GetObjectives()[0].Amount == 1,
        "The original Hissing Geyser temperature objective is missing");
    // The full quest loader derives these flags after loading the addon row.
    heating->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST);
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=34340");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=34340");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_cragplume_cauldron();
    sScriptMgr->SwapScriptContext(true);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();

    ObjectAccessor::SetGuidSize(HighGuid::Creature, 19616930);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 19616930);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(660499000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {MapId, {}}};
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe(maps);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    LoadGameObjectModelList(sWorld->GetDataPath());
}

void UseThermometer(LootPlayer& player)
{
    auto* item = player.GetItemByEntry(Thermometer);
    Require(item && item->GetOwnerGUID() == player.GetGUID() && item->IsInWorld() && !item->IsInUse(),
        "An actual usable Aren's Thermometer is required");
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    // Each attempt represents a separate approach after the native cooldown.
    player.RemoveSpellCooldown(Reading);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Reading));
    WorldPackets::Spells::ItemUse use{WorldPacket(CMSG_USE_ITEM)};
    use.itemGUID = item->GetGUID();
    use.bagIndex = item->GetBagSlot();
    use.slot = item->GetSlot();
    use.Cast.SpellID = Reading;
    use.Cast.Target.Flags = TARGET_FLAG_UNIT;
    use.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(use);
    auto active = player.GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if (active && active->GetSpellInfo()->Id == Reading)
        Tick(player, static_cast<uint32>(active->GetCastTime()) + 500);
}

void CheckFaction(Map& map, Creature& aren, uint8 race, bool baseline)
{
    LootPlayer traveler(KeepSession(map, "Cragplume thermometer owner"), map, 3434000 + race, aren.GetPosition());
    PrepareVisitor(traveler, race);
    traveler.SetLevel(100);
    traveler.SetClientControl(&traveler, true);
    traveler.SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
    Accept(traveler, aren, HeatingUp);
    Require(!traveler.IsActiveQuest(HeatingUp) && !traveler.HasItemCount(Thermometer), "Aren admitted the player without the Cauldron flight");
    traveler.SetRewardedQuest(GiantCauldron);
    Accept(traveler, aren, HeatingUp);
    Require(traveler.IsActiveQuest(HeatingUp) && traveler.GetItemCount(Thermometer) == 1, "Aren's original offer did not supply the thermometer");
    Accept(traveler, aren, HeatingUp);
    Require(traveler.GetItemCount(Thermometer) == 1, "Repeated acceptance duplicated the item");

    UseThermometer(traveler);
    Require(traveler.GetQuestObjectiveData(HeatingUp, TemperatureTaken) == 0, "A reading at Aren bypassed the cave focus");
    Position const shelf{GeyserPoint.GetPositionX(), GeyserPoint.GetPositionY(), 207.64f, 0.f};
    Move(traveler, shelf);
    UseThermometer(traveler);
    Require(traveler.GetQuestObjectiveData(HeatingUp, TemperatureTaken) == 0, "A reading through the floor bypassed native distance");
    Move(traveler, GeyserPoint.GetPositionWithOffset({0.f, 8.f, 0.f}));
    uint32 zone, area;
    traveler.GetZoneAndAreaId(zone, area);
    Require(zone == 6721 && area == 6885, "The route point did not load in the original Cragplume Depths WMO");
    UseThermometer(traveler);
    if (baseline)
    {
        Require(traveler.GetQuestObjectiveData(HeatingUp, TemperatureTaken) == 0 && traveler.IsActiveQuest(HeatingUp),
            "The original thermometer should fail at the native route marker without its focus");
        std::cout << "EXPECTED COUNTERFACTUAL 34340 native item and site available without the focus, race=" << unsigned(race) << '\n';
        return;
    }
    Require(traveler.GetQuestStatus(HeatingUp) == QUEST_STATUS_COMPLETE && traveler.GetItemCount(Thermometer) == 1,
        "The original item must record one reading and retain the thermometer until turn-in");
    UseThermometer(traveler);
    Require(traveler.GetQuestObjectiveData(HeatingUp, TemperatureTaken) == 1, "The same focus duplicated the temperature credit");
    Move(traveler, aren.GetPosition());
    Reward(traveler, aren, HeatingUp);
    Require(traveler.GetQuestRewardStatus(HeatingUp) && !traveler.HasItemCount(Thermometer),
        "Aren's normal reward did not recover the issued thermometer");
    std::cout << "PASS 34340 race=" << unsigned(race) << " original Aren offer, 158033 item packet, real cave focus and reward\n";
}

void CheckHeating()
{
    bool const baseline = std::getenv("LEGION_CRAGPLUME_HEATING_BASELINE") != nullptr;
    LoadHeating(baseline);
    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    auto const* placement = sObjectMgr->GetCreatureData(ArenSpawn);
    Require(placement && placement->id == Aren, "The original Aren placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* aren = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Aren, ArenSpawn));
    Require(aren && aren->hasQuest(HeatingUp) && aren->hasInvolvedQuest(HeatingUp), "The original Aren offer and receiver did not load");
    auto const* spell = sSpellMgr->GetSpellInfo(Reading);
    Require(spell && spell->CastingReq.RequiresSpellFocus == 1831 && spell->CastingReq.RequiredAreasID == 3728,
        "The thermometer must retain the original focus and location requirements");
    map.LoadGrid(GeyserPoint.GetPositionX(), GeyserPoint.GetPositionY());
    auto* geyser = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Geyser, GeyserSpawn));
    if (baseline)
        Require(!geyser, "The archive fixture unexpectedly already has the missing focus");
    else
    {
        Require(geyser && geyser->isSpawned() && geyser->GetGOInfo()->spellFocus.spellFocusType == 1831 &&
            geyser->GetGOInfo()->spellFocus.radius == 15, "The exact original Hissing Geyser focus failed to spawn");
        auto const ground = map.GetHeight({}, GeyserPoint.GetPositionX(), GeyserPoint.GetPositionY(), 180.f, true, 30.f);
        Require(std::abs(ground - geyser->GetPositionZ()) < 0.1f, "The focus was not placed on the cave floor");
    }
    CheckFaction(map, *aren, RACE_HUMAN, baseline);
    CheckFaction(map, *aren, RACE_ORC, baseline);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckHeating, false); }

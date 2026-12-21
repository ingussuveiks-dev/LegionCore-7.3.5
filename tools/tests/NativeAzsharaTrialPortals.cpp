#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "CreatureTextMgr.h"
#include "GameObjectPackets.h"
#include "MovementPackets.h"
#include "SmartScriptMgr.h"

void AddSC_azshara_pinnacle();

namespace
{
constexpr uint32 SummitArea = 4801;
constexpr uint32 Asylum = 14299;
constexpr uint32 SharedPortal = 195364, SharedPortalSpawn = 665941;
constexpr uint32 ReturnPortal = 195681, ReturnSpell = 66827;
Position const SummitArrival{4936.822f, -6460.640f, 160.730f, 3.338f};

struct TrialSite
{
    uint32 Area;
    uint32 Quest;
    uint32 Stone;
    uint32 StoneSpawn;
    uint32 Aura;
    uint32 Gate;
    uint32 GateSpawn;
    uint32 Travel;
    uint32 Hub;
    uint32 HubSpawn;
    uint32 ReturnSpawn;
    uint32 Image;
    uint32 ImageSpawn;
    Position Arrival;
};

TrialSite const Sites[] =
{
    {4799, 14300, 196460, 665731, 68695, 195678, 665942, 68698, 196410, 25663251, 665944, 36335, 146770413, {4518.00f, -5186.65f, 304.09f, 3.75f}},
    {5333, 24478, 196459, 665730, 68696, 195680, 665943, 68697, 196406, 663033, 665945, 36336, 6770414, {4603.15f, -6799.78f, 212.24f, 5.82f}},
    {4800, 24479, 196461, 665733, 68694, SharedPortal, SharedPortalSpawn, 68699, 196409, 25663455, 665946, 36337, 146771179, {4399.65f, -5088.40f, 335.58f, 2.17f}},
};

void LoadTrials(char const* migration)
{
    std::string const quests = "(14296,14299,14300,14413,24467,24478,24479,26372,26388,28849,44178,44920,44924,44925)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    for (auto const* name : {"creature_queststarter", "creature_questender"})
        WorldDatabase.DirectExecute((std::string("CREATE TEMPORARY TABLE ") + name + " SELECT * FROM legion_world." + name +
            " WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(146770234,146770413,146771179,6770414)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid IN"
        "(665730,665731,665733,665941,665942,665943,665944,665945,665946,663033,25663455,25663251)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN"
        "(195364,195678,195680,195681,196406,196409,196410,196459,196460,196461,201606)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text SELECT * FROM legion_world.creature_text WHERE CreatureID=36361");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid=36361");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(66827,68697,68698,68699,69953)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(68583,68601,68602,68606,68612,69952)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(68694,68695,68696,69952)");
    if (migration)
    {
        for (auto const* name : {"gameobject", "gameobject_template", "spell_target_position", "spell_area"})
        {
            auto result = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
            Require(result && result->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Trial migration requires shadow tables");
        }
        WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY (id)");
        WorldDatabase.DirectExecute("ALTER TABLE gameobject ADD PRIMARY KEY (guid)");
        WorldDatabase.DirectExecute("ALTER TABLE spell_area ADD PRIMARY KEY (spell,area,quest_start,aura_spell,racemask,classmask,gender,active_event)");
        std::ifstream input(migration);
        Require(bool(input), "The staged trial migration must load");
        for (uint8 pass = 0; pass < 2; ++pass)
        {
            input.clear();
            input.seekg(0);
            for (std::string statement; std::getline(input, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 14);
    LoadMulgoreActors();
    sCreatureTextMgr->LoadCreatureTexts();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_azshara_pinnacle();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->LoadSpellScriptNames();
    sScriptDataStore->ValidateSpellScripts();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146771200);
    HashMapHolder<GameObject>::SetSize(25663800);
    sObjectMgr->GetGenerator<HighGuid::GameObject>()->Set(25663696);
}

GameObject* SpawnGate(Map& map, uint32 entry, uint32 spawn)
{
    auto const* placement = sObjectMgr->GetGOData(spawn);
    if (!placement || placement->id != entry)
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, entry, spawn));
}

void Use(LootPlayer& visitor, GameObject const& gate, bool report = false)
{
    if (report)
    {
        WorldPackets::GameObject::GameObjReportUse use{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        use.Guid = gate.GetGUID();
        visitor.GetSession()->HandleGameobjectReportUse(use);
        return;
    }
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = gate.GetGUID();
    visitor.GetSession()->HandleGameObjectUse(use);
}

void Acknowledge(LootPlayer& visitor)
{
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = visitor.GetGUID();
    visitor.GetSession()->HandleMoveTeleportAck(ack);
}

void CheckTrials()
{
    bool const baseline = std::getenv("LEGION_AZSHARA_TRIALS_BASELINE");
    LoadTrials(std::getenv("LEGION_AZSHARA_TRIALS_MIGRATION"));
    Map map(1, 396, 0, DIFFICULTY_NONE);
    auto* summit = Spawn(map, 36361, 146770234);
    auto* shadowGate = SpawnGate(map, SharedPortal, SharedPortalSpawn);
    Require(summit && shadowGate, "The existing summit and shadow gate must publish");
    LootPlayer visitor(KeepSession(map, "Trial participant"), map, 361447, summit->GetPosition());
    PrepareVisitor(visitor, RACE_GOBLIN);
    visitor.SetLevel(22);
    visitor.GetSession()->SetServerControlledPlayer();

    for (auto const& site : Sites)
    {
        auto* stone = SpawnGate(map, site.Stone, site.StoneSpawn);
        auto* hub = SpawnGate(map, site.Hub, site.HubSpawn);
        auto* image = Spawn(map, site.Image, site.ImageSpawn);
        Require(stone && hub && image, "Each historical stone, hub and trial receiver must publish");
        float const floor = hub->GetHeight(site.Arrival.GetPositionX(), site.Arrival.GetPositionY(),
            site.Arrival.GetPositionZ() + 1.0f, true, 4.0f);
        std::cout << "Trial " << site.Area << " entrance floor=" << floor << " hubZ=" << hub->GetPositionZ()
            << " distance to receiver=" << image->GetExactDist(&site.Arrival) << std::endl;
        Require(std::abs(floor - site.Arrival.GetPositionZ()) < 0.3f, "The trial destination must be on the extracted floor");
        if (baseline)
        {
            VisitMulgore(visitor, *stone);
            Use(visitor, *stone);
            Require(!visitor.HasPendingTeleport() && !sSpellMgr->GetSpellTargetPosition(site.Travel) &&
                !SpawnGate(map, ReturnPortal, site.ReturnSpawn), "Expected baseline: neither direction has a working transfer");
        }
    }
    if (baseline)
    {
        Require(!sSpellMgr->GetSpellTargetPosition(ReturnSpell), "Expected baseline: all three sites are missing the native return");
        std::cout << "EXPECTED COUNTERFACTUAL: the trial gates have no native destinations or placed return portals" << std::endl;
        return;
    }

    auto* fireStone = SpawnGate(map, Sites[0].Stone, Sites[0].StoneSpawn);
    auto* fireGate = SpawnGate(map, Sites[0].Gate, Sites[0].GateSpawn);
    auto* frostStone = SpawnGate(map, Sites[1].Stone, Sites[1].StoneSpawn);
    auto* frostGate = SpawnGate(map, Sites[1].Gate, Sites[1].GateSpawn);
    Require(fireStone && fireGate && frostStone && frostGate, "The native portal variants must be present for independent selection");
    VisitMulgore(visitor, *shadowGate);
    Use(visitor, *shadowGate);
    Require(!visitor.HasPendingTeleport(), "The summit gate must wait for a stone selection");
    LootPlayer second(KeepSession(map, "Independent trial participant"), map, 361448, summit->GetPosition());
    PrepareVisitor(second, RACE_GOBLIN);
    second.SetLevel(22);
    second.GetSession()->SetServerControlledPlayer();
    VisitMulgore(visitor, *fireStone);
    Use(visitor, *fireStone, true);
    VisitMulgore(second, *frostStone);
    Use(second, *frostStone);
    VisitMulgore(visitor, *fireGate);
    VisitMulgore(second, *frostGate);
    Require(visitor.canSeeOrDetect(fireGate) && !visitor.canSeeOrDetect(frostGate) && !visitor.canSeeOrDetect(shadowGate) &&
        second.canSeeOrDetect(frostGate) && !second.canSeeOrDetect(fireGate) && !second.canSeeOrDetect(shadowGate),
        "Two simultaneous choices must expose only their own portal models");
    Use(visitor, *frostGate);
    Require(!visitor.HasPendingTeleport(), "A different portal must reject use from the same world location");
    VisitMulgore(visitor, *frostStone);
    Use(visitor, *frostStone);
    Require(!visitor.HasAura(Sites[0].Aura) && visitor.HasAura(Sites[1].Aura) && second.HasAura(Sites[1].Aura),
        "Retuning the same viewer must replace only that viewer's choice");

    for (auto const& site : Sites)
    {
        auto* stone = SpawnGate(map, site.Stone, site.StoneSpawn);
        auto* gate = SpawnGate(map, site.Gate, site.GateSpawn);
        auto* exit = SpawnGate(map, ReturnPortal, site.ReturnSpawn);
        auto* image = Spawn(map, site.Image, site.ImageSpawn);
        Require(stone && gate && exit && image, "Both tested portals must be published with the native trial actors");
        VisitMulgore(visitor, *stone);
        Use(visitor, *stone);
        Require(visitor.HasAura(site.Aura) && !visitor.HasPendingTeleport(), "Tuning a stone must wait for the real portal interaction");
        VisitMulgore(visitor, *gate);
        Require(visitor.canSeeOrDetect(gate), "The selected native model must be visible");
        Use(visitor, *gate, site.Area == 4799);
        Require(visitor.IsBeingTeleportedNear() && visitor.GetTeleportDest().GetExactDist(&site.Arrival) < 0.1f,
            "The matching gate must request the native transfer to its own trial");
        Acknowledge(visitor);
        Require(visitor.GetAreaId() == site.Area && visitor.GetExactDist(image) < 10.0f && visitor.IsWithinLOSInMap(image) &&
            !visitor.HasAura(site.Aura), "The arrival must reach its accessible receiver and clear the summit selection");
        Require(visitor.GetQuestStatus(site.Quest) == QUEST_STATUS_NONE, "An ordinary round trip must not award a quest");
        VisitMulgore(visitor, *exit);
        Use(visitor, *exit);
        Require(visitor.IsBeingTeleportedNear() && visitor.GetTeleportDest().GetExactDist(&SummitArrival) < 0.1f,
            "The placed Waning Sanity gate must request the native summit return");
        Acknowledge(visitor);
        Require(visitor.GetAreaId() == SummitArea && visitor.IsWithinLOSInMap(summit), "The native return must reach the accessible summit");
    }
    for (uint32 prerequisite : {14296,14300,24478,24479})
        visitor.SetRewardedQuest(prerequisite);
    VisitMulgore(visitor, *summit);
    Accept(visitor, *summit, Asylum);
    Require(visitor.IsActiveQuest(Asylum) && visitor.HasAura(69952), "The original Asylum acceptance must still reveal Xylem's Retreat");
    VisitMulgore(visitor, *fireStone);
    Use(visitor, *fireStone);
    Require(!visitor.HasAura(Sites[0].Aura) && !visitor.HasPendingTeleport(), "A summit stone must not displace the active Retreat reveal");
    VisitMulgore(visitor, *shadowGate);
    Use(visitor, *shadowGate);
    Require(!visitor.canSeeOrDetect(shadowGate) && !visitor.HasPendingTeleport() && second.HasAura(Sites[1].Aura),
        "Asylum takes priority only for the accepted player");
    std::cout << "PASS Arcane Pinnacle three native trial portals and returns" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckTrials, false); }

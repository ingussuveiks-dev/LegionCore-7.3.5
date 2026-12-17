#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "GossipDef.h"
#include "HeartlandKite.h"
#include "MovementPackets.h"
#include "MoveSpline.h"
#include "NPCPackets.h"
#include "ScriptsData.h"
#include <fstream>

void AddSC_heartland_kite();

namespace
{
using namespace HeartlandKite;
constexpr uint32 FarmerFung = 57298, Borrow = 54047, Choose = 54048;
constexpr uint64 MarketSpawn = 14622230;
std::string UpdateFile;

class KiteVisitor : public LootPlayer
{
public:
    using LootPlayer::LootPlayer;
    ~KiteVisitor()
    {
        sScriptMgr->OnPlayerBeforeLogout(this);
        CancelQuestObjects(QuestId);
        GetMap()->RemoveAllObjectsInRemoveList();
    }
};

void LoadInputs()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE map=870 AND guid IN(207209,240056,14622230)");
    WorldDatabase.DirectExecute("ALTER TABLE creature ADD PRIMARY KEY(guid)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu SELECT * FROM legion_world.gossip_menu WHERE MenuID IN(54047,54048)");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu ADD PRIMARY KEY(MenuID,TextID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gossip_menu_option SELECT * FROM legion_world.gossip_menu_option WHERE MenuID IN(54047,54048)");
    WorldDatabase.DirectExecute("ALTER TABLE gossip_menu_option ADD PRIMARY KEY(MenuID,OptionID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_text SELECT * FROM legion_world.npc_text WHERE ID IN(62724,62726)");
    WorldDatabase.DirectExecute("ALTER TABLE npc_text ADD PRIMARY KEY(ID)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(123601,123611,123614,123617,114591,114594,123608)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD PRIMARY KEY(spell_id,ScriptName)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest=30317");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest=30317");

    std::ifstream update(UpdateFile);
    Require(bool(update), "Open the staged Heartland migration");
    std::string statement;
    for (std::string line; std::getline(update, line);)
    {
        if (line.rfind("--", 0) == 0 || line.empty())
            continue;
        statement += line + '\n';
        if (line.back() == ';' || (line.back() == '\r' && line.size() > 1 && line[line.size() - 2] == ';'))
        {
            WorldDatabase.DirectExecute(statement.c_str());
            statement.clear();
        }
    }
    Require(statement.empty(), "The fixture did not consume the full staged migration");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID=30317");
    LoadBarrensQuests(sql.c_str(), 1);
    const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(QuestId))->SetSpecialFlag(QUEST_SPECIAL_FLAGS_REPEATABLE);
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sGossipDataStore->LoadGossipMenu();
    sGossipDataStore->LoadGossipMenuItems();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, MarketSpawn + 1);
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_heartland_kite();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 guid)
{
    auto* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry, "Required Halfhill actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor, "Required Halfhill actor did not publish");
    return *actor;
}

void Go(KiteVisitor& player, Creature& actor)
{
    Move(player, actor.GetNearPosition(1.0f,0.0f));
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
}

void Hello(Player& player, Creature const& wing)
{
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = wing.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
}

void Select(Player& player, Creature const& wing, uint32 menu, uint32 option)
{
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = wing.GetGUID();
    select.GossipID = menu;
    select.GossipIndex = option;
    player.GetSession()->HandleGossipSelectOption(select);
}

void AdvanceFlight(KiteVisitor& player, Map& map, uint32 time)
{
    for (uint32 elapsed = 0; elapsed < time; elapsed += 100)
    {
        player.Unit::Update(100);
        for (auto const& kite : Kites)
        {
            auto const actors = *player.GetSummonList(kite.Entry);
            for (auto const& guid : actors)
                if (auto* actor = map.GetCreature(guid))
                    actor->Update(100);
        }
        if (player.IsBeingTeleportedNear())
        {
            WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
            ack.MoverGUID = player.GetGUID();
            player.GetSession()->HandleMoveTeleportAck(ack);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void Button(KiteVisitor& player, Creature& kite, uint32 spell, Position const* target)
{
    auto const* info = sSpellMgr->GetSpellInfo(spell);
    kite.RemoveCreatureSpellCooldown(spell);
    kite.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    player.GetGlobalCooldownMgr().CancelGlobalCooldown(info);
    WorldPackets::Spells::CastSpell request{WorldPacket(CMSG_CAST_SPELL)};
    request.Cast.SpellID = spell;
    if (target)
    {
        request.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
        request.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, *target};
    }
    player.GetSession()->HandleCastSpellOpcode(request);
}

void Begin(KiteVisitor& player, Creature& wing, Creature& fung, std::size_t color)
{
    Go(player, wing);
    Hello(player, wing);
    auto& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuId() != Borrow, "Wing Nga offered a quest kite before acceptance");
    Go(player, fung);
    Accept(player, fung, QuestId);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE, "Farmer Fung did not offer the original daily");

    Go(player, wing);
    Hello(player, wing);
    Require(menu.GetMenuId() == Borrow && menu.GetItem(0) && menu.GetItem(1), "Wing Nga lost the borrowing or regular taxi option");
    Select(player, wing, Borrow, 0);
    Require(menu.GetMenuId() == Choose && menu.GetItem(0) && !menu.GetItem(1), "Default friendship did not limit the offer to the red kite");
    if (color)
    {
        player.GetReputationMgr().SetReputation(sFactionStore.LookupEntry(Friendship), Kites[color].FriendshipRequired);
        Hello(player, wing);
        Select(player, wing, Borrow, 0);
        Require(menu.GetItem(uint32(color)) && (color == Kites.size() - 1 || !menu.GetItem(uint32(color + 1))),
            "The original friendship thresholds did not unlock the appropriate kite");
    }
    Select(player, wing, Choose, uint32(color));
    AdvanceFlight(player, *player.GetMap(), 1500);
    auto* ride = RideOf(player);
    std::cout << "SITE ride " << color << " active=" << bool(ride) << " mover=" <<
        (player.GetUnitBeingMoved() ? player.GetUnitBeingMoved()->GetEntry() : 0) << " fields=" << player.GetSummonList(DustySpot)->size() << '\n';
    Require(ride && ride->GetEntry() == Kites[color].Entry && ride == player.GetUnitBeingMoved() &&
        ride->m_templateSpells[0] == WaterBucket && !ride->movespline->Finalized(), "The genuine gossip did not board the normally animated quest kite");
}

void CheckRoute(Map& map, Creature& wing, Creature& fung, uint8 race, std::size_t color)
{
    KiteVisitor player(KeepSession(map, "Heartland pilot"), map, 3031700 + color, fung.GetPosition());
    PrepareVisitor(player, race);
    player.SetLevel(90);
    Begin(player, wing, fung, color);
    auto first = RideOf(player)->GetPosition();

    // Let the real server spline reach the fields and send the same ground
    // target packets used by the vehicle's action bar.
    bool checkedRepeat = false;
    for (uint32 time = 0; time < 190000 && RideOf(player) && player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE; time += 200)
    {
        auto* ride = RideOf(player);
        if (time == 0)
        {
            auto movement = ride->m_movementInfo;
            movement.Pos.m_positionX += 25.0f;
            player.GetSession()->HandleMovementOpcode(CMSG_MOVE_HEARTBEAT, movement);
            Require(ride->GetExactDist(first) < 0.1f, "Client movement displaced the server-driven kite");
            Position tooFar{first.GetPositionX() + 180.0f, first.GetPositionY(), first.GetPositionZ()};
            Button(player, *ride, WaterBucket, &tooFar);
            Require(!player.GetQuestObjectiveData(QuestId, DustySpot), "A distant target awarded watering credit");
        }
        Creature* closest = nullptr;
        float distance = 62.0f;
        for (auto const& guid : *player.GetSummonList(DustySpot))
            if (auto* spot = map.GetCreature(guid); spot && !spot->IsDespawn() && spot->HasAura(Dust) && ride->GetExactDist2d(spot) < distance)
            {
                closest = spot;
                distance = ride->GetExactDist2d(spot);
            }
        if (closest)
        {
            Position const target = closest->GetPosition();
            int32 const before = player.GetQuestObjectiveData(QuestId, DustySpot);
            Button(player, *ride, WaterBucket, &target);
            AdvanceFlight(player, map, 200);
            auto const credit = player.GetQuestObjectiveData(QuestId, DustySpot);
            if (credit > before && !checkedRepeat)
            {
                std::cout << "SITE first splash " << color << " credit=" << credit << " at " << time << '\n';
                Button(player, *ride, WaterBucket, &target);
                AdvanceFlight(player, map, 200);
                Require(player.GetQuestObjectiveData(QuestId, DustySpot) == credit, "Repeat water on the same spots granted duplicate credit");
                checkedRepeat = true;
            }
        }
        else
            AdvanceFlight(player, map, 200);
    }
    std::cout << "SITE final credit " << color << ' ' << player.GetQuestObjectiveData(QuestId, DustySpot) << '\n';
    Require(checkedRepeat && player.GetQuestObjectiveData(QuestId, DustySpot) == Needed &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE, "Native water casts did not reach exactly 35 real targets");
    if (color)
        if (auto* ride = RideOf(player))
            Button(player, *ride, Return, nullptr);
    AdvanceFlight(player, map, 190000);
    Require(!RideOf(player) && player.GetUnitBeingMoved() == &player && player.GetExactDist(Landing) < 5.0f,
        "The kite did not return the pilot safely to Wing Nga");
    Require(player.GetSummonList(DustySpot)->empty(), "Personal Dusty Spots survived landing");
    Go(player, fung);
    Reward(player, fung, QuestId);
    Require(player.GetDailyQuestStatus(QuestId) == QUEST_STATUS_REWARDED, "Farmer Fung did not grant the real daily reward");
    std::cout << "PASS " << uint32(race) << " color " << color << " real route, 35 water targets, landing and reward\n";
}

void CheckRecovery(Map& map, Creature& wing, Creature& fung)
{
    KiteVisitor player(KeepSession(map, "Heartland recovery"), map, 3031710, fung.GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    player.SetLevel(90);
    Begin(player, wing, fung, 0);
    auto* ride = RideOf(player);
    Button(player, *ride, Return, nullptr);
    std::cout << "SITE early return spline " << ride->movespline->Duration() << " ms\n";
    AdvanceFlight(player, map, 20000);
    std::cout << "SITE early return active=" << bool(RideOf(player)) << " distance=" << player.GetExactDist(Landing)
        << " credit=" << player.GetQuestObjectiveData(QuestId, DustySpot) << '\n';
    Require(!RideOf(player) && player.GetExactDist(Landing) < 5.0f && !player.GetQuestObjectiveData(QuestId, DustySpot),
        "An early Return to Halfhill did not land cleanly or awarded credit");

    Go(player, wing);
    Hello(player, wing);
    Select(player, wing, Borrow, 0);
    Select(player, wing, Choose, 0);
    AdvanceFlight(player, map, 29000);
    Require(RideOf(player) && player.GetExactDist(Landing) > 100.0f, "The incomplete quest could not board a replacement kite and reach the fields");
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = player.FindQuestSlot(QuestId);
    player.GetSession()->HandleQuestLogRemoveQuest(abandon);
    AdvanceFlight(player, map, 2000);
    Require(!RideOf(player) && !player.GetVehicle() && player.GetExactDist(Landing) < 5.0f &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_NONE && player.GetSummonList(DustySpot)->empty(),
        "Abandoning during flight failed to land the rider and retire the private markers");

    Begin(player, wing, fung, 0);
    AdvanceFlight(player, map, 29000);
    sScriptMgr->OnPlayerBeforeLogout(&player);
    AdvanceFlight(player, map, 2000);
    Require(!RideOf(player) && !player.GetVehicle() && player.GetExactDist(Landing) < 5.0f &&
        player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetSummonList(DustySpot)->empty(),
        "Logging out mid-flight did not land and preserve the ordinary active quest");
    std::cout << "PASS early return, retry, mid-air abandonment and logout landing\n";
}

void CheckKite()
{
    LoadInputs();
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto& wing = Actor(map, WingNga, WingSpawn);
    auto& fung = Actor(map, FarmerFung, MarketSpawn);
    CheckRoute(map, wing, fung, RACE_HUMAN, 0);
    CheckRoute(map, wing, fung, RACE_ORC, 1);
    CheckRoute(map, wing, fung, RACE_HUMAN, 2);
    CheckRoute(map, wing, fung, RACE_ORC, 3);
    CheckRecovery(map, wing, fung);
}
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    UpdateFile = argv[3];
    return RunBarrensNativeProbe(3, argv, CheckKite, false);
}

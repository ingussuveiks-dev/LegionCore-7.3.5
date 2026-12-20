#define MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY
#include "NativeMulgoreCleansing.cpp"
#undef MULGORE_CLEANSING_NATIVE_SUPPORT_ONLY

#include "GossipDef.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementPackets.h"
#include "NPCPackets.h"
#include "PathGenerator.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

void AddSC_lost_isle();

namespace
{
constexpr uint32 LostIsles = 648, WildRide = 25184, RideCredit = 39335, Cart = 39329, QuestCart = 39341;
constexpr uint32 StartRide = 73759, SummonCart = 73746, CartAura = 73747, FinishRide = 73755, RideCleanup = 73766;
constexpr uint32 MinePhase = 73065, LumberYardPhase = 73756;
Position const Boarding{2058.64f, 1841.99f, 139.985f, 0.314159f};
Position const Landing{2359.14f, 1930.90f, 24.06f, 0.32f};

void LoadMineCart(char const* migration)
{
    std::string const quests = "(14245,24864,24958,25125,25184,25200,25201,25204,25213,25265)";
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE quest_template_addon SELECT * FROM legion_world.quest_template_addon WHERE ID IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute(("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN" + quests).c_str());
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(242666,242693,242692,190188)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=101796");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry=202607");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=3196");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=4720");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area SELECT * FROM legion_world.spell_area WHERE spell IN(73065,73756)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND entryorguid IN(39341,38122)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_template SELECT * FROM legion_world.creature_template");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells SELECT * FROM legion_world.npc_spellclick_spells WHERE spell_id=71917");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id=73746");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names SELECT * FROM legion_world.spell_script_names");
    for (auto const* name : {"creature_template", "smart_scripts", "spell_target_position", "spell_script_names", "spell_area", "conditions"})
    {
        auto table = WorldDatabase.Query((std::string("SHOW CREATE TABLE ") + name).c_str());
        Require(table && table->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The cart fixture requires isolated data before any mutations");
    }
    WorldDatabase.DirectExecute("ALTER TABLE spell_target_position ADD PRIMARY KEY (id)");
    WorldDatabase.DirectExecute("ALTER TABLE spell_script_names ADD UNIQUE (spell_id, ScriptName)");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=41 WHERE area=4720 AND spell=73065 AND quest_start=24958 AND quest_end=25184 AND quest_end_status=66");
    WorldDatabase.DirectExecute("UPDATE spell_area SET quest_end_status=43 WHERE area=4720 AND spell=73756 AND quest_start=25184 AND quest_end=25265 AND quest_end_status=74");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_ace' WHERE entry=38455 AND ScriptName=''");
    WorldDatabase.DirectExecute("UPDATE creature_template SET AIName='',ScriptName='npc_surrender_hatchling' WHERE entry=38457 AND ScriptName=''");
    WorldDatabase.DirectExecute("INSERT INTO conditions (SourceTypeOrReferenceId,SourceGroup,SourceEntry,SourceId,ElseGroup,"
        "ConditionTypeOrReference,ConditionTarget,ConditionValue1,ConditionValue2,ConditionValue3,NegativeCondition,ScriptName,Comment) VALUES"
        "(18,38412,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44578,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44579,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner'),"
        "(18,44580,71917,0,0,9,0,24864,0,0,0,'condition_pool_pony_hatchling_owner','Naga Hatchling - active quest and actual lure owner')");
    if (migration && *migration)
    {
        std::ifstream input(migration);
        Require(bool(input), "The staged cart migration must be readable");
        for (std::string statement; std::getline(input, statement, ';');)
            if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                WorldDatabase.DirectExecute(statement.c_str());
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    LoadMulgoreQuestTemplates(quests, 10);
    sObjectMgr->LoadNPCSpellClickSpells();
    LoadMulgoreActors();
    if (migration && *migration)
        sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellAreas();
    sSmartScriptMgr->LoadSmartAIFromDB();
    sScriptDataStore->LoadSpellScriptNames();
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_lost_isle();
    sScriptMgr->SwapScriptContext(true);
    static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{LostIsles, {}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{LostIsles, {}}});
}

void AcknowledgeTeleport(LootPlayer& player)
{
    if (!player.IsBeingTeleportedNear())
        return;
    WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
    ack.MoverGUID = player.GetGUID();
    player.GetSession()->HandleMoveTeleportAck(ack);
}

Creature* RidingCart(Player& player)
{
    auto* base = player.GetVehicleBase();
    auto* cart = base ? base->ToTempSummon() : nullptr;
    if (cart && cart->GetEntry() == Cart && cart->GetSummonerGUID() == player.GetGUID() &&
        cart->GetVehicleKit() && cart->GetVehicleKit()->GetPassenger(0) == &player)
        return cart;
    return nullptr;
}

void TickCarts(LootPlayer& player, LootPlayer& second, Map& map, uint32 duration)
{
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        for (auto* visitor : {&player, &second})
        {
            visitor->Unit::Update(100);
            AcknowledgeTeleport(*visitor);
            if (visitor->NeedPhaseRecalculate)
                visitor->GetPhaseMgr().Recalculate();
            if (visitor->NeedPhaseUpdate)
                visitor->GetPhaseMgr().Update();
            auto const guids = *visitor->GetSummonList(Cart);
            for (auto const& guid : guids)
                if (auto* cart = map.GetCreature(guid))
                    cart->Update(100);
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void RetryRide(LootPlayer& player, Creature const& offer)
{
    player.PlayerTalkClass->ClearMenus();
    WorldPackets::NPC::Hello hello{WorldPacket(CMSG_TALK_TO_GOSSIP)};
    hello.Unit = offer.GetGUID();
    player.GetSession()->HandleGossipHelloOpcode(hello);
    auto const& menu = player.PlayerTalkClass->GetGossipMenu();
    Require(menu.GetMenuItems().count(0), "The actual cart starter must offer a retry to an interrupted rider");
    WorldPackets::NPC::GossipSelectOption select{WorldPacket(CMSG_GOSSIP_SELECT_OPTION)};
    select.GossipUnit = offer.GetGUID();
    select.GossipID = menu.GetMenuId();
    select.GossipIndex = 0;
    player.GetSession()->HandleGossipSelectOption(select);
}

void CheckMineCart()
{
    LoadMineCart(std::getenv("LEGION_LOST_ISLES_MINE_MIGRATION"));
    Map map(LostIsles, 396, 0, DIFFICULTY_NONE);
    for (float x : {2058.f, 2140.f, 2240.f, 2360.f})
        for (float y : {1842.f, 1910.f, 1950.f})
            map.LoadGrid(x, y);
    auto& offer = *Spawn(map, QuestCart, 242666);
    auto& greely = *Spawn(map, 38124, 242693);
    auto& coach = *Spawn(map, 38738, 242692);
    auto& unrelatedCart = *Spawn(map, Cart, 190188);
    Require(!unrelatedCart.GetVehicleKit() && !unrelatedCart.HasQuestObjectScope(), "The unrelated static cart must retain its old behavior");
    LootPlayer player(KeepSession(map, "Wild Mine Cart Ride"), map, 361410, offer.GetPosition());
    LootPlayer second(KeepSession(map, "Independent Wild Mine Cart Ride"), map, 361411, offer.GetPosition());
    for (auto* visitor : {&player, &second})
    {
        PrepareVisitor(*visitor, RACE_GOBLIN);
        visitor->SetLevel(10);
        visitor->SetFlag(PLAYER_FIELD_PLAYER_FLAGS, PLAYER_FLAGS_NO_XP_GAIN);
        visitor->GetSession()->SetServerControlledPlayer();
        visitor->SetRewardedQuest(24958);
        VisitMulgore(*visitor, offer);
        Require(visitor->HasAura(MinePhase), "The native mine phase must expose the cart offer");
        Accept(*visitor, offer, WildRide);
        Require(!visitor->IsActiveQuest(WildRide), "The ride must require Light at the End of the Tunnel");
        visitor->SetRewardedQuest(25125);
    }
    auto const* baseline = std::getenv("LEGION_LOST_ISLES_MINE_BASELINE");
    if (baseline && std::string_view(baseline) == "1")
    {
        Accept(player, offer, WildRide);
        AcknowledgeTeleport(player);
        Require(player.GetExactDist(&Landing) < 3.0f && !RidingCart(player) && player.GetQuestStatus(WildRide) == QUEST_STATUS_INCOMPLETE &&
            !player.GetQuestObjectiveData(WildRide, RideCredit), "The old acceptance must teleport without a ride or end credit");
        std::cout << "EXPECTED COUNTERFACTUAL Quest 25184 teleports to the bottom without the required cart credit" << std::endl;
        return;
    }

    player.CastSpell(&offer, SummonCart, true);
    Require(player.GetSummonList(Cart)->empty(), "An unsolicited summon cast must not publish a cart");
    Accept(player, offer, WildRide);
    Accept(second, offer, WildRide);
    TickCarts(player, second, map, 1800);
    auto* cart = RidingCart(player);
    auto* other = RidingCart(second);
    Require(cart && other && cart != other && cart->HasQuestObjectScope() && other->HasQuestObjectScope() &&
        !second.canSeeOrDetect(cart) && !player.canSeeOrDetect(other), "Acceptance must board two independently scoped native rides");
    Require(!cart->GetCharmer() && !other->GetCharmer() && player.GetUnitBeingMoved() == &player &&
        second.GetUnitBeingMoved() == &second, "The passenger seats must leave both carts under server movement control");
    Require(!cart->movespline->Finalized() && cart->GetExactDist(&Boarding) > 10.0f,
        "The first ride must start an actual moving spline");
    cart->CastSpell(&second, FinishRide, true);
    cart->CastSpell(&player, FinishRide, true);
    Require(!player.GetQuestObjectiveData(WildRide, RideCredit) && !second.GetQuestObjectiveData(WildRide, RideCredit),
        "Invoking the exit spell during travel must not credit either rider");

    sScriptMgr->OnPlayerBeforeLogout(&second);
    TickCarts(player, second, map, 2000);
    Require(!RidingCart(second) && !second.HasAura(RideCleanup) && second.GetExactDist(&Boarding) < 3.0f &&
        !second.GetQuestObjectiveData(WildRide, RideCredit), "Logging out during travel must safely return the active attempt to the start");
    VisitMulgore(second, offer);
    RetryRide(second, offer);
    TickCarts(player, second, map, 1300);
    Require(RidingCart(second), "An interrupted player must be able to retry via the real cart offer");
    Abandon(second, WildRide);
    TickCarts(player, second, map, 1300);
    Require(!RidingCart(second) && second.GetExactDist(&Boarding) < 3.0f && !second.GetQuestObjectiveData(WildRide, RideCredit),
        "Abandoning during travel must dismiss the cart, restore the player and avoid credit");

    auto* crossing = RidingCart(player);
    Require(crossing && crossing->GetPositionX() > 2155.f && crossing->GetPositionX() < 2235.f &&
        crossing->GetPositionZ() < 129.f && !player.GetQuestObjectiveData(WildRide, RideCredit),
        "The still-boarded cart must traverse the descending track before it can earn credit");

    TickCarts(player, second, map, 22000);
    Require(!RidingCart(player) && player.GetExactDist(&Landing) < 3.0f && !player.HasAura(RideCleanup) &&
        player.GetUnitBeingMoved() == &player && player.GetQuestStatus(WildRide) == QUEST_STATUS_COMPLETE &&
        player.GetQuestObjectiveData(WildRide, RideCredit) == 1, "A real journey must award its one personal native credit and restore the player mover");
    Require(player.HasAura(LumberYardPhase) && greely.InSamePhase(&player) && !second.GetQuestObjectiveData(WildRide, RideCredit),
        "Only the arriving rider must enter the Lumber Yard phase");
    PathGenerator approach(&player);
    bool const calculated = approach.CalculatePath(greely.GetPosition());
    auto const end = approach.GetActualEndPosition();
    Require(calculated && (approach.GetPathType() & (PATHFIND_NORMAL | PATHFIND_INCOMPLETE)) &&
        greely.GetExactDist(end.x, end.y, end.z) < 3.0f, "The track endpoint must have a walkable path to Assistant Greely");
    Movement::MoveSplineInit walk(player);
    walk.MovebyPath(approach.GetPath());
    walk.SetVelocity(player.GetSpeed(MOVE_RUN));
    Require(walk.Launch() > 0, "The native walk to Greely must start");
    TickCarts(player, second, map, 4000);
    Require(player.IsWithinDistInMap(&greely, INTERACTION_DISTANCE) && player.IsWithinLOSInMap(&greely), "Greely must be reachable on foot after dismount");
    Reward(player, greely, WildRide);
    Require(player.GetQuestRewardStatus(WildRide), "The real Greely must reward the completed ride");
    Accept(player, greely, 25200);
    VisitMulgore(player, coach);
    Accept(player, coach, 25201);
    Require(player.IsActiveQuest(25200) && player.IsActiveQuest(25201), "The original two Lumber Yard follow-ups must become available");

    VisitMulgore(second, offer);
    Accept(second, offer, WildRide);
    TickCarts(player, second, map, 2000);
    Require(RidingCart(second), "After abandonment, accepting again must board a fresh cart");
    second.ExitVehicle();
    TickCarts(player, second, map, 1000);
    Require(!RidingCart(second) && second.GetExactDist(&Boarding) < 3.0f &&
        second.GetQuestStatus(WildRide) == QUEST_STATUS_INCOMPLETE && !second.GetQuestObjectiveData(WildRide, RideCredit),
        "Leaving the cart voluntarily must keep the original attempt available without awarding credit");
    std::cout << "PASS Wild Mine Cart Ride native acceptance, two scoped carts, physical movement, personal credit, interruption and reward" << std::endl;
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMineCart, false); }

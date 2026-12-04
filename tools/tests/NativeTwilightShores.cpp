#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "DisableMgr.h"
#include "GameTime.h"
#include "MoveSpline.h"
#include "MovementPackets.h"
#include "SpellPackets.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <thread>

void AddSC_twilight_shores();

namespace
{
constexpr uint32 EasternKingdoms = 0, HeroesCall = 28716, Harbor = 28238, Crossing = 28832, Highbank = 28596;
constexpr uint32 Anduin = 107574, Fargo = 44806, DockPlane = 50262, Seaplane = 50266, Pilot = 50286, Fawkes = 49022;
constexpr uint32 HarborPhase = 93310, FlightSpell = 93320;
constexpr std::array<uint32, 12> Retired{26960, 26975, 26977, 26997, 27038, 27044, 27060, 27064, 28807, 27072, 27092, 27106};
Position const Landing{-4947.77f, -6707.57f, 14.637f, 5.34462f};

void LoadTwilightShores()
{
    LoadBarrensQuests(
#include "NativeTwilightShores.inc"
        , 16);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(265840,910934,910935,152921)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid=107883");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(28716,28238,28832,28596)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(28716,28238,28832,28596)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE quest=28716");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE disables AS SELECT * FROM legion_world.disables WHERE sourceType=1 AND entry IN(26960,26975,26977,26997,27038,27044,27060,27064,28807,27072,27092,27106)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE (SourceTypeOrReferenceId=23 AND SourceGroup=1519 AND SourceEntry=1251) OR (SourceTypeOrReferenceId=18 AND SourceGroup=50262)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=1519 AND entry=1251");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry IN(50262,50266)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE vehicle_template_accessory AS SELECT * FROM legion_world.vehicle_template_accessory WHERE EntryOrAura=50266");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id=93320");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position AS SELECT * FROM legion_world.spell_target_position WHERE id IN(93320,93390)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID=50286");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    sObjectMgr->LoadItemTemplates();
    Require(sObjectMgr->LoadTrinityStrings(), "The system messages for the original quest handlers did not load");
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sObjectMgr->LoadPhaseDefinitions();
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadVehicleTemplateAccessories();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sQuestDataStore->LoadGameobjectQuestRelations();
    sConditionMgr->LoadConditions();
    sCreatureTextMgr->LoadCreatureTexts();
    DisableMgr::LoadDisables();
    sSpellMgr->LoadSpellTargetPositions();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sScriptDataStore->LoadSpellScriptNames();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{EasternKingdoms,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_twilight_shores();
    sScriptMgr->SwapScriptContext(true);
    sScriptDataStore->ValidateSpellScripts();
}

Creature& Actor(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry, "An original Twilight Shores actor is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(EasternKingdoms, entry, spawn));
    Require(actor && actor->IsAlive(), "An original Twilight Shores actor did not publish");
    return *actor;
}

void RefreshZone(Player& player)
{
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void Arrive(Player& player, WorldObject const& target)
{
    Move(player, target.GetPosition());
    RefreshZone(player);
}

void Click(Player& player, Creature const& dockPlane)
{
    WorldPackets::Spells::SpellClick click{WorldPacket(CMSG_SPELL_CLICK)};
    click.SpellClickUnitGuid = dockPlane.GetGUID();
    player.GetSession()->HandleSpellClick(click);
}

Creature* Plane(Player& player)
{
    Unit* base = player.GetVehicleBase();
    auto plane = base ? base->ToTempSummon() : nullptr;
    if (plane && plane->GetEntry() == Seaplane && plane->GetSummonerGUID() == player.GetGUID() &&
        plane->GetVehicleKit() && plane->GetVehicleKit()->GetPassenger(0) == &player)
        return plane;
    return nullptr;
}

void Tick(LootPlayer& player, LootPlayer& second, Map& map, uint32 millis)
{
    for (uint32 elapsed = 0; elapsed < millis; elapsed += 100)
    {
        for (auto visitor : {&player, &second})
        {
            visitor->Unit::Update(100);
            auto const guids = *visitor->GetSummonList(Seaplane);
            for (auto const& guid : guids)
                if (auto plane = map.GetCreature(guid))
                {
                    std::list<Creature*> pilots;
                    plane->GetCreatureListWithEntryInGrid(pilots, Pilot, 25.0f);
                    for (auto pilot : pilots)
                        if (auto summon = pilot->ToTempSummon(); summon && summon->GetSummonerGUID() == plane->GetGUID())
                            summon->Update(100);
                    plane->Update(100);
                }
            if (visitor->IsBeingTeleportedNear())
            {
                WorldPackets::Movement::MoveTeleportAck ack{WorldPacket(CMSG_MOVE_TELEPORT_ACK)};
                ack.MoverGUID = visitor->GetGUID();
                visitor->GetSession()->HandleMoveTeleportAck(ack);
                RefreshZone(*visitor);
            }
        }
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void CheckTwilightShores()
{
    LoadTwilightShores();
    Map map(EasternKingdoms, 343, 0, DIFFICULTY_NONE);
    auto placement = sObjectMgr->GetGOData(107883);
    Require(placement && placement->id == 206111, "The original Hero's Call board is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto board = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(EasternKingdoms, 206111, 107883));
    Require(board, "The Hero's Call board could not be loaded");
    auto& king = Actor(map, Anduin, 265840);
    auto& fargo = Actor(map, Fargo, 910934);
    auto& dockPlane = Actor(map, DockPlane, 910935);
    auto& fawkes = Actor(map, Fawkes, 152921);
    LootPlayer player(KeepSession(map, "Twilight Shores passenger"), map, 820, board->GetPosition());
    LootPlayer second(KeepSession(map, "Twilight Shores second passenger"), map, 821, board->GetPosition());
    PrepareVisitor(player, RACE_HUMAN);
    PrepareVisitor(second, RACE_HUMAN);
    player.SetLevel(84);
    second.SetLevel(84);
    for (uint32 quest : Retired)
        Require(DisableMgr::IsDisabledFor(DISABLE_TYPE_QUEST, quest, &player), "An original Stormwind quest removed in Legion can be accepted");
    Arrive(player, *board);
    Accept(player, *board, HeroesCall);
    Require(player.GetQuestStatus(HeroesCall) == QUEST_STATUS_COMPLETE, "The original board did not offer Hero's Call: Twilight Highlands");
    Arrive(player, king);
    Require(player.GetPhases().count(7003) && player.canSeeOrDetect(&king), "King Anduin's Legion phase was missing for the introduction");
    Reward(player, king, HeroesCall);
    Require(player.GetQuestRewardStatus(HeroesCall), "Anduin could not accept Hero's Call");
    if (player.GetQuestStatus(Harbor) == QUEST_STATUS_NONE)
        Accept(player, king, Harbor);
    Require(player.GetQuestStatus(Harbor) == QUEST_STATUS_COMPLETE, "Anduin did not offer the 7.3.5 direct harbor quest");

    Arrive(player, fargo);
    Reward(player, fargo, Harbor);
    Require(player.GetQuestRewardStatus(Harbor), "Fargo rejected the original first Twilight Shores handoff");
    if (player.GetQuestStatus(Crossing) == QUEST_STATUS_NONE)
        Accept(player, fargo, Crossing);
    Require(player.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "The original Fargo did not offer the crossing");

    Arrive(second, dockPlane);
    Click(second, dockPlane);
    Tick(player, second, map, 2500);
    Require(second.GetSummonList(Seaplane)->empty() && !second.HasAura(HarborPhase), "An unqualified onlooker launched a private seaplane");
    Arrive(second, fargo);
    second.SetRewardedQuest(Harbor);
    Accept(second, fargo, Crossing);
    Require(second.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "The original repeatable route fixture could not accept the second crossing");

    Arrive(player, dockPlane);
    Arrive(second, dockPlane);
    Click(player, dockPlane);
    Click(second, dockPlane);
    Tick(player, second, map, 3800);
    auto flight = Plane(player);
    auto parallel = Plane(second);
    Require(flight && parallel && flight != parallel && !second.canSeeOrDetect(flight) && !player.canSeeOrDetect(parallel),
        "The dock did not board the real players into independent private flights");
    auto pilot = flight->GetVehicleKit()->GetPassenger(1);
    if (!pilot || pilot->GetQuestObjectScope().lock() != flight->GetQuestObjectScope().lock() || flight->movespline->Finalized())
        std::cerr << "Pilot seat=" << (pilot ? pilot->GetEntry() : 0) << " owned="
                  << (pilot && pilot->GetQuestObjectScope().lock() == flight->GetQuestObjectScope().lock())
                  << " final=" << flight->movespline->Finalized() << '\n';
    Require(pilot && pilot->GetEntry() == Pilot && pilot->GetQuestObjectScope().lock() == flight->GetQuestObjectScope().lock() &&
        !flight->movespline->Finalized(), "Fargo did not pilot the original aircraft from his native seat");
    Require(player.GetExactDist(&Landing) > 1000.0f, "The player crossed the continent before the flight advanced");
    Require(second.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "The original quest log changed during the second flight's takeoff");
    second.ExitVehicle();
    Require(second.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "The second passenger lost the logged crossing at dismount");
    Tick(player, second, map, 1000);
    Require(!Plane(second) && !second.HasAura(HarborPhase) && second.GetExactDist(&Landing) > 1000.0f,
        "Leaving the aircraft completed the crossing or left a harbor phase");
    Require(second.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "The second passenger lost the logged crossing when coming ashore");
    Tick(player, second, map, 23000);
    Require(second.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "The first aircraft's transfer removed the other passenger's crossing from the log");
    Require(!Plane(player) && player.GetExactDist(&Landing) < 3.0f && !player.HasAura(HarborPhase),
        "The actual takeoff and acceleration did not reach the native Highbank destination");
    Require(player.IsWithinDistInMap(&fawkes, INTERACTION_DISTANCE), "The authored Highbank arrival is not beside the original receiver");
    Reward(player, fawkes, Crossing);
    Require(second.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "Rewarding the first crossing affected the other passenger's log");
    Require(player.GetQuestRewardStatus(Crossing), "Fawkes rejected Twilight Shores after the transfer");
    if (player.GetQuestStatus(Highbank) == QUEST_STATUS_NONE)
        Accept(player, fawkes, Highbank);
    Require(player.GetQuestStatus(Highbank) == QUEST_STATUS_INCOMPLETE, "Fawkes did not offer Welcome to Highbank");

    Arrive(second, dockPlane);
    Require(second.GetQuestStatus(Crossing) == QUEST_STATUS_COMPLETE, "The logged crossing disappeared when the second passenger returned to the plane");
    std::this_thread::sleep_for(std::chrono::duration<double>(second.GetSpellCooldownDelay(FlightSpell)) + 100ms);
    GameTime::UpdateGameTimers();
    Click(second, dockPlane);
    Tick(player, second, map, 2500);
    if (!Plane(second))
        std::cerr << "Retry state=" << unsigned(second.GetQuestStatus(Crossing)) << " flying=" << second.IsFlying()
                  << " taxi=" << second.isInFlight() << " transport=" << bool(second.GetVehicle())
                  << " summoned=" << second.GetSummonList(Seaplane)->size() << " visible=" << second.canSeeOrDetect(&dockPlane)
                  << " pending=" << second.HasPendingTeleport() << " distance=" << second.GetExactDist(&dockPlane)
                  << " direct cast=" << second.CastSpell(&second, FlightSpell, false) << '\n';
    Require(Plane(second), "The player could not retry the actual seaplane after going ashore");
    sScriptMgr->OnPlayerBeforeLogout(&second);
    Tick(player, second, map, 1000);
    Require(!Plane(second) && second.GetExactDist(&Landing) > 1000.0f && !second.HasAura(HarborPhase),
        "Logging out from a real flight saved the air position or fabricated a crossing");
    std::cout << "PASS native Twilight Shores Legion handoff, private piloted seaplanes, transfer, reward and retry\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckTwilightShores, false);
}

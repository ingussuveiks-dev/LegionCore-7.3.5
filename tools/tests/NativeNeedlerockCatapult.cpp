#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "QuestPackets.h"
#include "ScriptsData.h"
#include "Vehicle.h"
#include "VehiclePackets.h"

void AddSC_needlerock_catapult();

namespace
{
constexpr uint32 MapId = 646, Quest = 26755, Prior = 26632, Next = 26762, Credit = 43978;
constexpr uint32 Ride = 82261, Fire = 82294, Impact = 82297, Trogg = 43960, Fungal = 43954;

Creature* NeedlerockActor(Map& map, uint32 entry, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    if (!spawn || spawn->id != entry || spawn->mapid != MapId)
        return nullptr;
    map.LoadGrid(spawn->posX, spawn->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
}

void Board(LootPlayer& player, Creature& catapult)
{
    Move(player, catapult.GetPosition());
    WorldPackets::Spells::SpellClick packet{WorldPacket(CMSG_SPELL_CLICK)};
    packet.SpellClickUnitGuid = catapult.GetGUID();
    player.GetSession()->HandleSpellClick(packet);
    Tick(player, 200);
    catapult.Update(200);
}

void Exit(LootPlayer& player)
{
    WorldPackets::Vehicle::RequestVehicleExit packet{WorldPacket(CMSG_REQUEST_VEHICLE_EXIT)};
    player.GetSession()->HandleRequestVehicleExit(packet);
    Require(!player.GetVehicle() && player.GetUnitBeingMoved() == &player, "The original exit did not restore the driver");
}

void WaitForRideCooldown(LootPlayer& player)
{
    auto ride = sSpellMgr->GetSpellInfo(Ride);
    auto cooldown = std::max<double>(player.GetSpellCooldownDelay(Ride) * 1000.0, ride->Cooldowns.StartRecoveryTime);
    std::this_thread::sleep_for(std::chrono::milliseconds(uint32(cooldown) + 100));
    GameTime::UpdateGameTimers();
}

void FireAt(LootPlayer& player, Creature& catapult, Position const& target)
{
    catapult.RemoveCreatureSpellCooldown(Fire);
    catapult.GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellMgr->GetSpellInfo(Fire));
    catapult.SetOrientation(catapult.GetAngle(target));
    WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
    packet.Cast.SpellID = Fire;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(MapId, Fire,
        sObjectMgr->GetGenerator<HighGuid::Cast>()->Generate(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    packet.Cast.Target.SrcLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, catapult.GetPosition()};
    packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, target};
    packet.Cast.MissileTrajectory.Speed = 45.f;
    packet.Cast.MissileTrajectory.Pitch = .25f;
    player.GetSession()->HandleCastSpellOpcode(packet);
}

void Advance(LootPlayer& player, Creature& catapult)
{
    for (uint32 elapsed = 0; elapsed < 6000; elapsed += 100)
    {
        Tick(player, 100);
        catapult.Update(100);
        player.GetMap()->MoveAllCreaturesInMoveList();
    }
}

Position AimAtFungalFromItsNearestCatapult(Creature& catapult, Creature& fungal)
{
    // The Fungal Terror's center is just beyond range, but the near edge of the impact radius is reachable.
    float const angle = fungal.GetAngle(&catapult);
    Position aim(fungal.GetPositionX() + 4.f * std::cos(angle), fungal.GetPositionY() + 4.f * std::sin(angle),
        fungal.GetPositionZ());
    Require(catapult.GetExactDist(&aim) < sSpellMgr->GetSpellInfo(Impact)->GetMaxRange(false, &catapult),
        "The Fungal Terror could not be reached from the nearest stock catapult");
    return aim;
}

void Bombard(LootPlayer& player, Creature& catapult, Creature& target, int32 nextCount, Position const& aim)
{
    for (unsigned attempt = 0; target.IsAlive() && attempt != 6; ++attempt)
    {
        FireAt(player, catapult, aim);
        Advance(player, catapult);
    }
    if (target.IsAlive() || player.GetQuestObjectiveData(Quest,Credit) != nextCount)
        std::cout << "SITE target " << target.GetEntry() << " health " << target.GetHealth() << " tally "
            << player.GetQuestObjectiveData(Quest,Credit) << " distance " << catapult.GetExactDist(&target) << std::endl;
    Require(!target.IsAlive() && player.GetQuestObjectiveData(Quest,Credit) == nextCount,
        "A real catapult victim did not grant exactly one credit");
}

void FinishBombardment(LootPlayer& player, Creature& pyrium, Creature& catapult, Creature& target, int32 firstCount)
{
    for (int32 count = firstCount; count <= 30; ++count)
    {
        if (!target.IsAlive())
        {
            target.RemoveCorpse(false);
            target.Respawn(false, 0);
        }
        Require(target.IsAlive(), "The real battlefield actor could not respawn in the probe");
        Bombard(player, catapult, target, count, target.GetPosition());
    }
    Require(player.GetQuestStatus(Quest) == QUEST_STATUS_COMPLETE, "Thirty kills did not complete the objective");
    Exit(player);
    Move(player, pyrium.GetPosition());
    Reward(player, pyrium, Quest);
    Accept(player, pyrium, Next);
    Require(player.GetQuestRewardStatus(Quest) && player.IsActiveQuest(Next), "The original reward or next quest handoff failed");
    Board(player, catapult);
    Require(!player.GetVehicleBase(), "The completed route still allowed boarding");
}

void CheckCatapult()
{
    bool const baseline = std::getenv("JEWEL_ORDER_BASELINE") != nullptr;
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26632,26755,26762)");
    LoadBarrensQuests(sql.c_str(), 3);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN "
        "(154643,156179,156181,155673,154924,155678)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter "
        "WHERE quest IN(26632,26755,26762)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender "
        "WHERE quest IN(26632,26755,26762)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions "
        "WHERE (SourceTypeOrReferenceId=18 AND SourceGroup=43952) OR (SourceTypeOrReferenceId=13 AND SourceEntry=82297)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE npc_spellclick_spells AS SELECT * FROM legion_world.npc_spellclick_spells WHERE npc_entry=43952");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_script_names AS SELECT * FROM legion_world.spell_script_names WHERE spell_id IN(82294,82297)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    if (!baseline)
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_needlerock_catapult();
        sScriptDataStore->LoadSpellScriptNames();
        sScriptMgr->SwapScriptContext(true);
        sScriptDataStore->ValidateSpellScripts();
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 146900000);
    sObjectMgr->LoadNPCSpellClickSpells();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadCreatureTemplateAddons();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    if (!baseline)
        sConditionMgr->LoadConditions();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    std::unordered_map<uint32, std::vector<uint32>> maps{{MapId,{}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
    auto map = std::make_unique<Map>(MapId, 322, 0, DIFFICULTY_NONE);
    auto pyrium = NeedlerockActor(*map, 43897, 154643);
    auto catapult = NeedlerockActor(*map, 43952, 156179);
    auto southernCatapult = NeedlerockActor(*map, 43952, 156181);
    auto trogg = NeedlerockActor(*map, Trogg, 155673);
    auto fungal = NeedlerockActor(*map, Fungal, 154924);
    auto secondTrogg = NeedlerockActor(*map, Trogg, 155678);
    Require(pyrium && catapult && catapult->GetVehicleKit() && southernCatapult && southernCatapult->GetVehicleKit() &&
        trogg && fungal && secondTrogg,
        "The original questgiver, engine or battlefield actors were missing");
    LootPlayer alliance(KeepSession(*map, "Needlerock Alliance"), *map, 81, pyrium->GetPosition());
    LootPlayer horde(KeepSession(*map, "Needlerock Horde"), *map, 82, pyrium->GetPosition());
    LootPlayer visitor(KeepSession(*map, "Needlerock visitor"), *map, 83, pyrium->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);
    PrepareVisitor(visitor, RACE_HUMAN);
    for (auto player : {&alliance, &horde, &visitor})
        player->SetLevel(90);
    for (auto player : {&alliance, &horde})
    {
        Accept(*player, *pyrium, Quest);
        Require(!player->IsActiveQuest(Quest), "Pyrium skipped the original escort prerequisite");
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(Prior);
        Accept(*player, *pyrium, Quest);
        Require(player->IsActiveQuest(Quest), "Pyrium did not start the bombardment after the escort");
    }
    if (baseline)
    {
        Require(!catapult->HasSpell(Fire), "The original engine unexpectedly already had a firing action");
        std::cout << "EXPECTED COUNTERFACTUAL: both factions accepted but the original catapult had no firing action\n";
        return;
    }

    Board(visitor, *catapult);
    Require(!visitor.GetVehicleBase(), "A player without the quest boarded");
    Move(alliance, secondTrogg->GetPosition());
    alliance.DealDamage(secondTrogg, uint32(std::max(secondTrogg->GetHealth(), secondTrogg->GetHealth(&alliance)) * 2));
    Require(!secondTrogg->IsAlive() && !alliance.GetQuestObjectiveData(Quest,Credit),
        "An ordinary kill substituted for a catapult hit");
    secondTrogg->RemoveCorpse(false);
    secondTrogg->Respawn(false, 0);
    Board(alliance, *catapult);
    Require(alliance.GetVehicleBase() == catapult && alliance.GetUnitBeingMoved() == catapult &&
        catapult->GetVehicleKit()->GetPassenger(0) == &alliance && catapult->HasSpell(Fire), "The native click did not grant the firing seat");
    Board(horde, *catapult);
    Require(!horde.GetVehicleBase(), "Another player took an occupied firing seat");
    Bombard(alliance, *catapult, *trogg, 1, trogg->GetPosition());
    Require(!horde.GetQuestObjectiveData(Quest,Credit), "A rider without a shot received credit");
    Exit(alliance);
    WaitForRideCooldown(alliance);
    Board(alliance, *southernCatapult);
    Require(alliance.GetVehicleBase() == southernCatapult, "The second stock catapult did not accept the driver");
    auto fungalAim = AimAtFungalFromItsNearestCatapult(*southernCatapult, *fungal);
    Bombard(alliance, *southernCatapult, *fungal, 2, fungalAim);
    FireAt(alliance, *southernCatapult, secondTrogg->GetPosition());
    Exit(alliance);
    Board(horde, *southernCatapult);
    Require(horde.GetVehicleBase() == southernCatapult, "The released catapult did not admit the other faction");
    Advance(horde, *southernCatapult);
    Require(secondTrogg->IsAlive() && !horde.GetQuestObjectiveData(Quest,Credit) &&
        alliance.GetQuestObjectiveData(Quest,Credit) == 2, "A pending shot was transferred to a different driver");
    FinishBombardment(horde, *pyrium, *southernCatapult, *secondTrogg, 1);
    WaitForRideCooldown(alliance);
    Board(alliance, *southernCatapult);
    Require(alliance.GetVehicleBase() == southernCatapult, "The first driver could not return to the catapult");
    secondTrogg->RemoveCorpse(false);
    secondTrogg->Respawn(false, 0);
    FireAt(alliance, *southernCatapult, secondTrogg->GetPosition());
    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = alliance.FindQuestSlot(Quest);
    alliance.GetSession()->HandleQuestLogRemoveQuest(abandon);
    Advance(alliance, *southernCatapult);
    Require(secondTrogg->IsAlive() && !alliance.IsActiveQuest(Quest), "A pending shot remained active after abandonment");
    Exit(alliance);
    Move(alliance, pyrium->GetPosition());
    Accept(alliance, *pyrium, Quest);
    Require(alliance.IsActiveQuest(Quest) && !alliance.GetQuestObjectiveData(Quest,Credit), "Retry kept the abandoned tally");
    WaitForRideCooldown(alliance);
    Board(alliance, *southernCatapult);
    Require(alliance.GetVehicleBase() == southernCatapult, "Retry did not allow the Alliance driver to board");
    FinishBombardment(alliance, *pyrium, *southernCatapult, *secondTrogg, 1);
    std::cout << "PASS original seating and projectile, both targets, driver swap, restart and Pyrium's follow-up for both factions\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckCatapult, false); }

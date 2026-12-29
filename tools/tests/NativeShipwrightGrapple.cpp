#define BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY
#include "NativeToGuldan.cpp"
#undef BLADEFURY_SCOUT_NATIVE_SUPPORT_ONLY

#include "GameObjectPackets.h"
#include "DraenorShipwright.h"
#include "LootMgr.h"
#include "LootPackets.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "PhaseMgr.h"
#include "SmartScriptMgr.h"
#include "TemporarySummon.h"

void AddSC_iron_docks_blackrock_grapple();

namespace
{
constexpr uint32 Grapple = 241130, GrappleSpawn = 25145620, GrappleActor = 92109, GrappleCredit = 92112;
constexpr uint32 Roark = 91242, AllianceRoark = 11039626, HordeRoark = 11039625;
constexpr uint32 AllianceTrain = 38255, HordeTrain = 38571, AllianceHook = 38256, HordeHook = 38572;
constexpr uint32 Knar = 92191, KnarSpawn = 11039633, Blueprint = 123867, UpperRoark = 11039627;

void LoadGrapple()
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(11039625,11039626,11039627,11039633)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject SELECT * FROM legion_world.gameobject WHERE guid=25145620 OR id=231011 AND map=1116 AND areaId=7520");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template SELECT * FROM legion_world.gameobject_template WHERE entry IN(241130,231011)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_target_position SELECT * FROM legion_world.spell_target_position WHERE id IN(182725,182745,182755)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38256,38258,38572,38573)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38256,38572)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_loot_template SELECT * FROM legion_world.creature_loot_template WHERE Entry=92191");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions SELECT * FROM legion_world.phase_definitions WHERE zoneId=6721 AND entry BETWEEN 58 AND 64");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=6721 AND SourceEntry BETWEEN 58 AND 64");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE smart_scripts SELECT * FROM legion_world.smart_scripts WHERE source_type=0 AND "
        "(entryorguid IN(92109,92130,92191) OR entryorguid=91242 AND id=0)");
    for (char const* table : {"creature", "gameobject", "gameobject_template", "spell_target_position", "phase_definitions",
        "conditions", "smart_scripts", "creature_loot_template"})
    {
        auto temporary = WorldDatabase.PQuery("SHOW CREATE TABLE %s", table);
        Require(temporary && temporary->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "The grapple fixture requires private data");
    }
    ApplyMigration(std::getenv("LEGION_SHIPWRIGHT_GRAPPLE_UPDATE"));
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38254,38255,38256,38258,38570,38571,38572,38573)");
    LoadBarrensQuests(sql.c_str(), 8);
    auto predecessors = WorldDatabase.Query("SELECT ID,PrevQuestID FROM quest_template_addon WHERE ID IN(38256,38258,38572,38573)");
    Require(predecessors && predecessors->GetRowCount() == 4, "The original grapple prerequisites are missing");
    do
    {
        auto* fields = predecessors->Fetch();
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(fields[0].GetUInt32()))->prevQuests.push_back(fields[1].GetUInt32());
    } while (predecessors->NextRow());

    sObjectMgr->LoadScriptNames();
    if (std::getenv("LEGION_SHIPWRIGHT_GRAPPLE_UPDATE"))
    {
        sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
        AddSC_iron_docks_blackrock_grapple();
        sScriptMgr->SwapScriptContext(true);
    }
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadCreatureClassLevelStats();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadNPCText();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadGameObjectTemplate();
    LootIdSet drops;
    LootTemplates_Creature.LoadAndCollectLootIds(drops);
    sObjectMgr->LoadPhaseDefinitions();
    sConditionMgr->LoadConditions();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellTargetPositions();
    sSmartScriptMgr->LoadSmartAIFromDB();
    ObjectAccessor::SetGuidSize(HighGuid::Player, 360510);
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 11039900);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 25145700);
    sObjectMgr->GetGenerator<HighGuid::Creature>()->Set(11039800);
    sObjectMgr->GetGenerator<HighGuid::Item>()->Set(382560000);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    auto& vmap = *static_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager());
    vmap.InitializeThreadUnsafe({{MapId, {}}});
    vmap.setEnableLineOfSightCalc(true);
    vmap.GetLiquidFlagsPtr = &DB2Manager::GetLiquidFlags;
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId, {}}});
}

void DockPosition(Map& map, LootPlayer& player, Position const& point)
{
    MoveVisitor(map, player, point);
    player.GetZoneAndAreaId(player.m_zoneId, player.m_areaId);
    player.GetPhaseMgr().Recalculate();
    player.GetPhaseMgr().Update();
}

void ClickGrapple(LootPlayer& player, GameObject& grapple, bool reportUse = false)
{
    if (reportUse)
    {
        WorldPackets::GameObject::GameObjReportUse report{WorldPacket(CMSG_GAME_OBJ_REPORT_USE)};
        report.Guid = grapple.GetGUID();
        player.GetSession()->HandleGameobjectReportUse(report);
        return;
    }

    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = grapple.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
}

void TickGrapple(Map& map, LootPlayer& player, ObjectGuid const& anchorGuid)
{
    Tick(player, 200);
    auto* current = map.GetCreature(anchorGuid);
    if (current && !current->IsDespawn())
        current->Update(200);
    map.MoveAllCreaturesInMoveList();
    map.RemoveAllObjectsInRemoveList();
}

void AdvanceGrapple(Map& map, LootPlayer& player, ObjectGuid const& anchorGuid)
{
    for (uint32 step = 0; step < 75; ++step)
        TickGrapple(map, player, anchorGuid);
}

void CheckInterruptedJump(Map& map, LootPlayer& player, GameObject& grapple, uint32 quest, bool reportUse)
{
    ClickGrapple(player, grapple, reportUse);
    auto* anchor = DraenorShipwright::FindGrappleAnchor(player);
    Require(anchor, "The interrupted jump requires a real pending grapple");
    ObjectGuid const anchorGuid = anchor->GetGUID();
    for (uint32 step = 0; step < 75 && player.movespline->Finalized(); ++step)
        TickGrapple(map, player, anchorGuid);
    Require(!player.movespline->Finalized() && !player.GetQuestObjectiveData(quest, GrappleCredit),
        "The native jump must begin before credit and before interruption");

    player.GetMotionMaster()->Clear();
    player.StopMoving();
    AdvanceGrapple(map, player, anchorGuid);
    Require(!player.GetQuestObjectiveData(quest, GrappleCredit) && player.IsActiveQuest(quest) &&
        !DraenorShipwright::FindGrappleAnchor(player), "An interrupted jump credited the landing or left an anchor blocking the retry");
    std::cout << "PASS interrupted bunker jump grants no credit and releases the anchor for " << quest << '\n';
}

Creature& FindDockActor(LootPlayer& player, uint32 entry, uint32 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    Require(placement && placement->id == entry && placement->areaId == 7520, "The original upper-dock actor is missing");
    Map& map = *player.GetMap();
    DockPosition(map, player, {placement->posX, placement->posY, placement->posZ, placement->orientation});
    auto* actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(actor && player.InSamePhase(actor), "The original actor did not load in the player's dock phase");
    return *actor;
}

void TakeBlueprint(LootPlayer& player, Creature& knar)
{
    player.SendLoot(knar.GetGUID(), LOOT_CORPSE);
    Loot* loot = player.GetPersonalLoot(knar.GetGUID());
    if (!loot || !loot->hasItemFor(&player))
        loot = &knar.loot;
    WorldPackets::Loot::LootResponse response;
    loot->BuildLootResponse(response, &player, ALL_PERMISSION);
    auto slot = std::find_if(response.Items.begin(), response.Items.end(),
        [](auto const& entry) { return entry.Loot.ItemID == Blueprint; });
    Require(slot != response.Items.end(), "The real Admiral Knar did not offer his original quest plans");
    WorldPackets::Loot::AutoStoreLootItem lootItem{WorldPacket(CMSG_LOOT_ITEM)};
    lootItem.Loot.emplace_back(loot->GetGUID(), slot->LootListID);
    player.GetSession()->HandleAutostoreLootItemOpcode(lootItem);
    Require(player.GetItemCount(Blueprint) == 1, "The original blueprint did not reach the player's bags");
}

void CheckGrapple(bool horde)
{
    bool const fixed = std::getenv("LEGION_SHIPWRIGHT_GRAPPLE_UPDATE") != nullptr;
    uint32 const quest = horde ? HordeHook : AllianceHook;
    uint32 const previous = horde ? HordeTrain : AllianceTrain;
    uint32 const giver = horde ? HordeRoark : AllianceRoark;
    Map map(MapId, horde ? 345 : 344, 0, DIFFICULTY_NONE);
    Position const origin{8650.51f, 425.877f, 12.5143f};
    LootPlayer player(KeepSession(map, "Grapple quest owner"), map, horde ? 360501 : 360500, origin);
    LootPlayer visitor(KeepSession(map, "Unquested grapple visitor"), map, horde ? 360504 : 360503, origin);
    for (auto* subject : {&player, &visitor})
    {
        PrepareVisitor(*subject, horde ? RACE_ORC : RACE_HUMAN);
        subject->SetLevel(100);
    }
    player.SetRewardedQuest(previous);
    DockPosition(map, player, origin);
    auto* roark = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, Roark, giver));
    Require(roark && roark->hasQuest(quest), "The original Roark offer could not be reached");
    Accept(player, *roark, quest);
    Require(player.IsActiveQuest(quest), "Roark did not offer the faction grapple quest after the train event");
    Tick(player, 400);

    auto const* placement = sObjectMgr->GetGOData(GrappleSpawn);
    Require(placement && placement->id == Grapple, "The real grapple is missing");
    Position const point{placement->posX, placement->posY, placement->posZ, placement->orientation};
    DockPosition(map, player, point);
    DockPosition(map, visitor, point);
    auto* grapple = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, Grapple, GrappleSpawn));
    Require(grapple && grapple->GetGOInfo()->GetLockId() == 1852 && grapple->GetGOInfo()->goober.spell == 182725,
        "The original lock and grapple summon binding are missing");
    grapple->Update(5000);
    if (fixed)
    {
        ClickGrapple(visitor, *grapple);
        Tick(visitor, 300);
        Require(visitor.GetSummonList(GrappleActor)->empty(), "An unquested visitor published a grapple anchor");
        DockPosition(map, player, origin);
        ClickGrapple(player, *grapple, horde);
        Require(!DraenorShipwright::FindGrappleAnchor(player) && !player.GetQuestObjectiveData(quest, GrappleCredit),
            "The grapple published a rope or granted credit from outside interaction range");
        DockPosition(map, player, point);
        std::cout << "POINT grapple " << quest << " admitted " << DraenorShipwright::CanUseGrapple(player, *grapple)
            << " area " << grapple->GetAreaId() << " phase " << player.InSamePhase(grapple) << " LOS " << player.IsWithinLOSInMap(grapple)
            << " script " << sObjectMgr->GetScriptName(grapple->GetScriptId()) << '\n';
    }
    if (fixed && !horde)
    {
        ClickGrapple(player, *grapple);
        auto* old = DraenorShipwright::FindGrappleAnchor(player);
        Require(old, "The abandon case requires a real pending grapple");
        ObjectGuid const oldGuid = old->GetGUID();
        WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
        abandon.Entry = player.FindQuestSlot(quest);
        player.GetSession()->HandleQuestLogRemoveQuest(abandon);
        auto* canceled = map.GetCreature(oldGuid);
        Require(!canceled || canceled->IsQuestObjectExpired() || canceled->IsDespawn(), "The abandoned anchor retained its quest scope");
        DockPosition(map, player, origin);
        Accept(player, *roark, quest);
        DockPosition(map, player, point);
        AdvanceGrapple(map, player, oldGuid);
        Require(player.IsActiveQuest(quest) && !player.GetQuestObjectiveData(quest, GrappleCredit) && player.GetPositionZ() < 10.f,
            "The abandoned anchor moved or credited the replacement attempt");
        std::cout << "PASS abandonment discarded the old grapple before reacceptance\n";
    }
    if (fixed)
    {
        CheckInterruptedJump(map, player, *grapple, quest, horde);
        DockPosition(map, player, point);
    }
    ClickGrapple(player, *grapple, fixed && horde);
    Tick(player, 300);
    auto actors = player.GetSummonList(GrappleActor);
    Require(actors && !actors->empty(), "The real grapple click did not publish its native anchor");
    auto* anchor = map.GetCreature(*actors->begin());
    Require(anchor && anchor->GetEntry() == GrappleActor, "The owned anchor did not appear on the docks");
    ObjectGuid const anchorGuid = anchor->GetGUID();
    if (fixed)
    {
        Require(anchor->HasQuestObjectScope() && !anchor->IsQuestObjectExpired() && !visitor.canSeeOrDetect(anchor),
            "The original anchor was not published with the owner's accepted quest scope");
        ClickGrapple(player, *grapple);
        Require(player.GetSummonList(GrappleActor)->size() == 1, "The same player could queue a duplicate grapple");
    }
    std::cout << "POINT grapple " << quest << " objective immediately after click " << player.GetQuestObjectiveData(quest, GrappleCredit)
        << " player speed " << player.GetSpeed(MOVE_RUN) << " actor jump " << !anchor->movespline->Finalized() << '\n';
    Require(player.GetQuestObjectiveData(quest, GrappleCredit) == (fixed ? 0 : 1),
        "Grapple credit must distinguish the native launch from the actual arrival");
    AdvanceGrapple(map, player, anchorGuid);
    std::cout << "POINT grapple " << quest << " after authored movement player z " << player.GetPositionZ()
        << " objective " << player.GetQuestObjectiveData(quest, GrappleCredit) << '\n';
    auto const* landing = sSpellMgr->GetSpellTargetPosition(DraenorShipwright::GrappleJump);
    Require(landing && player.GetMapId() == landing->target_mapId &&
        player.GetExactDist(landing->target_X, landing->target_Y, landing->target_Z) < 1.f &&
        player.GetQuestObjectiveData(quest, GrappleCredit) == 1,
        "The original jump did not land on the upper docks");
    ClickGrapple(visitor, *grapple);
    Tick(visitor, 300);
    std::cout << "POINT visitor anchors " << visitor.GetSummonList(GrappleActor)->size() << '\n';

    auto& knar = FindDockActor(player, Knar, KnarSpawn);
    Require(knar.IsAlive(), "The original admiral is already dead");
    knar.SetLootRecipient(&player);
    knar.LowerPlayerDamageReq(knar.GetHealth());
    if (horde)
    {
        LootPet pet(player, map);
        pet.*Access(CoinPetOwner{}) = true;
        pet.Kill(&knar, false);
    }
    else
        player.Kill(&knar, false);
    Require(!knar.IsAlive(), "The original admiral did not dispatch his native death");
    TakeBlueprint(player, knar);

    auto& receiver = FindDockActor(player, Roark, UpperRoark);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestGiverGUID = receiver.GetGUID();
    reward.QuestID = quest;
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(quest) && !player.HasItemCount(Blueprint), "The original Roark did not accept the recovered plans");
    uint32 const next = horde ? 38573 : 38258;
    Accept(player, receiver, next);
    Require(player.IsActiveQuest(next), "The original Roark did not offer Nothing Remains");
    std::cout << "PASS native grapple, admiral blueprint, Roark turn-in and Nothing Remains for " << quest << '\n';
}

void CheckGrappleRoutes()
{
    LoadGrapple();
    CheckGrapple(false);
    CheckGrapple(true);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckGrappleRoutes, false); }

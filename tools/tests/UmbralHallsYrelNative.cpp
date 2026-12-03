#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "CreatureTextMgr.h"
#include "UmbralHallsYrel.h"

void AddSC_wod_dark_portal();

namespace
{
using namespace UmbralHallsYrel;

void LoadYrel()
{
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_dark_portal();
    sScriptMgr->SwapScriptContext(true);
    LoadBarrensQuests(
#include "NativeUmbralHallsYrel.inc"
        , 5);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(258913,258919)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(34434,34740,34436,34741)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(34434,34740,34436,34741)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_text AS SELECT * FROM legion_world.creature_text WHERE CreatureID IN(78994,79795)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE spell_area AS SELECT * FROM legion_world.spell_area WHERE spell=161109");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sSpellMgr->LoadSpellAreas();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sCreatureTextMgr->LoadCreatureTexts();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

Creature* FindYrel(Map& map, uint64 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == 78994 && spawn->mapid == MapId, "The original Yrel offer or receiver is missing");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto* yrel = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, 78994, guid));
    Require(yrel, "The native Yrel actor failed to load");
    return yrel;
}

void PumpEscort(LootPlayer& player, uint32 duration)
{
    Map& map = *player.GetMap();
    for (uint32 elapsed = 0; elapsed < duration; elapsed += 100)
    {
        player.Unit::Update(100);
        sScriptMgr->OnUpdate(&player, 100);
        if (auto* follower = Owned(player, Companion))
            follower->Update(100);
        map.MoveAllCreaturesInMoveList();
        map.RemoveAllObjectsInRemoveList();
    }
}

void MoveAlongCave(LootPlayer& player, uint32 quest)
{
    Move(player, Start);
    PathGenerator route(&player);
    route.SetPathLengthLimit(250.0f);
    Require(route.CalculatePath(Arrival.GetPositionX(), Arrival.GetPositionY(), Arrival.GetPositionZ(), false) &&
        (route.GetPathType() & PATHFIND_NORMAL), "The native cave path from Yrel to the upper stairs is missing");
    auto const& points = route.GetPath();
    Require(points.size() > 2, "The native cave path has too few nodes");
    for (auto const& point : points)
    {
        Position const next(point.x, point.y, point.z, player.GetOrientation());
        Move(player, next);
        uint32 zone, area;
        player.GetZoneAndAreaId(zone, area);
        Require(area == Area, "The native follow route left the Umbral Halls before credit");
        player.UpdateArea(area);
        PumpEscort(player, 1500);
        if (player.GetQuestObjectiveData(quest, Credit))
            break;
        Require(Owned(player, Companion), "Yrel vanished before reaching the upper stairs");
    }
    Require(player.GetQuestObjectiveData(quest, Credit) == 1 && player.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE,
        "Yrel did not award her one escort credit after navigating the cave");
}

void CheckYrel()
{
    LoadYrel();
    Require(sSummonPropertiesStore.LookupEntry(Properties), "The 26972 Yrel summon properties are missing");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 300000);

    Map map(MapId, 300, 0, DIFFICULTY_NONE);
    auto* yrel = FindYrel(map, 258913);
    auto* receiver = FindYrel(map, 258919);
    LootPlayer alliance(KeepSession(map, "Umbral Halls Alliance probe"), map, 570, Start);
    LootPlayer horde(KeepSession(map, "Umbral Halls Horde probe"), map, 571, Start);
    PrepareVisitor(alliance, RACE_HUMAN);
    PrepareVisitor(horde, RACE_ORC);

    for (auto* player : {&alliance, &horde})
    {
        player->SetLevel(90);
        player->SetPhaseId({3351,3352}, false);
        player->CastSpell(player, Summon, true);
        PumpEscort(*player, 1000);
        Require(!Owned(*player, Companion), "A player without the quest received a companion");
        uint32 const quest = QuestFor(*player);
        Accept(*player, *yrel, quest);
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_NONE, "Yrel bypassed the original arena prerequisite");
        const_cast<RewardedQuestSet&>(player->getRewardedQuests()).insert(34429);
        Accept(*player, *yrel, quest);
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original phased Yrel actor did not offer the escort");
        player->UpdateArea(Area);
        PumpEscort(*player, 1500);
        auto* companion = Owned(*player, Companion);
        Require(player->HasAura(Controller) && companion && companion->ToTempSummon() && IsCompanion(*companion->ToTempSummon(), *player) &&
            companion->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE, "The native aura did not publish the scoped follower");
    }
    auto allianceActor = Owned(alliance, Companion);
    auto hordeActor = Owned(horde, Companion);
    Require(allianceActor != hordeActor && allianceActor->GetQuestObjectScope().lock() != hordeActor->GetQuestObjectScope().lock(),
        "Two players shared one escort attempt");

    ObjectGuid const first = allianceActor->GetGUID();
    alliance.CastSpell(&alliance, Summon, true);
    PumpEscort(alliance, 1500);
    Require(Owned(alliance, Companion)->GetGUID() == first && !alliance.GetQuestObjectiveData(AllianceQuest, Credit),
        "The duplicate summon replaced the companion or advanced progress");
    Move(alliance, Arrival);
    PumpEscort(alliance, 10000);
    Require(!alliance.GetQuestObjectiveData(AllianceQuest, Credit), "Going ahead alone gave escort credit");
    Require(!Owned(alliance, Companion), "Yrel remained after sustained separation");
    Move(alliance, Start);
    PumpEscort(alliance, 1500);
    auto* retry = Owned(alliance, Companion);
    Require(retry && retry->GetGUID() != first, "Yrel did not recover at the original meeting point");

    WorldPackets::Quest::QuestLogRemoveQuest abandon{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    abandon.Entry = horde.FindQuestSlot(HordeQuest);
    ObjectGuid const discarded = hordeActor->GetGUID();
    horde.GetSession()->HandleQuestLogRemoveQuest(abandon);
    PumpEscort(horde, 1000);
    Require(!Owned(horde, Companion) && horde.GetQuestStatus(HordeQuest) == QUEST_STATUS_NONE,
        "A discarded attempt retained its companion");
    Accept(horde, *yrel, HordeQuest);
    horde.UpdateArea(Area);
    PumpEscort(horde, 1500);
    Require(Owned(horde, Companion) && Owned(horde, Companion)->GetGUID() != discarded, "Re-acceptance did not create an independent companion");

    MoveAlongCave(alliance, AllianceQuest);
    Require(!horde.GetQuestObjectiveData(HordeQuest, Credit), "Other faction received an escort it did not perform");
    MoveAlongCave(horde, HordeQuest);
    for (auto* player : {&alliance, &horde})
    {
        uint32 const quest = QuestFor(*player);
        Move(*player, receiver->GetPosition());
        Reward(*player, *receiver, quest);
        PumpEscort(*player, 18000);
        Require(player->GetQuestRewardStatus(quest) && !Owned(*player, Companion), "Yrel's actual receiver did not complete and clean up the escort");
    }
    std::cout << "PASS Yrel native follow and escort, both factions, independent ownership, loss, abandonment and receiver\n";
}
}

int main(int argc, char** argv)
{
    return RunBarrensNativeProbe(argc, argv, CheckYrel);
}

#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "PhaseMgr.h"

namespace
{
constexpr uint32 TwilightSkies = 28849;
constexpr uint32 Zeppelin = 26388;
constexpr uint32 Preparation = 26372;
constexpr uint32 DeparturePhase = 236;
constexpr uint32 Friz = 50367;
constexpr uint64 FrizSpawn = 14620005;

Creature* FindPlaced(Map& map, uint32 entry, uint64 guid)
{
    auto const* placement = sObjectMgr->GetCreatureData(guid);
    if (!placement || placement->mapid != map.GetId() || placement->id != entry)
        return nullptr;
    map.LoadGrid(placement->posX, placement->posY);
    return map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(map.GetId(), entry, guid));
}

void RefreshPhase(Player& player)
{
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.GetPhaseMgr().NotifyStoresReloaded();
}

void VerifyFriz()
{
    std::string quests =
#include "NativeAshranReportingQuests.inc"
        ;
    quests.replace(quests.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(26372,26388,28849)");
    LoadBarrensQuests(quests.c_str(), 3);
    auto incoming = WorldDatabase.Query("SELECT ID FROM quest_template_addon WHERE NextQuestID=26388 ORDER BY ID");
    Require(incoming && incoming->GetRowCount() == 2, "Native Zeppelin prerequisites are missing");
    do
        const_cast<Quest*>(sQuestDataStore->GetQuestTemplate(Zeppelin))->prevQuests.push_back(incoming->Fetch()[0].GetUInt32());
    while (incoming->NextRow());
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(101115,14620005)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(26372,26388,28849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(26372,26388,28849)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE phase_definitions AS SELECT * FROM legion_world.phase_definitions WHERE zoneId=16 AND entry IN(4,20)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE conditions AS SELECT * FROM legion_world.conditions WHERE SourceTypeOrReferenceId=23 AND SourceGroup=16 AND SourceEntry=20");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 14620100);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPhaseDefinitions();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    sAchievementMgr->LoadCriteriaList();
    Map map(1, 306, 0, DIFFICULTY_NONE);
    auto* krazz = FindPlaced(map, 42640, 101115);
    Require(krazz, "The original Captain Krazz is missing");
    auto* friz = FindPlaced(map, Friz, FrizSpawn);
    if (std::getenv("FRIZ_RECEIVER_BASELINE"))
    {
        Require(!friz, "The original world already contains the tower receiver");
        std::cout << "EXPECTED COUNTERFACTUAL the native Twilight Skies return lacks Friz on the platform\n";
        return;
    }
    sConditionMgr->LoadConditions();
    Require(friz && friz->GetPhases().count(DeparturePhase), "The recorded phased Friz did not publish");
    uint32 zone, area;
    map.GetZoneAndAreaId(zone, area, friz->GetPositionX(), friz->GetPositionY(), friz->GetPositionZ());
    if (zone != 16 || area != 4828)
        throw std::runtime_error("Friz placement resolves to " + std::to_string(zone) + "/" + std::to_string(area));
    LootPlayer horde(KeepSession(map, "Twilight Skies Horde"), map, 17, krazz->GetPosition());
    PrepareVisitor(horde, RACE_GOBLIN);
    horde.SetLevel(90);
    Move(horde, friz->GetPosition());
    RefreshPhase(horde);
    Require(!horde.InSamePhase(friz), "Friz became available before either preparatory breadcrumb");
    Move(horde, krazz->GetPosition());
    RefreshPhase(horde);
    Accept(horde, *krazz, TwilightSkies);
    Require(horde.GetQuestStatus(TwilightSkies) == QUEST_STATUS_COMPLETE, "Krazz did not offer the original travel quest");
    Move(horde, friz->GetPosition());
    RefreshPhase(horde);
    Require(horde.GetPhases().count(DeparturePhase) && horde.InSamePhase(friz), "Friz is still hidden for the completed breadcrumb");
    Reward(horde, *friz, TwilightSkies);
    Require(horde.GetQuestRewardStatus(TwilightSkies), "Friz did not accept the breadcrumb reward");
    RefreshPhase(horde);
    Require(horde.InSamePhase(friz) && friz->hasQuest(Zeppelin) && horde.CanTakeQuest(sQuestDataStore->GetQuestTemplate(Zeppelin), false),
        "Rewarding the breadcrumb hid Friz or stopped the Zeppelin offer");
    const_cast<RewardedQuestSet&>(horde.getRewardedQuests()).insert(Zeppelin);
    RefreshPhase(horde);
    Require(!horde.InSamePhase(friz), "The departure phase remained after the Zeppelin quest was rewarded");

    LootPlayer alternate(KeepSession(map, "Twilight Skies preparation"), map, 18, friz->GetPosition());
    PrepareVisitor(alternate, RACE_ORC);
    alternate.SetLevel(90);
    const_cast<RewardedQuestSet&>(alternate.getRewardedQuests()).insert(Preparation);
    RefreshPhase(alternate);
    Require(alternate.InSamePhase(friz), "Pre-Flight Checklist route did not reveal Friz");

    LootPlayer alliance(KeepSession(map, "Twilight Skies Alliance"), map, 19, friz->GetPosition());
    PrepareVisitor(alliance, RACE_HUMAN);
    alliance.SetLevel(90);
    const_cast<RewardedQuestSet&>(alliance.getRewardedQuests()).insert(Preparation);
    RefreshPhase(alliance);
    Require(!alliance.InSamePhase(friz), "The Horde departure phase leaked to Alliance");
    std::cout << "PASS 28849 original giver, faction gate, both Friz phase routes, turn-in and Zeppelin offer\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, VerifyFriz, false); }
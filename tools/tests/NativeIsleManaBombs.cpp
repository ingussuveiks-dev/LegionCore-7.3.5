#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"

namespace
{
constexpr uint32 MapId = 1064;
constexpr std::array<std::pair<uint32, uint32>, 9> Placements =
{{
    {547402, 218734}, {547403, 218734}, {547404, 218734}, {547406, 218736}, {547407, 218735},
    {547408, 218731}, {547410, 218731}, {547411, 218732}, {547412, 218733}
}};

void Click(LootPlayer& player, GameObject const& bomb)
{
    player.SetMovedUnit(&player);
    WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
    packet.Guid = bomb.GetGUID();
    player.GetSession()->HandleGameObjectUse(packet);
}

Creature& FindGiver(Map& map, uint32 entry, uint32 guid)
{
    auto spawn = sObjectMgr->GetCreatureData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == MapId, "The original daily questgiver spawn must be present");
    map.LoadGrid(spawn->posX, spawn->posY);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, entry, guid));
    Require(giver, "The original daily questgiver did not enter the map");
    return *giver;
}

GameObject& FindBomb(Map& map, uint32 guid, uint32 entry)
{
    auto spawn = sObjectMgr->GetGOData(guid);
    Require(spawn && spawn->id == entry && spawn->mapid == MapId, "The archived bomb placement did not load");
    map.LoadGrid(spawn->posX, spawn->posY);
    uint32 zone = 0, area = 0;
    map.GetZoneAndAreaId(zone, area, spawn->posX, spawn->posY, spawn->posZ);
    std::cout << "SITE " << guid << " zone=" << zone << " area=" << area << '\n';
    Require(zone == spawn->zoneId && area == spawn->areaId, "The restored spawn does not match the Legion area data");
    auto bomb = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, entry, guid));
    Require(bomb && bomb->GetGOInfo()->GetLockId() == 43, "The bomb did not retain the native lock");
    bomb->Update(10000);
    Require(bomb->isSpawned() && bomb->getLootState() == GO_READY, "The bomb did not initialize");
    return *bomb;
}

void Approach(LootPlayer& player, GameObject& bomb)
{
    for (float angle : {0.f, 1.57f, 3.14f, 4.71f})
    {
        Position pos = bomb.GetPosition();
        pos.m_positionX += 1.1f * std::cos(angle);
        pos.m_positionY += 1.1f * std::sin(angle);
        auto height = bomb.GetMap()->GetWaterOrGroundLevel({}, pos.GetPositionX(), pos.GetPositionY(),
            pos.GetPositionZ() + 1.f, nullptr, true, &player);
        if (height <= INVALID_HEIGHT || std::abs(height - pos.GetPositionZ()) > 2.5f)
            continue;
        pos.m_positionZ = height + .05f;
        Move(player, pos);
        if (player.IsWithinLOSInMap(&bomb))
            return;
    }

    std::cout << "SITE missing a supported approach to " << bomb.GetDBTableGUIDLow() << " at " <<
        bomb.GetPositionX() << ',' << bomb.GetPositionY() << ',' << bomb.GetPositionZ() << '\n';
    throw std::runtime_error("The archived bomb is outside reachable terrain");
}

void CheckRoute(Map& map, uint8 race, bool alliance)
{
    uint32 const quest = alliance ? 32635 : 32300;
    auto& giver = alliance ? FindGiver(map, 67992, 220693) : FindGiver(map, 67663, 216803);
    Group group;
    LootPlayer main(KeepSession(map, "Bomb disarm"), map, quest, giver.GetPosition());
    LootPlayer rival(KeepSession(map, "Bomb disarm companion"), map, quest + 10, giver.GetPosition());
    LootPlayer outsider(KeepSession(map, "Bomb disarm visitor"), map, quest + 20, giver.GetPosition());
    for (auto player : {&main, &rival, &outsider})
    {
        PrepareVisitor(*player, race);
        player->SetLevel(90);
    }

    for (auto player : {&main, &rival})
    {
        Accept(*player, giver, quest);
        Require(player->GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE, "The original daily could not be accepted");
        player->SetGroup(&group, 0);
    }
    for (auto const& [guid, entry] : Placements)
    {
        if (alliance != (entry <= 218733))
            continue;
        auto& bomb = FindBomb(map, guid, entry);
        Require(bomb.GetGOInfo()->goober.questID == quest, "The bomb was not associated with its real daily");
        if (main.GetQuestObjectiveData(quest, entry))
        {
            Approach(main, bomb);
            Click(main, bomb);
            Require(bomb.getLootState() == GO_READY, "A second bomb for an already credited location was consumed");
            continue;
        }
        Move(main, giver.GetPosition());
        Click(main, bomb);
        Require(!main.GetQuestObjectiveData(quest, entry) && bomb.getLootState() == GO_READY, "A distant bomb could be disarmed");
        Approach(outsider, bomb);
        Require(!bomb.ActivateToQuest(&outsider), "A visitor saw an active quest marker on the bomb");
        Click(outsider, bomb);
        Require(bomb.getLootState() == GO_READY, "A visitor without the daily set off a bomb");

        Approach(main, bomb);
        Approach(rival, bomb);
        Require(bomb.ActivateToQuest(&main), "The current uncredited bomb was missing its quest interaction");
        Click(main, bomb);
        Require(main.GetQuestObjectiveData(quest, entry) == 1 && bomb.getLootState() == GO_ACTIVATED,
            "The original bomb action did not count exactly once");
        Click(main, bomb);
        Click(rival, bomb);
        Require(main.GetQuestObjectiveData(quest, entry) == 1 &&
            !rival.GetQuestObjectiveData(quest, entry), "The same disarm was accepted twice or counted for a bystander");
    }
    for (auto player : {&main, &rival})
        player->SetGroup(nullptr);
    Require(main.GetQuestStatus(quest) == QUEST_STATUS_COMPLETE, "The three distinct disarms did not complete the daily");
    Move(main, giver.GetPosition());
    Reward(main, giver, quest);
    Require(main.GetDailyQuestStatus(quest) == QUEST_STATUS_REWARDED, "The original actor did not reward the daily");
    std::cout << "PASS three separate mana bomb objectives, original questgiver and daily reward for " << quest << '\n';
}

void CheckBombs()
{
    auto count = WorldDatabase.Query("SELECT COUNT(*) FROM gameobject WHERE map=1064 AND id BETWEEN 218731 AND 218736");
    Require(bool(count), "Could not read the number of placed bombs");
    if (std::getenv("JEWEL_ORDER_BASELINE"))
    {
        Require(count->Fetch()[0].GetUInt32() == 0, "The unmodified data unexpectedly had deployed bombs");
        std::cout << "EXPECTED COUNTERFACTUAL: all six bomb objectives lacked placed objects\n";
        return;
    }
    Require(count->Fetch()[0].GetUInt32() == Placements.size(), "The nine archived bombs must be present once");

    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    LoadGameObjectModelList(sWorld->GetDataPath());
    if (std::getenv("OPTIONAL_OBJECTIVES_GEOMETRY"))
    {
        Map map(MapId, 320, 0, DIFFICULTY_NONE);
        auto positions = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z FROM gameobject "
            "WHERE map=1064 AND id BETWEEN 218731 AND 218736 ORDER BY guid");
        Require(bool(positions), "The archived positions are required for the native area lookup");
        do
        {
            auto row = positions->Fetch();
            uint32 zone = 0, area = 0;
            map.GetZoneAndAreaId(zone, area, row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat());
            std::cout << "SITE " << row[0].GetUInt32() << " zone=" << zone << " area=" << area << '\n';
        } while (positions->NextRow());
        return;
    }

    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(32300,32635) ORDER BY ID");
    LoadBarrensQuests(sql.c_str(), 2);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(216803,220693)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE map=1064 AND id BETWEEN 218731 AND 218736");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(32300,32635)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(32300,32635)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 221000);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 548000);
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    Map map(MapId, 320, 0, DIFFICULTY_NONE);
    CheckRoute(map, RACE_HUMAN, true);
    CheckRoute(map, RACE_ORC, false);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckBombs, false); }

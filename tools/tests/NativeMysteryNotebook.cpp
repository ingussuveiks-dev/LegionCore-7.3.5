#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#undef BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "Garrison.h"
#include "GarrisonMap.h"
#include "MapInstanced.h"
#include <fstream>

struct NotebookEstateAccess
{
    using Type = Garrison* Player::*;
    friend Type Access(NotebookEstateAccess);
};
template struct FixtureAccess<NotebookEstateAccess, &Player::_garrison>;

namespace
{
struct NotebookRoute
{
    uint32 Quest, Next, MapId, Giver, Receiver;
    uint64 GiverSpawn, ReceiverSpawn;
    uint8 Race;
};

constexpr NotebookRoute Alliance{38344, 38345, 1159, 91589, 6294, 261361, 82048, RACE_HUMAN};
constexpr NotebookRoute Horde{38306, 38346, 1153, 91072, 6566, 261198, 135693, RACE_ORC};

class NotebookEstate : public Garrison
{
public:
    explicit NotebookEstate(Player& owner) : Garrison(&owner) { }

    void SetTier(uint32 map, uint8 tier)
    {
        uint32 siteId = 0;
        for (auto const* site : sGarrSiteLevelStore)
            if (site->MapID == map && site->GarrLevel == 3)
                siteId = site->GarrSiteID;
        Require(siteId, "Missing native faction garrison site");
        for (auto const* site : sGarrSiteLevelStore)
            if (site->GarrSiteID == siteId && site->GarrLevel == tier)
            {
                _siteLevel[GARRISON_TYPE_GARRISON] = site;
                return;
            }
        Require(false, "Missing native Draenor garrison site level");
    }
};

Position OriginalPosition(Map& map, uint32 entry, uint64 spawn)
{
    auto placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->id == entry && placement->mapid == map.GetId(), "Missing original notebook actor placement");
    map.LoadGrid(placement->posX, placement->posY);
    return {placement->posX, placement->posY, placement->posZ, placement->orientation};
}

void LoadNotebooks(char const* migration)
{
    std::string sql =
#include "NativeAshranReportingQuests.inc"
        ;
    sql.replace(sql.find(" WHERE ID IN"), std::string::npos, " WHERE ID IN(38306,38344,38345,38346)");
    LoadBarrensQuests(sql.c_str(), 4);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature SELECT * FROM legion_world.creature WHERE guid IN(82048,135693,261198,261361)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter SELECT * FROM legion_world.creature_queststarter WHERE quest IN(38306,38344,38345,38346)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender SELECT * FROM legion_world.creature_questender WHERE quest IN(38306,38344,38345,38346)");
    auto shadow = WorldDatabase.Query("SHOW CREATE TABLE creature_queststarter");
    Require(shadow && shadow->Fetch()[1].GetString().starts_with("CREATE TEMPORARY TABLE"), "Notebook regression requires a private relation table");
    WorldDatabase.DirectExecute("DELETE FROM creature_queststarter WHERE id=91072 AND quest=38306");
    if (migration)
    {
        std::ifstream contents(migration);
        Require(bool(contents), "The staged notebook migration was not found");
        std::string body((std::istreambuf_iterator<char>(contents)), {});
        for (uint32 pass = 0; pass < 2; ++pass)
        {
            std::istringstream statements(body);
            for (std::string statement; std::getline(statements, statement, ';');)
                if (statement.find_first_not_of(" \t\r\n") != std::string::npos)
                    WorldDatabase.DirectExecute(statement.c_str());
            auto receipt = WorldDatabase.Query("SELECT COUNT(*) FROM creature_queststarter WHERE id=91072 AND quest=38306");
            Require(receipt && receipt->Fetch()[0].GetUInt32() == 1, "The original Horde offer should exist once after either application");
        }
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadScriptNames();
    sObjectMgr->LoadCreatureTemplates();
    sObjectMgr->LoadTrinityStrings();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    sAchievementMgr->LoadCriteriaList();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 400000);
    sObjectMgr->LoadCreatures();
    std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}, {1116, {}}, {1153, {}}, {1159, {}}};
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
}

void CheckRoute(NotebookRoute const& route, uint64 guid, bool fixed, bool expectOffer)
{
    MapInstanced parent(route.MapId, 320);
    GarrisonMap garrison(route.MapId, 320, guid, &parent, ObjectGuid::Create<HighGuid::Player>(guid));
    Map city(0, 320, 0, DIFFICULTY_NONE);
    auto const origin = OriginalPosition(garrison, route.Giver, route.GiverSpawn);
    auto const destination = OriginalPosition(city, route.Receiver, route.ReceiverSpawn);
    LootPlayer player(KeepSession(garrison, "Mystery Notebook courier"), garrison, guid, origin);
    PrepareVisitor(player, route.Race);
    auto* giverActor = player.FindNearestCreature(route.Giver, 10.0f);
    Require(giverActor && giverActor->GetDBTableGUIDLow() == route.GiverSpawn, "The original garrison giver did not publish");
    Creature& giver = *giverActor;
    auto* receiverActor = city.GetCreature(ObjectGuid::Create<HighGuid::Creature>(city.GetId(), route.Receiver, route.ReceiverSpawn));
    Require(receiverActor && receiverActor->IsAlive(), "The original capital curator did not publish");
    Creature& receiver = *receiverActor;
    auto* quest = sQuestDataStore->GetQuestTemplate(route.Quest);
    Require(quest, "Missing native notebook quest");
    NotebookEstate estate(player);
    struct Detach
    {
        LootPlayer& Owner;
        ~Detach() { Owner.*Access(NotebookEstateAccess{}) = nullptr; Owner.GetSession()->SetPlayer(nullptr); }
    } detach{player};
    player.SetLevel(100);
    if (fixed)
    {
        Require(!player.CanSeeStartQuest(quest), "The offer appeared without a garrison");
        Accept(player, giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The notebook accepted without a garrison");
        player.*Access(NotebookEstateAccess{}) = &estate;
        estate.SetTier(route.MapId, 2);
        Require(!player.CanSeeStartQuest(quest), "The offer appeared at tier two");
        Accept(player, giver, route.Quest);
        Require(!player.IsActiveQuest(route.Quest), "The notebook accepted at tier two");

        LootPlayer visitor(KeepSession(garrison, "Mystery Notebook visitor"), garrison, guid + 4, giver.GetPosition());
        PrepareVisitor(visitor, route.Race);
        visitor.SetLevel(100);
        NotebookEstate visitorEstate(visitor);
        visitorEstate.SetTier(route.MapId, 3);
        Detach detachVisitor{visitor};
        visitor.*Access(NotebookEstateAccess{}) = &visitorEstate;
        Require(!visitor.CanSeeStartQuest(quest), "The offer appeared in another player's garrison");
        Accept(visitor, giver, route.Quest);
        Require(!visitor.IsActiveQuest(route.Quest), "The notebook accepted in another player's garrison");
    }
    else if (expectOffer)
    {
        Require(player.CanSeeStartQuest(quest) && player.CanTakeQuest(quest, false),
            "The original Alliance offer was expected to miss its personal tier-three property");
        std::cout << "EXPECTED COUNTERFACTUAL the original Alliance offer ignored the garrison tier\n";
    }

    estate.SetTier(route.MapId, 3);
    player.*Access(NotebookEstateAccess{}) = &estate;
    player.SetLevel(99);
    Accept(player, giver, route.Quest);
    Require(!player.IsActiveQuest(route.Quest), "The notebook accepted below its native level");
    player.SetLevel(100);
    Accept(player, giver, route.Quest);
    if (!expectOffer)
    {
        Require(!giver.hasQuest(route.Quest) && !player.IsActiveQuest(route.Quest), "Expected absent original Horde notebook offer");
        std::cout << "EXPECTED COUNTERFACTUAL the genuine Drix did not offer Mystery Notebook\n";
        return;
    }

    Require(giver.hasQuest(route.Quest) && player.GetQuestStatus(route.Quest) == QUEST_STATUS_COMPLETE,
        "The original garrison giver did not provide the objective-free notebook delivery");
    Require(!player.HasItemCount(122572) && !player.HasItemCount(122573), "The delivery issued a test-realm journal item");
    Reward(player, giver, route.Quest);
    Require(!player.GetQuestRewardStatus(route.Quest), "The garrison giver accepted a delivery bound for the capital");

    player.Unit::RemoveFromWorld();
    player.RemoveFromGrid();
    player.ResetMap();
    player.SetMap(&city);
    player.Relocate(destination);
    player.GetSession()->SetMap(&city);
    city.AddToGrid(static_cast<Player*>(&player), Cell(Trinity::ComputeCellCoord(player.GetPositionX(), player.GetPositionY())));
    player.Unit::AddToWorld();
    Accept(player, receiver, route.Next);
    Require(!player.IsActiveQuest(route.Next), "Numismatics ignored the original notebook prerequisite");
    Reward(player, receiver, route.Quest);
    Require(player.GetQuestRewardStatus(route.Quest), "The original heirloom curator did not reward the notebook delivery");
    Accept(player, receiver, route.Next);
    Require(player.IsActiveQuest(route.Next), "The original curator did not offer Numismatics after the delivery");
    std::cout << "PASS Mystery Notebook " << route.Quest << ", original garrison and capital actors, genuine reward and Numismatics offer\n";
}

void CheckMysteryNotebooks()
{
    char const* migration = std::getenv("LEGION_MYSTERY_NOTEBOOK_MIGRATION");
    LoadNotebooks(migration);
    CheckRoute(Alliance, 6601991, migration != nullptr, true);
    CheckRoute(Horde, 6601992, migration != nullptr, migration != nullptr);
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckMysteryNotebooks, false); }

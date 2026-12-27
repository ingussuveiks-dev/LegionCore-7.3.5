#define IMPOSTER_RETURN_NATIVE_SUPPORT_ONLY
#include "NativeImposterReturn.cpp"
#include "GameObjectPackets.h"
#include "OpenSSLCrypto.h"
#include "PathGenerator.h"
#include "QueryPackets.h"
#include "WorldSocket.h"

struct PosterPacketQueueTag { using Type = MPSCQueue<EncryptablePacket> WorldSocket::*; friend Type Access(PosterPacketQueueTag); };
template struct FixtureAccess<PosterPacketQueueTag, &WorldSocket::_bufferQueue>;

namespace
{
constexpr uint32 Poster = 252347;
constexpr uint32 PosterPage = 5410;

struct PosterSite
{
    uint64 Spawn;
    uint32 Area;
    Position Street;
    Position ReadFrom;
    Position TooFar;
};

PosterSite const TradeDistrict{11712130, 5148, {-8843.f, 620.f, 93.525f}, {-8844.5f, 621.f, 93.856f}, {-8828.f, 622.f, 94.2f}};
PosterSite const Si7{11712131, 5149, {-8746.f, 379.f, 101.02f}, {-8748.8f, 374.4f, 101.04f}, {-8738.f, 386.f, 98.2f}};

struct PosterSession
{
    explicit PosterSession(boost::asio::io_context& context)
        : Peer(context), Socket(Open(context)),
          Session(0, "Wanted poster fixture", Socket, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {})
    {
        Session.AddInstanceConnection(Socket);
    }

    std::vector<std::unique_ptr<EncryptablePacket>> Receive(uint32 opcode)
    {
        std::vector<std::unique_ptr<EncryptablePacket>> matches;
        auto& queue = Socket.get()->*Access(PosterPacketQueueTag{});
        EncryptablePacket* queued = nullptr;
        while (queue.Dequeue(queued))
        {
            std::unique_ptr<EncryptablePacket> packet(queued);
            if (packet->GetOpcode() == opcode)
                matches.push_back(std::move(packet));
        }
        return matches;
    }

    boost::asio::ip::tcp::socket Peer;
    std::shared_ptr<WorldSocket> Socket;
    WorldSession Session;

private:
    std::shared_ptr<WorldSocket> Open(boost::asio::io_context& context)
    {
        using boost::asio::ip::tcp;
        tcp::acceptor acceptor(context, {boost::asio::ip::address_v4::loopback(), 0});
        Peer.connect(acceptor.local_endpoint());
        return std::make_shared<WorldSocket>(acceptor.accept());
    }
};

void LoadPosterData(char const* tradeMigration, char const* si7Migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("gameobject", "guid IN(108051,108499,11712130,11712131) OR id=252347");
    ShadowTable("page_text", "ID IN(5410,5411,5412)");
    ImposterReturnFixture::ReplayMigration(tradeMigration);
    if (si7Migration)
    {
        ImposterReturnFixture::ReplayMigration(si7Migration);
        ImposterReturnFixture::ReplayMigration(si7Migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameobjects();
    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, Si7.Spawn + 1);
}

void CheckPoster(Map& map, GameObject& poster, PosterSite const& site)
{
    auto const* page = sObjectMgr->GetPageText(PosterPage);
    auto const* info = poster.GetGOInfo();
    Require(info->type == GAMEOBJECT_TYPE_TEXT && info->displayId == 35959 && info->text.pageID == PosterPage &&
        info->text.pageMaterial == 1 && page && !page->NextPageID && !page->Text.empty(), "The real text object must retain its Legion model and readable page");
    Require(poster.HasPhaseId(Phase) && poster.GetAreaId() == site.Area && poster.isSpawned() &&
        poster.GetGoState() == GO_STATE_READY, "The phased poster did not publish in the expected Stormwind district");

    float wallX, wallY, wallZ;
    float const x = poster.GetPositionX(), y = poster.GetPositionY(), z = poster.GetPositionZ();
    float const nx = std::cos(poster.GetOrientation()), ny = std::sin(poster.GetOrientation());
    Require(VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(
        0, x + 0.75f * nx, y + 0.75f * ny, z, x - 0.45f * nx, y - 0.45f * ny, z, wallX, wallY, wallZ, 0.f),
        "Expected the original masonry directly behind the poster");
    float const clearance = (x - wallX) * nx + (y - wallY) * ny;
    Require(clearance > 0.03f && clearance < 0.35f, "The poster must sit just outside the original masonry");
    std::cout << "WALL " << site.Spawn << " clearance " << clearance << " yards\n";

    OpenSSLCrypto::threadsSetup(boost::filesystem::path("."));
    std::shared_ptr<void> provider(nullptr, [](void*) { OpenSSLCrypto::threadsCleanup(); });
    boost::asio::io_context context;
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        PosterSession observer(context);
        RolePlayer player(observer.Session, map, 361463 + race, site.ReadFrom, race);
        player.UpdateZone(1519, site.Area);
        player.SetPhaseId({7435}, false);
        auto use = [&]
        {
            WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
            packet.Guid = poster.GetGUID();
            observer.Session.HandleGameObjectUse(packet);
            return observer.Receive(SMSG_PAGE_TEXT);
        };
        Require(!player.canSeeOrDetect(&poster) && use().empty(), "An ordinary Stormwind visitor could read the quest poster");

        player.Accept(false);
        player.SetPhaseId({Phase}, false);
        PathGenerator approach(&player);
        Require(approach.CalculatePath(site.Street, site.ReadFrom) && approach.GetPathType() == PATHFIND_NORMAL &&
            player.canSeeOrDetect(&poster) && player.IsWithinLOSInMap(&poster) &&
            poster.IsWithinDistInMap(&player, poster.GetInteractionDistance()),
            "The poster is unreachable from the adjacent approach");
        auto notifications = use();
        Require(notifications.size() == 1, "The ordinary interaction did not open one poster");
        ObjectGuid read;
        *notifications.front() >> read;
        Require(read == poster.GetGUID(), "The interaction did not open the actual poster");

        WorldPackets::Query::QueryPageText query{WorldPacket(CMSG_QUERY_PAGE_TEXT)};
        query.PageTextID = PosterPage;
        query.ItemGUID = poster.GetGUID();
        observer.Session.HandleQueryPageText(query);
        auto replies = observer.Receive(SMSG_QUERY_PAGE_TEXT_RESPONSE);
        Require(replies.size() == 1, "The page query did not send one response");
        auto& response = *replies.front();
        uint32 id, count, pageId, next;
        int32 condition;
        uint8 flags;
        response >> id;
        Require(id == PosterPage && response.ReadBit(), "The page query did not resolve the poster's page");
        response.ResetBitPos();
        response >> count >> pageId >> next >> condition >> flags;
        auto const length = response.ReadBits(12);
        response.ResetBitPos();
        Require(count == 1 && pageId == PosterPage && next == 0 && condition == 0 && flags == 0 &&
            response.ReadString(length) == page->Text, "The actual page packet did not contain the stored notice");
        Require(!player.GetQuestObjectiveData(Imposter, 111189) && !player.GetQuestObjectiveData(Imposter, 111190) &&
            !player.GetQuestObjectiveData(Imposter, Credit) && player.GetQuestStatus(Imposter) == QUEST_STATUS_INCOMPLETE,
            "Reading the poster altered quest progress");

        player.Move(site.TooFar);
        Require(use().empty(), "The poster opened from outside interaction range");
        player.Move(site.ReadFrom);
        player.SetPhaseId({7435}, false);
        Require(!player.canSeeOrDetect(&poster) && use().empty(), "Losing the quest phase failed to hide the poster");
    }
    std::cout << "PASS Wanted poster " << site.Spawn << " model, native approach, phase, range, page packets and quest progress\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* tradeMigration = std::getenv("LEGION_IMPOSTER_WANTED_POSTER_MIGRATION");
        auto const* si7Migration = std::getenv("LEGION_IMPOSTER_SI7_POSTER_MIGRATION");
        Require(tradeMigration, "Missing the released Trade District poster migration");
        LoadPosterData(tradeMigration, si7Migration);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(TradeDistrict.Street.GetPositionX(), TradeDistrict.Street.GetPositionY());
        auto* trade = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, Poster, TradeDistrict.Spawn));
        Require(trade, "The released Trade District poster did not load");
        CheckPoster(map, *trade, TradeDistrict);

        map.LoadGrid(Si7.Street.GetPositionX(), Si7.Street.GetPositionY());
        auto* poster = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, Poster, Si7.Spawn));
        if (!si7Migration)
        {
            Require(!poster, "The baseline already has the SI:7 poster");
            std::cout << "COUNTERFACTUAL the native poster exists in Trade District, with no placement by the SI:7 arch\n";
        }
        else
        {
            Require(poster, "The SI:7 migration did not publish the text object");
            CheckPoster(map, *poster, Si7);
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close();
    MySQL::Library_End();
    return status;
}

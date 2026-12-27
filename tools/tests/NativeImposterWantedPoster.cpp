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
constexpr uint64 PosterSpawn = 11712130;
constexpr uint32 PosterPage = 5410;
constexpr uint32 TradeDistrict = 5148;
Position const Street{-8843.f, 620.f, 93.525f};
Position const ReadFrom{-8844.5f, 621.f, 93.856f};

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

void LoadPosterData(char const* migration)
{
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    ShadowTable("gameobject", "guid=108051 OR id=252347 OR guid=11712130");
    ShadowTable("page_text", "ID IN(5410,5411,5412)");
    if (migration)
    {
        ImposterReturnFixture::ReplayMigration(migration);
        ImposterReturnFixture::ReplayMigration(migration);
    }
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameobjects();
    DisableMgr::LoadDisables();
    LoadRandomEnchantmentsTable();
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sQuestDataStore->LoadQuests();
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, PosterSpawn + 1);
}

void CheckPoster(Map& map, GameObject& poster)
{
    auto const* page = sObjectMgr->GetPageText(PosterPage);
    auto const* info = poster.GetGOInfo();
    Require(info->type == GAMEOBJECT_TYPE_TEXT && info->displayId == 35959 && info->text.pageID == PosterPage &&
        info->text.pageMaterial == 1 && page && !page->NextPageID && !page->Text.empty(), "The real text object must retain its Legion model and readable page");
    Require(poster.HasPhaseId(Phase) && poster.GetAreaId() == TradeDistrict && poster.isSpawned() &&
        poster.GetGoState() == GO_STATE_READY, "The phased poster did not publish at the Trade District site");

    float wallX, wallY, wallZ;
    float const x = poster.GetPositionX(), y = poster.GetPositionY(), z = poster.GetPositionZ();
    Require(VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(
        0, x + 0.75f, y, z, x - 0.45f, y, z, wallX, wallY, wallZ, 0.f) &&
        x - wallX > 0.03f && x - wallX < 0.35f, "The poster must sit just outside the original masonry");
    std::cout << "WALL setback " << x - wallX << " yards\n";

    OpenSSLCrypto::threadsSetup(boost::filesystem::path("."));
    std::shared_ptr<void> provider(nullptr, [](void*) { OpenSSLCrypto::threadsCleanup(); });
    boost::asio::io_context context;
    for (uint8 race : {RACE_HUMAN, RACE_ORC})
    {
        PosterSession observer(context);
        RolePlayer player(observer.Session, map, 361463 + race, ReadFrom, race);
        player.UpdateZone(1519, TradeDistrict);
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
        Require(approach.CalculatePath(Street, ReadFrom) && approach.GetPathType() == PATHFIND_NORMAL &&
            player.canSeeOrDetect(&poster) && player.IsWithinLOSInMap(&poster) &&
            poster.IsWithinDistInMap(&player, poster.GetInteractionDistance()),
            "The poster is unreachable from the actual Trade District street");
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

        player.Move({-8828.f, 622.f, 94.2f});
        Require(use().empty(), "The poster opened from outside interaction range");
        player.Move(ReadFrom);
        player.SetPhaseId({7435}, false);
        Require(!player.canSeeOrDetect(&poster) && use().empty(), "Losing the quest phase failed to hide the poster");
    }
    std::cout << "PASS Wanted poster model, native street approach, phase, range, page packets and quest progress\n";
}
}

int main(int argc, char** argv)
{
    int status = EXIT_SUCCESS;
    try
    {
        InitializePrivateImposterFixture(argc, argv);
        auto const* migration = std::getenv("LEGION_IMPOSTER_WANTED_POSTER_MIGRATION");
        LoadPosterData(migration);
        std::unordered_map<uint32, std::vector<uint32>> maps{{0, {}}};
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe(maps);
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe(maps);
        Map map(0, 0, 0, DIFFICULTY_NONE);
        map.LoadGrid(Street.GetPositionX(), Street.GetPositionY());
        auto* poster = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(0, Poster, PosterSpawn));
        if (migration)
        {
            Require(poster, "Loading the staged SQL did not publish the text object");
            CheckPoster(map, *poster);
        }
        else
        {
            Require(!poster && !sObjectMgr->GetPageText(PosterPage), "The baseline already has the poster or its page");
            std::cout << "COUNTERFACTUAL the native poster template has no Stormwind spawn or readable page\n";
        }
    }
    catch (std::exception const& error) { std::cerr << error.what() << '\n'; status = EXIT_FAILURE; }
    sMapMgr->UnloadAll();
    CharacterDatabase.Close(); LoginDatabase.Close(); WorldDatabase.Close(); HotfixDatabase.Close();
    MySQL::Library_End();
    return status;
}

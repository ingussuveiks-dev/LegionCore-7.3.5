#define LOST_ARMY_NATIVE_SUPPORT_ONLY
#include "LostArmyLootNative.cpp"
#include "GameObjectModel.h"
#include "GameObjectPackets.h"
#include "QuestPackets.h"
#include "SpellPackets.h"
#include <thread>

namespace
{
constexpr uint32 QuestId = 13880;
constexpr uint32 Fissure = 195002;
constexpr uint32 Core = 34290;
constexpr uint32 CoreSpawn = 112173;
constexpr uint32 Gift = 46352;
constexpr uint32 Fill = 65115;

Quest const* LoadInput()
{
    auto rows = WorldDatabase.Query(
#include "NativeHotLava.inc"
    );
    Require(rows && rows->GetRowCount() == 1, "Hot Lava was missing from the fixture");
    auto quest = new Quest(rows->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    // Match the production loader's sentinel above the highest quest ID.
    quests.resize(QuestId + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = QuestId + 1;
    quests[QuestId] = quest;
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=13880 ORDER BY StorageIndex");
    Require(objectives && objectives->GetRowCount() == 2 && quest->SourceItemId == Gift, "The native Gift or its objectives changed");
    do
        quest->LoadQuestObjective(objectives->Fetch());
    while (objectives->NextRow());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL | QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_DELIVER);

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=112173");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest=13880");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=13880");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
    return quest;
}

class LavaFissure : public GameObject
{
public:
    LavaFissure(Map& map, Field* row)
    {
        m_DBTableGuid = row[0].GetUInt32();
        Position origin{row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat()};
        G3D::Quat rotation{row[5].GetFloat(), row[6].GetFloat(), row[7].GetFloat(), row[8].GetFloat()};
        map.LoadGrid(origin.GetPositionX(), origin.GetPositionY());
        Require(Create(m_DBTableGuid, Fissure, &map, 1, origin, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "The original fissure could not enter its normal map");
        Update(10000);
    }
    ~LavaFissure()
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

void Check(Quest const* quest, bool baseline, Races race)
{
    auto spawn = sObjectMgr->GetCreatureData(CoreSpawn);
    Require(spawn && spawn->mapid == 1 && spawn->id == Core, "Core's original placement was unavailable");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    auto session = new WorldSession(0, "Hot Lava probe", {}, SEC_PLAYER, 6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    LootPlayer player(session, map, CoreSpawn + race, {spawn->posX, spawn->posY, spawn->posZ, spawn->orientation});
    player.SetLevel(29);
    player.SetRace(race);
    player.setFactionForRace(race);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Core, CoreSpawn));
    Require(giver && giver->hasQuest(QuestId), "Core did not offer Hot Lava");
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverAcceptQuest(accept);
    Require(player.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Gift) == 1,
        "Core's normal accept packet did not provide the Gift of the Earth");
    auto item = player.GetItemListByEntry(Gift).front();
    auto effect = sSpellMgr->GetSpellInfo(Fill)->GetEffect(EFFECT_0);
    Require(effect && effect->Effect == SPELL_EFFECT_ACTIVATE_OBJECT && effect->MiscValue == 8 &&
        effect->TargetA.GetTarget() == TARGET_GAMEOBJECT_DEST_AREA, "The original Gift's area effect changed");

    auto rows = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE id=195002 AND map=1 AND zoneId=331 AND areaId=4690 AND phaseMask=1 ORDER BY guid");
    Require(rows && rows->GetRowCount() >= 8, "Fissures outside Core's native area cannot be used");
    auto relocate = [&](WorldObject const& object)
    {
        map.PlayerRelocation(&player, object.GetPositionX(), object.GetPositionY(), object.GetPositionZ(), object.GetOrientation());
        player.UpdateZone(player.GetZoneId(), player.GetAreaId());
    };
    auto click = [&](LavaFissure const& fissure)
    {
        WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
        packet.Guid = fissure.GetGUID();
        session->HandleGameObjectUse(packet);
    };
    auto fill = [&](LavaFissure const& fissure)
    {
        WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
        packet.bagIndex = item->GetBagSlot();
        packet.slot = item->GetSlot();
        packet.itemGUID = item->GetGUID();
        packet.Cast.SpellID = Fill;
        packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Fill, fissure.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
        packet.Cast.Target.Flags = TARGET_FLAG_DEST_LOCATION;
        packet.Cast.Target.DstLocation = WorldPackets::Spells::TargetLocation{ObjectGuid::Empty, fissure.GetPosition()};
        session->HandleUseItemOpcode(packet);
    };
    {
        LavaFissure first(map, rows->Fetch());
        relocate(first);
        click(first);
        auto count = player.GetQuestObjectiveData(QuestId, Fissure);
        auto spell = player.GetCurrentSpell(CURRENT_GENERIC_SPELL);
        std::cout << "CLICK race=" << unsigned(race) << " count=" << count << " loot=" << unsigned(first.getLootState())
            << " area=" << first.GetAreaId() << " phase=" << first.InSamePhase(&player)
            << " native-pending=" << (spell ? spell->GetSpellInfo()->Id : 0) << '\n';
        if (baseline)
        {
            Require(count == 1, "Baseline should credit the raw click before a Gift cast");
            std::cout << "EXPECTED_BROKEN Hot Lava grants immediate raw-click credit without completing Gift of the Earth\n";
            return;
        }
        Require(!count && first.getLootState() == GO_READY && spell && spell->GetSpellInfo()->Id == Fill,
            "Clicking did not start the original Gift cast with the fissure still unfilled");
        player.CastStop();
        Tick(player, 1600);
        Require(!player.GetQuestObjectiveData(QuestId, Fissure) && first.getLootState() == GO_READY,
            "An interrupted Gift cast filled or credited the original fissure");
        click(first);
        Tick(player, 1600);
        Require(player.GetQuestObjectiveData(QuestId, Fissure) == 1, "The ordinary click did not complete the Gift's native cast");
        click(first);
        Tick(player, 1600);
        Require(player.GetQuestObjectiveData(QuestId, Fissure) == 1, "The same filled fissure granted a second credit");
    }
    for (uint8 count = 1; count < 8; ++count)
    {
        Require(rows->NextRow(), "Original fissure count changed");
        LavaFissure next(map, rows->Fetch());
        relocate(next);
        if (count % 2 == 0)
            click(next);
        else
            fill(next);
        Require(player.GetQuestObjectiveData(QuestId, Fissure) == count, "A fissure credited early");
        Tick(player, 5900);
        Require(player.GetQuestObjectiveData(QuestId, Fissure) == count + 1, "The Gift did not fill exactly one original fissure");
        if (count % 2 != 0 && count != 7)
        {
            // ItemEffect 10620 has a real five-second cooldown.
            std::this_thread::sleep_for(std::chrono::milliseconds(5100));
            GameTime::UpdateGameTimers();
        }
    }
    Require(player.GetItemCount(Gift) == 1 && player.CanRewardQuest(quest, false), "Eight fills did not unlock turn-in with the reusable Gift");
    relocate(*giver);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = giver->GetGUID();
    session->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(QuestId) && !player.GetItemCount(Gift), "Core did not consume the Gift and reward the original quest");
    std::cout << "PASS Hot Lava race " << unsigned(race) << ", eight distinct fissures, item/click, interruption, duplicate rejection and Core's reward\n";
}
}

int main(int argc, char** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(CrashTrace);
    try
    {
        InitializeNative(argc, argv);
        opcodeTable.Initialize();
        LoadGameObjectModelList(argv[2]);
        auto login = sConfigMgr->GetStringDefault("LoginDatabaseInfo", "");
        auto chars = sConfigMgr->GetStringDefault("CharacterDatabaseInfo", "");
        Require(login.substr(login.find_last_of(';') + 1) == "fixture_auth" &&
            chars.substr(chars.find_last_of(';') + 1) == "fixture_char", "Use private Hot Lava fixture databases");
        LoginDatabase.SetConnectionInfo(login, 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        CharacterDatabase.SetConnectionInfo(chars, 1, 1);
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        auto quest = LoadInput();
        bool baseline = sConfigMgr->GetBoolDefault("NativeHotLava.Baseline", false);
        Check(quest, baseline, RACE_ORC);
        if (!baseline)
            Check(quest, false, RACE_HUMAN);
        CharacterDatabase.Close();
        LoginDatabase.Close();
        HotfixDatabase.Close();
        WorldDatabase.Close();
        return 0;
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

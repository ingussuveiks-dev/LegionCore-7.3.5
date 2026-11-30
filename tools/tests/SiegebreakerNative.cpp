#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "GameObjectPackets.h"
#include "SpellPackets.h"

namespace
{
constexpr uint32 SiegeQuest = 24569;
constexpr uint32 NextQuest = 24572;
constexpr uint32 EngineEntry = 201792;
constexpr uint32 Bomb = 49874;
constexpr uint32 Tinkering = 6477;
constexpr uint32 Warlord = 37679;
constexpr uint32 WarlordSpawn = 90535;

class SiegeEngine : public GameObject
{
public:
    SiegeEngine(Map& map, Field* row)
    {
        m_DBTableGuid = row[0].GetUInt32();
        Position pos{row[1].GetFloat(), row[2].GetFloat(), row[3].GetFloat(), row[4].GetFloat()};
        G3D::Quat rotation{row[5].GetFloat(), row[6].GetFloat(), row[7].GetFloat(), row[8].GetFloat()};
        map.LoadGrid(pos.GetPositionX(), pos.GetPositionY());
        Require(Create(m_DBTableGuid, EngineEntry, &map, 1, pos, rotation, 255, GO_STATE_READY) &&
            map.AddToMap(static_cast<GameObject*>(this)), "An original siege engine could not enter its map");
        Update(10000);
        Require(GetGoType() == GAMEOBJECT_TYPE_GOOBER && GetGOInfo()->GetLockId() == 93 && getLootState() == GO_READY,
            "An original engine lost its native tinkering lock or initial state");
    }

    ~SiegeEngine() override
    {
        if (IsInWorld())
            GetMap()->RemoveFromMap(static_cast<GameObject*>(this), false);
        ResetMap();
    }
};

Quest const* LoadSiege()
{
    auto rows = WorldDatabase.Query(
#include "NativeSiegebreaker.inc"
    );
    Require(rows && rows->GetRowCount() == 2, "Siegebreaker and Taking Back Taurajo are missing");
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(NextQuest + 2);
    sQuestDataStore->*Access(QuestMaxTag{}) = NextQuest + 1;
    do
    {
        auto quest = new Quest(rows->Fetch());
        quests[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto quest = quests[SiegeQuest];
    auto objectives = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID IN(24569,24572) ORDER BY QuestID,StorageIndex");
    Require(objectives && objectives->GetRowCount() == 3 && quest->SourceItemId == Bomb &&
        quest->PackageID == 2039 && quest->NextQuestIdChain == NextQuest, "The bombing kit, objectives, reward or next quest changed");
    do
    {
        auto row = objectives->Fetch();
        auto owner = quests[row[1].GetUInt32()];
        owner->LoadQuestObjective(row);
    } while (objectives->NextRow());
    auto addons = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID IN(24569,24572)");
    Require(addons && addons->GetRowCount() == 2, "The original kit count and quest chain metadata are required");
    do
    {
        auto row = addons->Fetch();
        auto owner = quests[row[0].GetUInt32()];
        owner->LoadQuestTemplateAddon(row);
        owner->SetSpecialFlag(QUEST_SPECIAL_FLAGS_CAST | QUEST_SPECIAL_FLAGS_KILL);
        if (owner->Id == SiegeQuest)
            owner->SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
        if (owner->PrevQuestID)
            owner->prevQuests.push_back(owner->PrevQuestID);
    } while (addons->NextRow());

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=90535 AND id=37679");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(24569,24572)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest IN(24569,24572)");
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

void CheckSiege(Quest const* quest, bool baseline)
{
    auto placement = sObjectMgr->GetCreatureData(WarlordSpawn);
    Require(placement && placement->id == Warlord && placement->mapid == 1, "The original Warlord Bloodhilt is missing");
    Map map(1, 300, 0, DIFFICULTY_NONE);
    Position camp{placement->posX, placement->posY, placement->posZ, placement->orientation};
    LootPlayer player(SupplySession(), map, 2456901, camp), other(SupplySession(), map, 2456902, camp);
    for (LootPlayer* probe : {&player, &other})
    {
        probe->SetRace(RACE_ORC);
        probe->setFactionForRace(RACE_ORC);
        probe->SetLevel(30);
        probe->InitDisplayIds();
        probe->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
        probe->GetReputationMgr().LoadFromDB({});
    }
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Warlord, WarlordSpawn));
    Require(giver && giver->hasQuest(SiegeQuest) && giver->hasInvolvedQuest(SiegeQuest), "Bloodhilt must offer and receive the real quest");
    auto accept = [&]
    {
        SupplyMove(player, camp);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = SiegeQuest;
        packet.QuestGiverGUID = giver->GetGUID();
        player.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(player.GetQuestStatus(SiegeQuest) == QUEST_STATUS_INCOMPLETE && player.GetItemCount(Bomb) == 1,
            "Actual acceptance did not give the reusable Stickybombs");
    };
    auto count = [&] { return player.GetQuestObjectiveData(SiegeQuest, EngineEntry); };
    auto click = [](Player& actor, GameObject const& object)
    {
        WorldPackets::GameObject::GameObjectUse packet{WorldPacket(CMSG_GAME_OBJ_USE)};
        packet.Guid = object.GetGUID();
        actor.GetSession()->HandleGameObjectUse(packet);
    };
    auto tinker = [](Player& actor, GameObject const& object)
    {
        WorldPackets::Spells::CastSpell packet{WorldPacket(CMSG_CAST_SPELL)};
        packet.Cast.SpellID = Tinkering;
        packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Tinkering, object.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
        packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
        packet.Cast.Target.Unit = object.GetGUID();
        actor.GetSession()->HandleCastSpellOpcode(packet);
    };
    auto rows = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z,orientation,rotation0,rotation1,rotation2,rotation3 "
        "FROM gameobject WHERE id=201792 AND map=1 AND zoneId=4709 AND areaId=4852 AND phaseMask=1 ORDER BY guid");
    Require(rows && rows->GetRowCount() == 10, "The ten Great Gate engines are required");
    accept();
    {
        SiegeEngine stock(map, rows->Fetch());
        SupplyMove(player, stock.GetPosition());
        SupplyMove(other, stock.GetPosition());
        if (baseline)
        {
            click(other, stock);
            Require(stock.getLootState() == GO_ACTIVATED && count() == 0, "An outsider no longer consumes the old shared activation");
        }
        else
        {
            Require(stock.ActivateToQuest(&player) && !stock.ActivateToQuest(&other), "The original engine marker disregards the active quest and bombs");
            click(other, stock);
            Require(stock.getLootState() == GO_READY && !count(), "An unaccepted player changed the state of a siege engine");
            Require(other.CastSpell(&stock, Tinkering, false) != SPELL_CAST_OK, "An unaccepted player started the engine's native cast");
            player.DestroyItemCount(Bomb, 1, true);
            click(player, stock);
            Require(!count() && stock.getLootState() == GO_READY, "The cast or credit bypassed the actual Stickybombs");
            AbandonSupply(player, SiegeQuest);
            accept();
            SupplyMove(player, stock.GetPosition());
            click(player, stock);
            auto cast = player.GetCurrentSpell(CURRENT_GENERIC_SPELL);
            Require(!count() && cast && cast->GetSpellInfo()->Id == Tinkering, "The click did not start native Tinkering without giving credit");
            player.CastStop();
            Tick(player, 5500);
            Require(!count() && stock.getLootState() == GO_READY, "An interrupted cast activated the engine");
            click(player, stock);
            Require(player.GetCurrentSpell(CURRENT_GENERIC_SPELL), "The cast did not start before the abandonment check");
            AbandonSupply(player, SiegeQuest);
            Require(player.GetQuestStatus(SiegeQuest) == QUEST_STATUS_NONE && !player.HasItemCount(Bomb, 1),
                "Abandoning must remove the native quest and its kit");
            player.AddQuest(quest, giver);
            Tick(player, 5500);
            Require(player.GetQuestStatus(SiegeQuest) == QUEST_STATUS_INCOMPLETE && player.HasItemCount(Bomb, 1) &&
                !count() && stock.getLootState() == GO_READY, "The canceled attempt credited the newly accepted quest");
        }
    }
    Require(rows->NextRow(), "Missing a second authentic engine");
    {
        SiegeEngine stock(map, rows->Fetch());
        SupplyMove(player, stock.GetPosition());
        click(player, stock);
        if (baseline)
        {
            Require(count() == 1 && stock.getLootState() == GO_ACTIVATED && !player.GetCurrentSpell(CURRENT_GENERIC_SPELL),
                "The active raw-use regression no longer reproduces");
            std::cout << "EXPECTED_BROKEN a nonparticipant activated a shared engine and an accepted player received credit without Tinkering\n";
            return;
        }
        Require(!count(), "The engine credited before cast completion");
        Tick(player, 5500);
        Require(count() == 1 && stock.getLootState() == GO_ACTIVATED, "Completing legitimate Tinkering did not destroy the engine once");
        click(player, stock);
        Tick(player, 5500);
        Require(count() == 1, "The same activated engine credited more than once");
    }
    for (unsigned prior = 1; prior < 4; ++prior)
    {
        Require(rows->NextRow(), "Not enough original engines for the objective");
        SiegeEngine stock(map, rows->Fetch());
        SupplyMove(player, stock.GetPosition());
        Require(!player.CanRewardQuest(quest, false), "Reward became available early");
        tinker(player, stock);
        Require(count() == prior && player.GetCurrentSpell(CURRENT_GENERIC_SPELL), "The client's native cast did not start without credit");
        Tick(player, 5500);
        Require(count() == prior + 1 && player.GetItemCount(Bomb) == 1, "The original engine did not give exactly one credit while preserving the kit");
    }
    SupplyMove(player, camp);
    Require(player.CanRewardQuest(quest, false) && !player.CanTakeQuest(sQuestDataStore->GetQuestTemplate(NextQuest), false), "Reward or follow-up prerequisite mismatch");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = SiegeQuest;
    reward.QuestGiverGUID = giver->GetGUID();
    if (auto items = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto item : *items)
            if (player.CanSelectQuestPackageItem(item))
            {
                reward.ItemChoiceID = item->ItemID;
                break;
            }
    player.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(player.GetQuestRewardStatus(SiegeQuest) && !player.GetItemCount(Bomb) &&
        player.GetNextQuest(giver->GetGUID(), quest) == sQuestDataStore->GetQuestTemplate(NextQuest), "Bloodhilt did not consume the kit, reward and present Taking Back Taurajo");
    std::cout << "PASS four actual engine casts, original source item, native reward and Taking Back Taurajo\n";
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
        Require(sObjectMgr->LoadTrinityStrings(), "Native system messages were not loaded");
        LoginDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("LoginDatabaseInfo", ""), 1, 1);
        CharacterDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("CharacterDatabaseInfo", ""), 1, 1);
        Require(!LoginDatabase.Open() && LoginDatabase.PrepareStatements(), "Private login pool failed");
        Require(!CharacterDatabase.Open() && CharacterDatabase.PrepareStatements(), "Private character pool failed");
        auto schema = CharacterDatabase.Query("SELECT DATABASE()");
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires an isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        CheckSiege(LoadSiege(), sConfigMgr->GetBoolDefault("NativeSiegebreaker.Baseline", false));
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

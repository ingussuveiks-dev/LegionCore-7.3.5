#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "SpellPackets.h"

namespace
{
constexpr uint32 QuestId = 14333;
constexpr uint32 Questgiver = 196393;
constexpr uint32 QuestgiverSpawn = 53966;
constexpr uint32 Relic = 49194;
constexpr uint32 RelicObject = 196395;
constexpr uint32 Destroy = 68490;
constexpr uint32 Credit = 36204;

void LoadRelicInputs()
{
    auto row = WorldDatabase.Query(
#include "NativeDefiledRelics.inc"
    );
    Require(row && row->GetRowCount() == 1, "The original While You're Here quest is required");
    auto quest = new Quest(row->Fetch());
    auto& quests = sQuestDataStore->*Access(QuestVectorTag{});
    quests.resize(QuestId + 2);
    quests[QuestId] = quest;
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(quests.size());
    const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(QuestId, quest);
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=14333");
    Require(objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Credit &&
        objective->Fetch()[5].GetUInt32() == 1 && quest->ItemDrop[1] == Relic && quest->ItemDropQuantity[1] == 6 &&
        quest->HasFlag(QUEST_FLAGS_AUTOCOMPLETE), "The original six temporary relics and single native destruction credit are required");
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    auto spell = sSpellMgr->GetSpellInfo(Destroy);
    Require(spell && spell->Reagents.Reagent[0] == Relic && spell->Reagents.ReagentCount[0] == 5 && spell->GetEffect(EFFECT_0)->MiscValue == Credit,
        "The original spell uses five reagents and the cast item's charge");

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject "
        "WHERE guid=53966 OR (id=196395 AND map=1 AND zoneId=405 AND areaId=607)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_queststarter AS SELECT * FROM legion_world.gameobject_queststarter WHERE id=196393 AND quest=14333");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadGameobjectQuestRelations();
    auto& name = LootTemplates_Gameobject.*Access(LootTableNameTag{});
    auto original = name;
    name += " WHERE Entry=196395 AND Item=49194 AND QuestRequired=1";
    auto count = (LootTemplates_Gameobject.*Access(LoadLootTableTag{}))();
    name = original;
    Require(count == 1, "The original Defiled Relic loot is missing");
    sQuestDataStore->LoadGameObjectForQuests();
}

void UseRelic(LootPlayer& player)
{
    auto item = player.GetItemByEntry(Relic);
    auto spell = sSpellMgr->GetSpellInfo(Destroy);
    Require(item && spell, "A genuine Defiled Relic and native destruction cast are required");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = Destroy;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Destroy, player.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_UNIT;
    packet.Cast.Target.Unit = player.GetGUID();
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, spell->CalcCastTime(&player) + 750);
}

void CheckRelics(bool baseline)
{
    auto giver = sObjectMgr->GetGOData(QuestgiverSpawn);
    Require(giver && giver->id == Questgiver && giver->mapid == 1 && giver->zoneId == 405, "The original outdoor Broken Relic offer must be present");
    Position start{giver->posX, giver->posY, giver->posZ, giver->orientation};
    auto rows = WorldDatabase.Query("SELECT guid,position_x,position_y,position_z,orientation "
        "FROM gameobject WHERE id=196395 AND map=1 AND zoneId=405 AND areaId=607 ORDER BY guid LIMIT 8");
    Require(rows && rows->GetRowCount() == 8, "The original Defiled Relic placements are required");
    std::vector<std::pair<uint32, Position>> relics;
    do
    {
        auto f = rows->Fetch();
        relics.emplace_back(f[0].GetUInt32(), Position{f[1].GetFloat(), f[2].GetFloat(), f[3].GetFloat(), f[4].GetFloat()});
    } while (rows->NextRow());
    Map world(1, 300, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), world, 1433301, start);
    LootPlayer visitor(SupplySession(), world, 1433302, start);
    for (auto player : {&owner, &visitor})
    {
        player->SetRace(RACE_NIGHTELF);
        player->setFactionForRace(RACE_NIGHTELF);
        player->SetLevel(29);
        player->InitDisplayIds();
        player->GetReputationMgr().LoadFromDB({});
        for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
            player->SetFloatValue(field, 1.0f);
    }
    auto offer = world.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Questgiver, QuestgiverSpawn));
    Require(offer && offer->hasQuest(QuestId), "The actual Broken Relic is required to accept the quest");
    auto accept = [&]
    {
        SupplyMove(owner, start);
        WorldPackets::Quest::QuestGiverAcceptQuest packet{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
        packet.QuestID = QuestId;
        packet.QuestGiverGUID = offer->GetGUID();
        owner.GetSession()->HandleQuestGiverAcceptQuest(packet);
        Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && !owner.HasItemCount(Relic, 1),
            "The original offer must start without any relic credit");
    };
    auto open = [](LootPlayer& player, GameObject& chest)
    {
        Require(chest.GetGOInfo()->GetLockId() == 1691, "The archived lock must exist in the 7.3.5 data");
        OpenSupply(player, chest);
    };
    accept();
    if (!baseline)
    {
        GiveSupply(visitor, Relic, 6);
        UseRelic(visitor);
        Require(visitor.GetItemCount(Relic, false) == 6, "An unaccepted quest allowed the destruction cast");
    }
    for (auto const& [guid, position] : relics)
    {
        SupplyMove(owner, position);
        auto chest = world.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, RelicObject, guid));
        Require(chest && chest->IsInWorld() && chest->isSpawned(), "The original Defiled Relic has not entered the map");
        chest->Update(10000);
        Require(chest->getLootState() == GO_READY, "The original chest did not initialize as ready");
        if (guid == relics.back().first)
        {
            open(owner, *chest);
            Require(owner.GetLootGUID() != chest->GetGUID() && chest->getLootState() == GO_READY,
                "A quest holder with all six relics consumed additional stock");
            continue;
        }
        if (guid == relics.front().first)
        {
            if (baseline)
            {
                Require(!chest->GetGOInfo()->GetLockId() && owner.CastSpell(chest, 3365, false) == SPELL_FAILED_BAD_TARGETS,
                    "The stock quest-holder Open failure did not reproduce");
                std::cout << "EXPECTED_BROKEN a missing lock prevents the quest holder from opening Defiled Relics\n";
                return;
            }
            SupplyMove(visitor, position);
            open(visitor, *chest);
            Require(visitor.GetLootGUID() != chest->GetGUID() && chest->getLootState() == GO_READY,
                "The visitor exhausted the owner's quest-only chest");
        }
        open(owner, *chest);
        Require(TakeSupply(owner, *chest, Relic), "The actual quest-only Defiled Relic was not stored");
        ReleaseSupply(owner, *chest);
        if (guid == relics.front().first)
        {
            AbandonSupply(owner, QuestId);
            Require(!owner.HasItemCount(Relic, 1), "Abandonment leaves the temporary relic behind");
            accept();
            continue;
        }
        if (owner.GetItemCount(Relic, false) == 5)
        {
            UseRelic(owner);
            Require(owner.GetItemCount(Relic, false) == 5 && owner.GetQuestObjectiveData(QuestId, Credit) == 0,
                "Five relics must not consume items or give destruction credit");
        }
    }
    Require(owner.GetItemCount(Relic, false) == 6, "The six actual relics must be in carried inventory");
    Require(owner.CastSpell(&owner, Destroy, false) == SPELL_FAILED_BAD_TARGETS && owner.GetItemCount(Relic, false) == 6,
        "The destruction spell must be cast from an actual carried relic");
    UseRelic(owner);
    Require(owner.GetQuestObjectiveData(QuestId, Credit) == 1 && owner.GetQuestStatus(QuestId) == QUEST_STATUS_COMPLETE &&
        !owner.HasItemCount(Relic, 1), "The native cast must consume precisely six relics for its single destruction objective");
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = owner.GetGUID();
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(owner.GetQuestRewardStatus(QuestId), "The real quest-log hand-in failed after the six-relic cast");
    std::cout << "PASS real Broken Relic, outsider and stock guards, abandonment and retry, six chest loots, native destruction and remote hand-in\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The reward requires the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadRelicInputs();
        CheckRelics(sConfigMgr->GetBoolDefault("NativeDefiledRelics.Baseline", false));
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

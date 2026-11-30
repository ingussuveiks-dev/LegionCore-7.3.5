#define main SupplyChestsProbeMain
#include "QuestSupplyChestsNative.cpp"
#undef main

#include "GameObjectPackets.h"
#include "QuestItemObjectUse.h"
#include "SpellPackets.h"
#include <chrono>
#include <thread>

struct MineCooldownTag { using Type = time_t GameObject::*; friend Type Access(MineCooldownTag); };
template struct FixtureAccess<MineCooldownTag, &GameObject::m_cooldownTime>;

namespace
{
constexpr uint32 QuestId = 25999;
constexpr uint32 Previous = 25945;
constexpr uint32 Saurboz = 34341;
constexpr uint32 SaurbozSpawn = 143725;
constexpr uint32 Kit = 56263;
constexpr uint32 Arm = 77976;
constexpr uint32 Disarmed = 203413;
constexpr uint32 Armed = 203414;

void LoadMines()
{
    auto rows = WorldDatabase.Query(
#include "NativeBarrierToEntry.inc"
    );
    Require(rows && rows->GetRowCount() == 3, "The original quest and adjacent templates must load");
    auto& indexed = sQuestDataStore->*Access(QuestVectorTag{});
    indexed.resize(26003);
    sQuestDataStore->*Access(QuestMaxTag{}) = uint32(indexed.size());
    do
    {
        auto quest = new Quest(rows->Fetch());
        indexed[quest->Id] = quest;
        const_cast<QuestMap&>(sQuestDataStore->GetQuestTemplates()).emplace(quest->Id, quest);
    } while (rows->NextRow());
    auto quest = indexed[QuestId];
    auto addon = WorldDatabase.Query("SELECT ID,MaxLevel,AllowableClasses,SourceSpellID,PrevQuestID,NextQuestID,ExclusiveGroup,"
        "RewardMailTemplateID,RewardMailDelay,RequiredSkillID,RequiredSkillPoints,RequiredMinRepFaction,RequiredMaxRepFaction,"
        "RequiredMinRepValue,RequiredMaxRepValue,ProvidedItemCount,SpecialFlags,RewardMailTitle FROM quest_template_addon WHERE ID=25999");
    auto objective = WorldDatabase.Query("SELECT ID,QuestID,Type,StorageIndex,ObjectID,Amount,Flags,Flags2,TaskStep,Description,Bugged "
        "FROM quest_objectives WHERE QuestID=25999");
    Require(addon && objective && objective->GetRowCount() == 1 && objective->Fetch()[4].GetUInt32() == Saurboz &&
        objective->Fetch()[5].GetUInt32() == 8, "The original eight-mine objective is required");
    quest->LoadQuestTemplateAddon(addon->Fetch());
    quest->prevQuests.push_back(Previous);
    quest->LoadQuestObjective(objective->Fetch());
    quest->SetSpecialFlag(QUEST_SPECIAL_FLAGS_KILL);
    auto spell = sSpellMgr->GetSpellInfo(Arm);
    Require(spell && spell->HasEffect(SPELL_EFFECT_OPEN_LOCK) && spell->HasEffect(SPELL_EFFECT_TRANS_DOOR) &&
        spell->HasEffect(SPELL_EFFECT_KILL_CREDIT2),
        "The real open, trap and credit effects must load");
    for (uint8 index = 0; index < 3; ++index)
    {
        auto effect = spell->GetEffect(index);
        std::cout << "CASE Arm effect=" << unsigned(index) << '/' << effect->Effect << '/' << effect->MiscValue << '/' << effect->TargetA.GetTarget() << '\n';
    }
    std::cout << "CASE Arm duration=" << spell->GetDuration() << std::endl;

    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid=143725 AND id=34341");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE quest IN(25999,26001)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE quest=25999");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE id=203413 AND map=1 AND areaId=4928");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadGameObjectTemplate();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();
}

void SetUpPlayer(LootPlayer& player)
{
    player.SetRace(RACE_ORC);
    player.setFactionForRace(RACE_ORC);
    player.SetLevel(28);
    player.InitDisplayIds();
    player.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
    player.GetReputationMgr().LoadFromDB({});
    for (uint16 field : {UNIT_FIELD_MOD_TIME_RATE, UNIT_FIELD_MOD_CASTING_SPEED, UNIT_FIELD_MOD_SPELL_HASTE, UNIT_FIELD_MOD_HASTE_REGEN})
        player.SetFloatValue(field, 1.0f);
}

void UseKit(LootPlayer& player, GameObject& mine)
{
    auto item = player.GetItemByEntry(Kit);
    Require(item, "The genuine mine kit must be carried");
    WorldPackets::Spells::ItemUse packet{WorldPacket(CMSG_USE_ITEM)};
    packet.bagIndex = item->GetBagSlot();
    packet.slot = item->GetSlot();
    packet.itemGUID = item->GetGUID();
    packet.Cast.SpellID = Arm;
    packet.Cast.SpellGuid = ObjectGuid::Create<HighGuid::Cast>(1, Arm, mine.GetGUIDLow(), SPELL_CAST_TYPE_NORMAL);
    packet.Cast.Target.Flags = TARGET_FLAG_GAMEOBJECT;
    packet.Cast.Target.Unit = mine.GetGUID();
    double const cooldown = player.GetSpellCooldownDelay(Arm);
    if (cooldown > 0.0)
        std::this_thread::sleep_for(std::chrono::milliseconds(uint32(cooldown * double(IN_MILLISECONDS)) + 25));
    GameTime::UpdateGameTimers();
    player.GetSession()->HandleUseItemOpcode(packet);
    Tick(player, 6000);
}

void CheckMines(bool baseline)
{
    auto actor = sObjectMgr->GetCreatureData(SaurbozSpawn);
    Require(actor && actor->id == Saurboz, "Saurboz is required at the original outpost");
    Position camp{actor->posX, actor->posY, actor->posZ, actor->orientation};
    Map map(1, 305, 0, DIFFICULTY_NONE);
    LootPlayer owner(SupplySession(), map, 2599901, camp);
    LootPlayer visitor(SupplySession(), map, 2599902, camp);
    SetUpPlayer(owner);
    SetUpPlayer(visitor);
    auto giver = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(1, Saurboz, SaurbozSpawn));
    Require(giver && giver->hasQuest(QuestId) && giver->hasInvolvedQuest(QuestId), "Saurboz must offer and receive the real quest");
    const_cast<RewardedQuestSet&>(owner.getRewardedQuests()).insert(Previous);
    WorldPackets::Quest::QuestGiverAcceptQuest accept{WorldPacket(CMSG_QUEST_GIVER_ACCEPT_QUEST)};
    accept.QuestID = QuestId;
    accept.QuestGiverGUID = giver->GetGUID();
    owner.GetSession()->HandleQuestGiverAcceptQuest(accept);
    Require(owner.GetQuestStatus(QuestId) == QUEST_STATUS_INCOMPLETE && owner.HasItemCount(Kit, 1), "Saurboz did not provide the original reusable kit");

    auto load = [&](uint32 guid) -> GameObject&
    {
        auto found = sObjectMgr->GetGOData(guid);
        Require(found && found->id == Disarmed, "The original disarmed mine placement is missing");
        SupplyMove(owner, {found->posX + 2.0f, found->posY, found->posZ, found->orientation});
        auto mine = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(1, Disarmed, guid));
        Require(mine && mine->isSpawned(), "The original mine must load");
        mine->Update(10000);
        Require(mine->GetGOInfo()->GetLockId() == 1913 && mine->getLootState() == GO_READY, "The original mine lock and state did not load");
        return *mine;
    };
    auto& first = load(41361);
    SupplyMove(visitor, first);
    WorldPackets::GameObject::GameObjectUse click{WorldPacket(CMSG_GAME_OBJ_USE)};
    click.Guid = first.GetGUID();
    visitor.GetSession()->HandleGameObjectUse(click);
    if (baseline)
    {
        Require(first.getLootState() == GO_ACTIVATED, "Stock outsider activation did not reproduce");
        auto& second = load(41362);
        UseKit(owner, second);
        auto count = owner.GetQuestObjectiveData(QuestId, Saurboz);
        UseKit(owner, second);
        std::cout << "CASE stock first cast=" << count << " second cast on same mine=" << owner.GetQuestObjectiveData(QuestId, Saurboz)
            << " state=" << unsigned(second.getLootState()) << std::endl;
        std::cout << "EXPECTED_BROKEN an ineligible visitor can consume the native mine interaction\n";
        return;
    }
    Require(first.getLootState() == GO_READY, "An ineligible visitor consumed the mine interaction");
    Require(first.GetGOInfo()->GetAutoCloseTime() == sSpellMgr->GetSpellInfo(Arm)->GetDuration() / IN_MILLISECONDS,
        "The shared button must reset at the end of the native armed trap lifetime");
    uint32 completed = 0;
    for (uint32 guid = 41361; guid <= 41368; ++guid)
    {
        auto& mine = load(guid);
        auto binding = QuestItemObjectUse::ForObject(mine.GetEntry());
        auto eligible = binding && QuestItemObjectUse::CanUse(&mine, &owner, *binding);
        UseKit(owner, mine);
        std::cout << "CASE mine=" << guid << " area=" << mine.GetAreaId() << " position=" << owner.GetExactDist(&mine)
            << " range=" << mine.GetInteractionDistance() << " eligible=" << eligible << " state=" << unsigned(mine.getLootState())
            << " credit=" << owner.GetQuestObjectiveData(QuestId, Saurboz) << std::endl;
        Require(owner.GetQuestObjectiveData(QuestId, Saurboz) == ++completed && mine.getLootState() == GO_ACTIVATED,
            "The successful native mine interaction must award exactly one objective");
        std::list<GameObject*> traps;
        owner.GetGameObjectListWithEntryInGrid(traps, Armed, 3.0f);
        Require(std::any_of(traps.begin(), traps.end(), [&](GameObject* trap) { return trap->GetSpellId() == Arm &&
            trap->isSpawned() && trap->GetExactDist(&mine) < 1.0f; }), "The actual armed trap did not appear at the selected mine");
        UseKit(owner, mine);
        Require(owner.GetQuestObjectiveData(QuestId, Saurboz) == completed, "A repeated cast advanced the same mine twice");
    }
    first.*Access(MineCooldownTag{}) = GameTime::GetGameTime() - 1;
    first.Update(10000);
    first.Update(10000);
    Require(first.getLootState() == GO_READY, "The native button must return to ready after the authored cooldown expires");
    SupplyMove(owner, camp);
    WorldPackets::Quest::QuestGiverChooseReward reward{WorldPacket(CMSG_QUEST_GIVER_CHOOSE_REWARD)};
    reward.QuestID = QuestId;
    reward.QuestGiverGUID = giver->GetGUID();
    auto quest = sQuestDataStore->GetQuestTemplate(QuestId);
    if (auto choices = sDB2Manager.GetQuestPackageItems(quest->PackageID))
        for (auto choice : *choices)
            if (owner.CanSelectQuestPackageItem(choice))
            {
                reward.ItemChoiceID = choice->ItemID;
                break;
            }
    if (!reward.ItemChoiceID)
        if (auto fallback = sDB2Manager.GetQuestPackageItemsFallback(quest->PackageID); fallback && !fallback->empty())
            reward.ItemChoiceID = fallback->front()->ItemID;
    owner.GetSession()->HandleQuestGiverChooseReward(reward);
    Require(reward.ItemChoiceID && owner.GetQuestRewardStatus(QuestId) && !owner.HasItemCount(Kit, 1) && owner.HasItemCount(reward.ItemChoiceID, 1),
        "Saurboz did not accept the eight armed mines, take the kit and grant the chosen reward");
    std::cout << "PASS eight genuine Stonetalon mines, publication, repeat guards and Saurboz reward\n";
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
        Require(schema && schema->Fetch()[0].GetString() == "fixture_char", "The test needs the isolated character schema");
        dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{1,{}}});
        MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{1,{}}});
        HashMapHolder<Player>::SetSize(32);
        HashMapHolder<GameObject>::SetSize(65536);
        GameTime::UpdateGameTimers();
        LoadMines();
        CheckMines(sConfigMgr->GetBoolDefault("NativeBarrierToEntry.Baseline", false));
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

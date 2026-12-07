#define BAELDUN_RESCUE_NATIVE_SUPPORT_ONLY
#include "BaeldunRescueNative.cpp"
#include "MiscPackets.h"
#include "QueryCallback.h"
#include "TanaanPlanningMap.h"
#include <thread>

void AddSC_wod_tanaan_jungle();

struct TanaanAreasTag { using Type = QuestAreaTaskMap QuestDataStoreMgr::*; friend Type Access(TanaanAreasTag); };
template struct FixtureAccess<TanaanAreasTag, &QuestDataStoreMgr::_questAreaTaskStore>;
struct TanaanResetTag { using Type = time_t World::*; friend Type Access(TanaanResetTag); };
template struct FixtureAccess<TanaanResetTag, &World::m_NextDailyQuestReset>;
struct TanaanLoadDailyTag { using Type = void (Player::*)(PreparedQueryResult); friend Type Access(TanaanLoadDailyTag); };
template struct FixtureAccess<TanaanLoadDailyTag, &Player::_LoadDailyQuestStatus>;

namespace
{
using namespace TanaanPlanningMap;

struct AssaultPet : LootPet
{
    AssaultPet(LootPlayer& owner, Map& map) : LootPet(owner, map) { m_ControlledByPlayer = true; }
};

constexpr uint64 AllianceOilReceiver = 299518, HordeOilReceiver = 299610;
constexpr uint64 AllianceFollowup = 299512, HordeFollowup = 299612;
constexpr uint64 TempleWolf = 298720, KraNakArakkoa = 297774, ThroneFiend = 299928;
constexpr uint32 NavalManifest = 128429;

void LoadPlanningMap()
{
    LoadBarrensQuests(
#include "NativeTanaanPlanningMap.inc"
        , 90);
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature AS SELECT * FROM legion_world.creature WHERE guid IN(299518,299610,299512,299612,298720,297774,299928) OR (map=1464 AND id=89857 AND guid BETWEEN 297257 AND 297362)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject AS SELECT * FROM legion_world.gameobject WHERE guid IN(116798,116812)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE gameobject_template AS SELECT * FROM legion_world.gameobject_template WHERE entry IN(239902,241725)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_queststarter AS SELECT * FROM legion_world.creature_queststarter WHERE id IN(90974,96014)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE creature_questender AS SELECT * FROM legion_world.creature_questender WHERE id IN(90309,90481,90974,96014)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");

    Require(sObjectMgr->LoadTrinityStrings(), "The original daily quest strings did not load");
    sObjectMgr->LoadItemTemplates();
    sObjectMgr->LoadPlayerInfo();
    sObjectMgr->LoadEquipmentTemplates();
    sObjectMgr->LoadPageTexts();
    sObjectMgr->LoadDisplayChoiceData();
    sObjectMgr->LoadGameObjectTemplate();
    sSpellMgr->LoadSpellBonusess();
    sSpellMgr->LoadSpellProcEvents();
    sSpellMgr->LoadSpellProcs();
    sSpellMgr->LoadSpellPrcoCheck();
    ObjectAccessor::SetGuidSize(HighGuid::Creature, 913910);
    ObjectAccessor::SetGuidSize(HighGuid::GameObject, 913910);
    sObjectMgr->LoadCreatures();
    sObjectMgr->LoadGameobjects();
    sQuestDataStore->LoadCreatureQuestRelations();
    sQuestDataStore->LoadCreatureInvolvedRelations();

    auto& loot = LootTemplates_Creature.*Access(LootTableNameTag{});
    loot += " WHERE Entry IN(90517,90620,92082,89857)";
    Require((LootTemplates_Creature.*Access(LoadLootTableTag{}))() > 0, "The original bonus actors did not load corpse loot");
    dynamic_cast<VMAP::VMapManager2*>(VMAP::VMapFactory::createOrGetVMapManager())->InitializeThreadUnsafe({{MapId,{}}});
    MMAP::MMapFactory::createOrGetMMapManager()->InitializeThreadUnsafe({{MapId,{}}});
    sScriptMgr->SetScriptContext(sScriptMgr->GetNameOfStaticContext());
    AddSC_wod_tanaan_jungle();
    sScriptMgr->SwapScriptContext(true);

    auto& areas = sQuestDataStore->*Access(TanaanAreasTag{});
    for (auto const& site : Assaults)
        for (auto const area : sDB2Manager.GetAreasForGroup(site.AreaGroup))
            for (std::size_t faction : {0, 1})
                for (uint32 id : {site.Chapter[faction], site.FirstBonus[faction], site.Bonus[faction]})
                    if (id)
                    {
                        auto task = sQuestDataStore->GetQuestTemplate(id);
                        Require(task && task->Type == QUEST_TYPE_TASK && task->AreaGroupID == site.AreaGroup,
                            "A native Tanaan area assignment did not match");
                        areas[area].insert(task);
                    }
}

GameObject& Board(Map& map, std::size_t faction)
{
    auto const* placement = sObjectMgr->GetGOData(BoardSpawn[faction]);
    Require(placement && placement->id == BoardEntry[faction], "The original board placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto board = map.GetGameObject(ObjectGuid::Create<HighGuid::GameObject>(MapId, placement->id, BoardSpawn[faction]));
    Require(board && board->isSpawned() && board->GetGOInfo()->GetLockId() == 2152, "The original board failed to publish");
    board->Update(5000);
    return *board;
}

Creature& TanaanActor(Map& map, uint64 spawn)
{
    auto const* placement = sObjectMgr->GetCreatureData(spawn);
    Require(placement && placement->mapid == MapId, "The native actor placement is missing");
    map.LoadGrid(placement->posX, placement->posY);
    auto actor = map.GetCreature(ObjectGuid::Create<HighGuid::Creature>(MapId, placement->id, spawn));
    Require(actor && actor->IsAlive(), "The native actor did not publish");
    return *actor;
}

void Walk(LootPlayer& player, Position const& position)
{
    uint32 const oldArea = player.GetAreaId();
    Move(player, position);
    uint32 zone, area;
    player.GetZoneAndAreaId(zone, area);
    player.UpdateZone(zone, area);
    player.UpdateAreaQuestTasks(area, oldArea);
}

void Open(LootPlayer& player, GameObject& board)
{
    WorldPackets::GameObject::GameObjectUse use{WorldPacket(CMSG_GAME_OBJ_USE)};
    use.Guid = board.GetGUID();
    player.GetSession()->HandleGameObjectUse(use);
    Advance(player, 200);
}

void Select(LootPlayer& player, DailyChoice const& choice, std::size_t option)
{
    WorldPackets::Misc::ChoiceResponse selection{WorldPacket(CMSG_CHOICE_RESPONSE)};
    selection.ChoiceID = choice.Id;
    selection.ResponseID = choice.Responses[option];
    player.GetSession()->HandleChoiceResponse(selection);
    Advance(player, 200);
}

void Abandon(LootPlayer& player, uint32 quest)
{
    WorldPackets::Quest::QuestLogRemoveQuest remove{WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)};
    remove.Entry = player.FindQuestSlot(quest);
    Require(remove.Entry < MAX_QUEST_LOG_SIZE, "The accepted quest did not have a log slot");
    player.GetSession()->HandleQuestLogRemoveQuest(remove);
}

void FinishArea(LootPlayer& player, Creature& enemy, uint32 task, uint32 objective, bool pet)
{
    Walk(player, enemy.GetPosition());
    Require(player.IsActiveQuest(task) && player.FindQuestSlot(task) < MAX_QUEST_LOG_SIZE,
        "Entering the real area did not start its expected task");
    Quest const* quest = sQuestDataStore->GetQuestTemplate(task);
    auto const& objectives = quest->GetObjectives();
    auto const credit = std::find_if(objectives.begin(), objectives.end(), [objective](QuestObjective const& row)
    {
        return row.ObjectID == int32(objective) && row.TaskStep == 1.0f && (row.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR);
    });
    Require(credit != objectives.end(), "The original last kill credit was absent");
    player.SetQuestObjectiveData(quest, &*credit, 99);
    Require(!player.CanCompleteQuest(task), "The task completed without its last kill");
    if (pet)
    {
        AssaultPet hunterPet(player, *player.GetMap());
        hunterPet.setFaction(player.getFaction());
        hunterPet.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&hunterPet)));
    }
    else
        player.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&player)));
    Advance(player, 200);
    Require(!enemy.IsAlive() && player.IsQuestRewarded(task), "The native kill did not finish and reward the area task");
}

void GatherManifests(LootPlayer& player, Map& map, uint32 quest)
{
    auto rows = WorldDatabase.Query("SELECT guid FROM creature WHERE map=1464 AND id=89857 ORDER BY guid");
    Require(rows && rows->GetRowCount() == 15 && player.HasQuestForItem(NavalManifest),
        "The gathering quest did not activate its original loot");
    sWorld->setRate(RATE_DROP_ITEM_NORMAL, 2.0f);
    sWorld->setRate(RATE_DROP_ZONE_LOOT, 2.0f);
    uint32 count = 0;
    do
    {
        auto& enemy = TanaanActor(map, rows->Fetch()[0].GetUInt64());
        Walk(player, enemy.GetPosition());
        player.DealDamage(&enemy, std::max(enemy.GetHealth(), enemy.GetHealth(&player)));
        Advance(player, 200);
        WorldPackets::Loot::LootUnit open{WorldPacket(CMSG_LOOT_UNIT)};
        open.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootUnit(open);
        auto personal = enemy.IsPersonal() ? player.GetPersonalLoot(enemy.GetGUID()) : nullptr;
        auto& loot = personal ? *personal : enemy.loot;
        WorldPackets::Loot::LootResponse response;
        loot.BuildLootResponse(response, &player, ALL_PERMISSION);
        for (auto const& slot : response.Items)
            if (slot.Loot.ItemID == NavalManifest)
            {
                WorldPackets::Loot::AutoStoreLootItem take{WorldPacket(CMSG_LOOT_ITEM)};
                take.Loot.push_back({loot.GetGUID(), slot.LootListID});
                player.GetSession()->HandleAutostoreLootItemOpcode(take);
                break;
            }
        WorldPackets::Loot::LootRelease close{WorldPacket(CMSG_LOOT_RELEASE)};
        close.Unit = enemy.GetGUID();
        player.GetSession()->HandleLootRelease(close);
        Require(player.GetItemCount(NavalManifest) == ++count, "An original corpse did not deliver exactly one naval manifest");
        Require(player.GetQuestStatus(quest) == (count == 15 ? QUEST_STATUS_COMPLETE : QUEST_STATUS_INCOMPLETE),
            "The gathering objective did not require all fifteen carried manifests");
    } while (rows->NextRow());
}

void ReloadDailyRewards(LootPlayer& player, uint32 oil, uint32 tracker, uint32 pressing, uint32 gathering)
{
    auto account = player.GetSession()->GetAccountId();
    auto guid = player.GetGUIDLow();
    QueryResult saved;
    for (unsigned attempt = 0; attempt < 50 && !saved; ++attempt)
    {
        saved = CharacterDatabase.PQuery("SELECT quest FROM character_queststatus_daily WHERE account=%u AND guid=%llu AND quest=%u",
            account, static_cast<unsigned long long>(guid), gathering);
        if (!saved)
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    Require(bool(saved), "The reward transaction did not persist the daily cooldown");

    player.DailyReset();
    auto query = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_DAILYQUESTSTATUS);
    query->setUInt32(0, account);
    query->setUInt64(1, guid);
    auto load = CharacterDatabase.AsyncQuery(query).WithPreparedCallback([&player](PreparedQueryResult rows)
    {
        Require(bool(rows), "The original daily login reader did not find the reward rows");
        (player.*Access(TanaanLoadDailyTag{}))(rows);
    });
    bool loaded = false;
    for (unsigned attempt = 0; attempt < 50 && !(loaded = load.InvokeIfReady()); ++attempt)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    Require(loaded && player.IsQuestDailyRewarded(oil) && player.IsQuestDailyRewarded(tracker) &&
        player.IsQuestDailyRewarded(pressing) && player.IsQuestDailyRewarded(gathering),
        "Native login did not restore the oil, selection and follow-up daily cooldowns");
}

void CheckFaction(std::size_t faction, bool baseline)
{
    auto& reset = sWorld->*Access(TanaanResetTag{});
    reset = 1 * DAY;
    Map map(MapId, uint32(551 + faction), 0, DIFFICULTY_NONE);
    auto& board = Board(map, faction);
    auto& receiver = TanaanActor(map, faction ? HordeOilReceiver : AllianceOilReceiver);
    auto& followup = TanaanActor(map, faction ? HordeFollowup : AllianceFollowup);
    auto session = new WorldSession(2777100 + uint32(faction), "Tanaan planning visitor", {}, SEC_PLAYER,
        6, 0, "Win", LOCALE_enUS, 0, false, AT_AUTH_FLAG_NONE, {});
    session->SetMap(&map);
    LootPlayer player(session, map, 2777100 + faction, board.GetPosition());
    PrepareVisitor(player, faction ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    Walk(player, board.GetPosition());
    DailyChoice const& choice = Choices[1];
    auto const& temple = Assaults[2];
    auto const& kraNak = Assaults[1];
    auto const& throne = Assaults[6];
    auto const oil = temple.Oil[faction];

    Open(player, board);
    Select(player, choice, 0);
    Require(player.GetQuestStatus(oil) == QUEST_STATUS_NONE, "Opening the board before Commander in the Field started a daily");
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Introduction[faction]);
    Select(player, choice, 0);
    Require(player.GetQuestStatus(oil) == QUEST_STATUS_NONE, "A response without a live board offer was accepted");
    Open(player, board);
    Select(player, choice, 0);
    if (baseline)
    {
        Require(player.GetQuestStatus(oil) == QUEST_STATUS_NONE, "The original board unexpectedly started its daily");
        Walk(player, followup.GetPosition());
        Accept(player, followup, PressingTheAttack[faction]);
        Require(player.IsActiveQuest(PressingTheAttack[faction]), "The original premature follow-up was not reproduced");
        return;
    }
    Require(player.IsActiveQuest(oil) && player.IsQuestDailyRewarded(temple.Tracker[faction]) &&
        player.IsQuestDailyRewarded(AnyChoice[faction]), "The selected daily or native daily trackers were missing");
    Select(player, choice, 1);
    Require(player.GetQuestStatus(throne.Oil[faction]) == QUEST_STATUS_NONE, "A repeated response started a second daily");
    player.KilledMonsterCredit(OilCredit);
    Require(!player.GetQuestObjectiveData(oil, OilCredit), "Unscoped proxy credit completed the oil objective");

    auto& wolf = TanaanActor(map, TempleWolf);
    Walk(player, wolf.GetPosition());
    Require(player.IsActiveQuest(temple.Chapter[faction]) && !player.IsActiveQuest(temple.Bonus[faction]),
        "The chosen area did not show just its chapter bar");
    Abandon(player, oil);
    Require(!player.IsActiveQuest(temple.Chapter[faction]) && !player.IsQuestDailyRewarded(temple.Tracker[faction]),
        "Abandoning left the chapter or tracking state behind");
    Walk(player, board.GetPosition());
    Open(player, board);
    Select(player, choice, 0);
    Require(player.IsActiveQuest(oil), "A released selection could not be chosen again");
    Walk(player, followup.GetPosition());
    Accept(player, followup, PressingTheAttack[faction]);
    Require(!player.IsActiveQuest(PressingTheAttack[faction]), "Pressing the Attack was offered before the oil turn-in");

    FinishArea(player, wolf, temple.Chapter[faction], 90478, faction != 0);
    Require(player.GetQuestStatus(oil) == QUEST_STATUS_COMPLETE && player.GetQuestObjectiveData(oil, OilCredit) == 1,
        "The selected area's actual finish did not credit the oil quest");
    Require(player.GetCurrency(1101) == 0, "The progress bar paid the oil reward before the turn-in");
    Walk(player, receiver.GetPosition());
    Reward(player, receiver, oil);
    Require(player.IsQuestDailyRewarded(oil) && player.GetCurrency(1101) == 600, "The original faction receiver did not pay exactly 600 oil");

    Walk(player, followup.GetPosition());
    Accept(player, followup, PressingTheAttack[faction]);
    auto const gathering = Gathering[faction][RotationDay() % Gathering[faction].size()];
    Accept(player, followup, gathering);
    auto const unavailable = Gathering[faction][(RotationDay() + 1) % Gathering[faction].size()];
    Accept(player, followup, unavailable);
    Require(player.IsActiveQuest(PressingTheAttack[faction]) && player.IsActiveQuest(gathering) && !player.IsActiveQuest(unavailable),
        "The follow-up giver did not offer just Pressing the Attack and the rotated gathering task");

    FinishArea(player, TanaanActor(map, KraNakArakkoa), kraNak.FirstBonus[faction], 90620, faction == 0);
    Require(player.IsQuestDailyRewarded(kraNak.Bonus[faction]) &&
        player.GetQuestObjectiveData(PressingTheAttack[faction], BonusCredit) == 1,
        "The first-time bonus did not consume and credit its area once");
    FinishArea(player, TanaanActor(map, ThroneFiend), throne.Bonus[faction], 92082, faction != 0);
    Walk(player, followup.GetPosition());
    Reward(player, followup, PressingTheAttack[faction]);
    Require(player.IsQuestDailyRewarded(PressingTheAttack[faction]), "Both distinct bonus areas did not unlock the original reward");

    GatherManifests(player, map, gathering);
    Walk(player, followup.GetPosition());
    Reward(player, followup, gathering);
    Require(player.IsQuestDailyRewarded(gathering) && !player.GetItemCount(NavalManifest),
        "The faction giver did not consume the actual manifests at reward time");
    ReloadDailyRewards(player, oil, temple.Tracker[faction], PressingTheAttack[faction], gathering);

    Walk(player, board.GetPosition());
    Open(player, board);
    Select(player, choice, 1);
    Require(player.GetQuestStatus(throne.Oil[faction]) == QUEST_STATUS_NONE, "A second oil daily could be accepted after the reward");
    player.DailyReset();
    reset = 3 * DAY;
    Select(player, Choices[3], 0);
    Require(player.GetQuestStatus(kraNak.Oil[faction]) == QUEST_STATUS_NONE, "A previous offer survived the daily reset");
    Open(player, board);
    Select(player, Choices[3], 0);
    Require(player.IsActiveQuest(kraNak.Oil[faction]) && !player.IsQuestDailyRewarded(temple.Tracker[faction]),
        "The next day did not rotate the board and clear the previous tracker");
    std::cout << "PASS faction " << faction << " selection, abandon/retry, native oil turn-in, two bonuses, fifteen manifest drops, follow-up rewards, daily save, login and reset\n";
}

void CheckEveryChoice(std::size_t faction)
{
    Map map(MapId, uint32(553 + faction), 0, DIFFICULTY_NONE);
    auto& board = Board(map, faction);
    auto& other = Board(map, 1 - faction);
    LootPlayer player(KeepSession(map, "Tanaan rotation visitor"), map, 2777110 + faction, board.GetPosition());
    PrepareVisitor(player, faction ? RACE_ORC : RACE_HUMAN);
    player.SetLevel(100);
    const_cast<RewardedQuestSet&>(player.getRewardedQuests()).insert(Introduction[faction]);
    for (std::size_t day = 0; day < Choices.size(); ++day)
    {
        auto const& choice = Choices[day];
        sWorld->*Access(TanaanResetTag{}) = time_t(day) * DAY;
        for (std::size_t option : {0, 1})
        {
            auto const& site = Assaults[choice.Sites[option]];
            auto const oil = site.Oil[faction];
            Walk(player, other.GetPosition());
            Open(player, other);
            Select(player, choice, option);
            Require(player.GetQuestStatus(oil) == QUEST_STATUS_NONE, "The opposing faction board offered a daily");
            Walk(player, board.GetPosition());
            Open(player, board);
            Select(player, choice, option);
            Require(player.GetQuestStatus(oil) == QUEST_STATUS_INCOMPLETE && player.IsQuestDailyRewarded(site.Tracker[faction]),
                "A rotated response did not start its exact faction quest and native tracker");
            Abandon(player, oil);
        }
    }
    std::cout << "PASS faction " << faction << " each response in all four rotated menus, opposing board rejected\n";
}

void CheckPlanningMap()
{
    LoadPlanningMap();
    bool const baseline = std::getenv("TANAAN_PLANNING_BASELINE") != nullptr;
    if (!baseline)
    {
        auto trackers = WorldDatabase.Query("SELECT COUNT(*) FROM quest_template q INNER JOIN quest_template_addon a ON a.ID=q.ID "
            "WHERE q.ID IN (37886,37887,37892,37939,37946,37967,38010,38021,38038,38039,38041,38042,38437,38438,38583,38584) "
            "AND (q.Flags & 5120)=5120 AND (a.SpecialFlags & 1)=1");
        Require(trackers && trackers->Fetch()[0].GetUInt64() == 16, "The native loader requires every daily tracker to be repeatable");
    }
    for (std::size_t faction : {0, 1})
    {
        CheckFaction(faction, baseline);
        if (!baseline)
            CheckEveryChoice(faction);
    }
    if (baseline)
        std::cout << "EXPECTED COUNTERFACTUAL: both original boards failed to offer oil and both follow-up quests were available early\n";
}
}

int main(int argc, char** argv) { return RunBarrensNativeProbe(argc, argv, CheckPlanningMap, false); }
